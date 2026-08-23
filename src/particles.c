/*
 * particles.c - Fixed-size particle pool.
 */
#include "particles.h"
#include "config.h"

#include <math.h>
#include <string.h>

#define PARTICLE_GRAVITY   140.0f
#define PARTICLE_DRAG      0.90f
#define PARTICLE_MIN_LIFE  0.30f
#define PARTICLE_MAX_LIFE  0.75f
#define PARTICLE_BASE_SIZE 3.0f

typedef struct {
    float x, y;
    float vx, vy;
    float life;
    float maxLife;
    float size;
    Color color;
    bool active;
} Particle;

static Particle g_particles[MAX_PARTICLES];
static int g_nextSlot = 0;
static unsigned int g_rng = 0x2545F491u;

static unsigned int NextRandom(void)
{
    g_rng ^= g_rng << 13;
    g_rng ^= g_rng >> 17;
    g_rng ^= g_rng << 5;
    return g_rng;
}

static float RandomUnit(void)
{
    return (float)(NextRandom() & 0xFFFFu) / 65535.0f;
}

void Particles_Reset(void)
{
    memset(g_particles, 0, sizeof(g_particles));
    g_nextSlot = 0;
}

/* Round-robin allocation: a burst never fails, it just recycles old slots. */
static Particle *AcquireSlot(void)
{
    Particle *p = &g_particles[g_nextSlot];
    g_nextSlot = (g_nextSlot + 1) % MAX_PARTICLES;
    return p;
}

static void Emit(float x, float y, float vx, float vy, Color color)
{
    Particle *p = AcquireSlot();

    p->x = x;
    p->y = y;
    p->vx = vx;
    p->vy = vy;
    p->maxLife = PARTICLE_MIN_LIFE +
                 RandomUnit() * (PARTICLE_MAX_LIFE - PARTICLE_MIN_LIFE);
    p->life = p->maxLife;
    p->size = PARTICLE_BASE_SIZE + RandomUnit() * 2.0f;
    p->color = color;
    p->active = true;
}

void Particles_Burst(float x, float y, int count, Color color, float speed)
{
    int i;

    for (i = 0; i < count; ++i) {
        float angle = RandomUnit() * 6.2831853f;
        float magnitude = speed * (0.35f + RandomUnit() * 0.65f);
        Emit(x, y, cosf(angle) * magnitude, sinf(angle) * magnitude, color);
    }
}

void Particles_Ring(float x, float y, int count, Color color, float speed)
{
    int i;

    if (count <= 0) {
        return;
    }
    for (i = 0; i < count; ++i) {
        float angle = 6.2831853f * (float)i / (float)count;
        Emit(x, y, cosf(angle) * speed, sinf(angle) * speed, color);
    }
}

void Particles_Update(float deltaTime)
{
    int i;
    float drag = 1.0f - (1.0f - PARTICLE_DRAG) * (deltaTime * 60.0f);

    if (drag < 0.0f) {
        drag = 0.0f;
    }

    for (i = 0; i < MAX_PARTICLES; ++i) {
        Particle *p = &g_particles[i];

        if (!p->active) {
            continue;
        }
        p->life -= deltaTime;
        if (p->life <= 0.0f) {
            p->active = false;
            continue;
        }
        p->vy += PARTICLE_GRAVITY * deltaTime;
        p->vx *= drag;
        p->vy *= drag;
        p->x += p->vx * deltaTime;
        p->y += p->vy * deltaTime;
    }
}

void Particles_Render(void)
{
    int i;

    Gfx_SetBlendAdditive();
    for (i = 0; i < MAX_PARTICLES; ++i) {
        const Particle *p = &g_particles[i];
        float fade;
        int size;
        int alpha;

        if (!p->active) {
            continue;
        }
        fade = p->life / p->maxLife;
        alpha = (int)(255.0f * fade);
        size = (int)(p->size * (0.4f + fade * 0.6f));
        if (size < 1) {
            size = 1;
        }
        Gfx_FillRect((int)p->x - size / 2, (int)p->y - size / 2, size, size,
                     Gfx_WithAlpha(p->color, alpha));
    }
    Gfx_SetBlendAlpha();
}

int Particles_ActiveCount(void)
{
    int i;
    int count = 0;

    for (i = 0; i < MAX_PARTICLES; ++i) {
        if (g_particles[i].active) {
            count++;
        }
    }
    return count;
}
