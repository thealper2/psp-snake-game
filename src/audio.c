/*
 * audio.c - Mixer running on the pspaudiolib callback thread.
 *
 * The callback owns the voice pool. The game thread only appends effect ids to
 * a single-producer/single-consumer ring buffer, so no locking is needed.
 */
#include "audio.h"
#include "settings.h"
#include "storage.h"

#include <pspaudiolib.h>
#include <pspkernel.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define AUDIO_SAMPLE_RATE   44100
#define AUDIO_CHANNEL       0
#define VOICE_COUNT         6
#define REQUEST_QUEUE_SIZE  16
#define STORAGE_PATH_MAX    256

/* Total memory reserved for optional WAV replacements. */
#define SAMPLE_POOL_BYTES   (512 * 1024)

typedef enum {
    WAVE_SQUARE = 0,
    WAVE_TRIANGLE,
    WAVE_NOISE
} Waveform;

/* Synthesised description of one effect. */
typedef struct {
    const char *fileName;
    Waveform waveform;
    float startFrequency;
    float endFrequency;
    float duration;      /* seconds */
    float amplitude;     /* 0..1    */
} SfxDefinition;

/* An optional decoded WAV replacing the synthesised effect. */
typedef struct {
    const short *samples;   /* interleaved stereo                         */
    int frameCount;
    int sampleRate;
    bool loaded;
} SfxSample;

typedef struct {
    bool active;
    bool isSample;
    SfxId id;
    float elapsed;
    float phase;
    float sampleCursor;     /* fractional frame index for WAV playback    */
    unsigned int noiseState;
} Voice;

static const SfxDefinition kSfx[SFX_COUNT] = {
    /* file            waveform       from     to    dur    amp  */
    { "menu_move.wav",  WAVE_SQUARE,   520.0f,  520.0f, 0.045f, 0.30f },
    { "menu_select.wav",WAVE_SQUARE,   660.0f, 1180.0f, 0.110f, 0.38f },
    { "menu_back.wav",  WAVE_SQUARE,   520.0f,  300.0f, 0.100f, 0.32f },
    { "eat.wav",        WAVE_SQUARE,   740.0f, 1240.0f, 0.080f, 0.40f },
    { "bonus.wav",      WAVE_TRIANGLE, 620.0f, 1680.0f, 0.220f, 0.45f },
    { "pause.wav",      WAVE_TRIANGLE, 440.0f,  660.0f, 0.090f, 0.32f },
    { "game_over.wav",  WAVE_NOISE,    420.0f,   90.0f, 0.700f, 0.45f },
    { "high_score.wav", WAVE_TRIANGLE, 520.0f, 1560.0f, 0.520f, 0.45f }
};

static Voice g_voices[VOICE_COUNT];
static SfxSample g_samples[SFX_COUNT];

static unsigned char __attribute__((aligned(16))) g_samplePool[SAMPLE_POOL_BYTES];
static unsigned int g_samplePoolUsed = 0;

/* SPSC ring buffer: written by the game thread, read by the audio thread. */
static volatile int g_requests[REQUEST_QUEUE_SIZE];
static volatile unsigned int g_requestHead = 0;   /* producer */
static volatile unsigned int g_requestTail = 0;   /* consumer */

static volatile int g_sfxVolume = 7;
static volatile int g_musicVolume = 5;
static bool g_initialised = false;

/* --- WAV loading -------------------------------------------------------- */
typedef struct {
    char id[4];
    unsigned int size;
} RiffChunkHeader;

static bool ReadExact(FILE *handle, void *destination, size_t size)
{
    return fread(destination, 1, size, handle) == size;
}

/*
 * Minimal RIFF/WAVE reader for 16-bit PCM. Anything else is rejected and the
 * synthesised effect is kept, which is the documented fallback.
 */
