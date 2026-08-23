/*
 * audio.h - Sound effect playback.
 *
 * Effects are synthesised on the audio thread by default, so the game ships
 * with working sound and no binary assets. If a matching WAV file is present
 * in the assets directory at start-up it is loaded and used instead, which is
 * the hook for replacing the placeholders with real audio later.
 *
 * See assets/sounds/README.md for the expected file names and format.
 */
#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>

typedef enum {
    SFX_MENU_MOVE = 0,
    SFX_MENU_SELECT,
    SFX_MENU_BACK,
    SFX_EAT,
    SFX_BONUS,
    SFX_PAUSE,
    SFX_GAME_OVER,
    SFX_HIGH_SCORE,
    SFX_COUNT
} SfxId;

bool Audio_Init(void);
void Audio_Shutdown(void);

/* Safe to call from the game thread; the request is queued for the mixer. */
void Audio_PlaySfx(SfxId id);

/* Volumes are 0..10 to match the settings menu. */
void Audio_SetSfxVolume(int volume);
void Audio_SetMusicVolume(int volume);

/* Called once per frame; drives music looping and voice bookkeeping. */
void Audio_Update(void);

/* True when a real WAV replaced the synthesised placeholder. */
bool Audio_UsingSample(SfxId id);

#endif /* AUDIO_H */