static bool LoadWav(const char *path, SfxSample *out)
{
    FILE *handle;
    char riff[12];
    RiffChunkHeader chunk;
    unsigned short format = 0;
    unsigned short channels = 0;
    unsigned int sampleRate = 0;
    unsigned short bitsPerSample = 0;
    bool haveFormat = false;

    handle = fopen(path, "rb");
    if (!handle) {
        return false;
    }
    if (!ReadExact(handle, riff, sizeof(riff)) ||
        memcmp(riff, "RIFF", 4) != 0 || memcmp(riff + 8, "WAVE", 4) != 0) {
        fclose(handle);
        return false;
    }

    while (ReadExact(handle, &chunk, sizeof(chunk))) {
        if (memcmp(chunk.id, "fmt ", 4) == 0) {
            unsigned char fmt[16];
            if (chunk.size < sizeof(fmt) || !ReadExact(handle, fmt, sizeof(fmt))) {
                break;
            }
            format        = (unsigned short)(fmt[0]  | (fmt[1]  << 8));
            channels      = (unsigned short)(fmt[2]  | (fmt[3]  << 8));
            sampleRate    = (unsigned int)  (fmt[4]  | (fmt[5]  << 8) |
                                            (fmt[6]  << 16) | ((unsigned int)fmt[7] << 24));
            bitsPerSample = (unsigned short)(fmt[14] | (fmt[15] << 8));
            haveFormat = true;
            if (chunk.size > sizeof(fmt)) {
                fseek(handle, (long)(chunk.size - sizeof(fmt)), SEEK_CUR);
            }
        } else if (memcmp(chunk.id, "data", 4) == 0) {
            unsigned int frameCount;
            unsigned int neededBytes;
            short *destination;
            unsigned int i;

            if (!haveFormat || format != 1 || bitsPerSample != 16 ||
                channels < 1 || channels > 2 || sampleRate == 0) {
                break;
            }
            frameCount = chunk.size / (unsigned int)(2 * channels);
            if (frameCount == 0) {
                break;
            }
            neededBytes = frameCount * 2u * 2u;    /* always stored as stereo */
            if (g_samplePoolUsed + neededBytes > SAMPLE_POOL_BYTES) {
                break;   /* pool exhausted: keep the synthesised effect */
            }

            destination = (short *)(g_samplePool + g_samplePoolUsed);
            for (i = 0; i < frameCount; ++i) {
                short frame[2];
                if (!ReadExact(handle, frame, (size_t)(2 * channels))) {
                    fclose(handle);
                    return false;
                }
                destination[i * 2 + 0] = frame[0];
                destination[i * 2 + 1] = (channels == 2) ? frame[1] : frame[0];
            }
            g_samplePoolUsed += neededBytes;

            out->samples = destination;
            out->frameCount = (int)frameCount;
            out->sampleRate = (int)sampleRate;
            out->loaded = true;
            fclose(handle);
            return true;
        } else {
            if (fseek(handle, (long)chunk.size, SEEK_CUR) != 0) {
                break;
            }
        }
        /* RIFF chunks are word aligned. */
        if (chunk.size & 1u) {
            fseek(handle, 1, SEEK_CUR);
        }
    }

    fclose(handle);
    return false;
}

static void LoadOptionalSamples(void)
{
    char path[STORAGE_PATH_MAX];
    char relative[64];
    int i;

    for (i = 0; i < SFX_COUNT; ++i) {
        snprintf(relative, sizeof(relative), "sounds/%s", kSfx[i].fileName);
        if (!Storage_ResolvePath(relative, path, sizeof(path))) {
            continue;
        }
        LoadWav(path, &g_samples[i]);
    }
}

/* --- Synthesis ---------------------------------------------------------- */
static float NoiseSample(unsigned int *state)
{
    *state ^= *state << 13;
    *state ^= *state >> 17;
    *state ^= *state << 5;
    return ((float)(*state & 0xFFFFu) / 32767.5f) - 1.0f;
}

/* Short attack, linear decay: keeps effects punchy without clicking. */
static float Envelope(float elapsed, float duration)
{
    const float attack = 0.008f;

    if (elapsed >= duration) {
        return 0.0f;
    }
    if (elapsed < attack) {
        return elapsed / attack;
    }
    return 1.0f - ((elapsed - attack) / (duration - attack));
}

static float RenderVoice(Voice *voice, float step)
{
    const SfxDefinition *definition = &kSfx[voice->id];
    float progress;
    float frequency;
    float value;

    if (voice->elapsed >= definition->duration) {
        voice->active = false;
        return 0.0f;
    }

    progress = voice->elapsed / definition->duration;
    frequency = definition->startFrequency +
                (definition->endFrequency - definition->startFrequency) * progress;

    switch (definition->waveform) {
        case WAVE_NOISE:
            value = NoiseSample(&voice->noiseState);
            break;
        case WAVE_TRIANGLE:
            /* Phase runs 0..1; map to a -1..1 triangle. */
            value = 4.0f * fabsf(voice->phase - 0.5f) - 1.0f;
            break;
        case WAVE_SQUARE:
        default:
            value = (voice->phase < 0.5f) ? 1.0f : -1.0f;
            break;
    }

    voice->phase += frequency * step;
    voice->phase -= floorf(voice->phase);
    voice->elapsed += step;

    return value * definition->amplitude * Envelope(voice->elapsed, definition->duration);
}

static void RenderSampleVoice(Voice *voice, float step, float *left, float *right)
{
    const SfxSample *sample = &g_samples[voice->id];
    int index;

    *left = 0.0f;
    *right = 0.0f;

    index = (int)voice->sampleCursor;
    if (index < 0 || index >= sample->frameCount) {
        voice->active = false;
        return;
    }
    *left  = (float)sample->samples[index * 2 + 0] / 32768.0f;
    *right = (float)sample->samples[index * 2 + 1] / 32768.0f;

    /* Advance at the ratio between the clip rate and the output rate. */
    voice->sampleCursor += (float)sample->sampleRate * step;
    voice->elapsed += step;
}

/* --- Voice management (audio thread) ------------------------------------ */
static void StartVoice(SfxId id)
{
    int i;
    int slot = -1;
    float oldest = -1.0f;

    for (i = 0; i < VOICE_COUNT; ++i) {
        if (!g_voices[i].active) {
            slot = i;
            break;
        }
        if (g_voices[i].elapsed > oldest) {
            oldest = g_voices[i].elapsed;
            slot = i;   /* steal the voice closest to finishing */
        }
    }
    if (slot < 0) {
        return;
    }

    memset(&g_voices[slot], 0, sizeof(g_voices[slot]));
    g_voices[slot].active = true;
    g_voices[slot].id = id;
    g_voices[slot].isSample = g_samples[id].loaded;
    g_voices[slot].noiseState = 0x1F123BB5u + (unsigned int)id * 2654435761u;
}

static void DrainRequests(void)
{
    while (g_requestTail != g_requestHead) {
        int id = g_requests[g_requestTail % REQUEST_QUEUE_SIZE];
        g_requestTail++;
        if (id >= 0 && id < SFX_COUNT) {
            StartVoice((SfxId)id);
        }
    }
}

static short ClampToPcm(float value)
{
    int scaled = (int)(value * 32767.0f);

    if (scaled >  32767) scaled =  32767;
    if (scaled < -32768) scaled = -32768;
    return (short)scaled;
}

static void AudioCallback(void *buffer, unsigned int frames, void *userData)
{
    short *output = (short *)buffer;
    const float step = 1.0f / (float)AUDIO_SAMPLE_RATE;
    float volume = (float)g_sfxVolume / (float)VOLUME_MAX;
    unsigned int frame;

    (void)userData;

    DrainRequests();

    for (frame = 0; frame < frames; ++frame) {
        float left = 0.0f;
        float right = 0.0f;
        int i;

        for (i = 0; i < VOICE_COUNT; ++i) {
            Voice *voice = &g_voices[i];

            if (!voice->active) {
                continue;
            }
            if (voice->isSample) {
                float sampleLeft;
                float sampleRight;
                RenderSampleVoice(voice, step, &sampleLeft, &sampleRight);
                left  += sampleLeft;
                right += sampleRight;
            } else {
                float value = RenderVoice(voice, step);
                left  += value;
                right += value;
            }
        }

        /* Soft headroom so several simultaneous effects do not clip hard. */
        left  *= volume * 0.6f;
        right *= volume * 0.6f;

        output[frame * 2 + 0] = ClampToPcm(left);
        output[frame * 2 + 1] = ClampToPcm(right);
    }
}

/* --- Public API --------------------------------------------------------- */
bool Audio_Init(void)
{
    if (g_initialised) {
        return true;
    }

    memset(g_voices, 0, sizeof(g_voices));
    memset(g_samples, 0, sizeof(g_samples));
    g_samplePoolUsed = 0;
    g_requestHead = 0;
    g_requestTail = 0;

    LoadOptionalSamples();

    if (pspAudioInit() < 0) {
        return false;
    }
    pspAudioSetChannelCallback(AUDIO_CHANNEL, AudioCallback, (void *)0);
    pspAudioSetVolume(AUDIO_CHANNEL, PSP_VOLUME_MAX, PSP_VOLUME_MAX);

    g_initialised = true;
    return true;
}

void Audio_Shutdown(void)
{
    if (!g_initialised) {
        return;
    }
    pspAudioSetChannelCallback(AUDIO_CHANNEL, (pspAudioCallback_t)0, (void *)0);
    pspAudioEnd();
    g_initialised = false;
}

void Audio_PlaySfx(SfxId id)
{
    unsigned int head;

    if (!g_initialised || id < 0 || id >= SFX_COUNT || g_sfxVolume <= 0) {
        return;
    }
    head = g_requestHead;
    /* Drop the request rather than block if the mixer has fallen behind. */
    if (head - g_requestTail >= REQUEST_QUEUE_SIZE) {
        return;
    }
    g_requests[head % REQUEST_QUEUE_SIZE] = (int)id;
    g_requestHead = head + 1;
}

void Audio_SetSfxVolume(int volume)
{
    if (volume < 0) volume = 0;
    if (volume > VOLUME_MAX) volume = VOLUME_MAX;
    g_sfxVolume = volume;
}

void Audio_SetMusicVolume(int volume)
{
    if (volume < 0) volume = 0;
    if (volume > VOLUME_MAX) volume = VOLUME_MAX;
    g_musicVolume = volume;
}

void Audio_Update(void)
{
    /* Voices are advanced by the audio callback; nothing to do per frame yet.
     * Kept so the call site is stable once streaming music is added. */
}

bool Audio_UsingSample(SfxId id)
{
    if (id < 0 || id >= SFX_COUNT) {
        return false;
    }
    return g_samples[id].loaded;
}
