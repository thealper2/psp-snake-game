/*
 * particles.h - Fixed-size particle pool for eat/death effects.
 *
 * The pool is preallocated; bursts recycle the oldest slots when full, so the
 * game loop never allocates.
 */
#ifndef PARTICLES_H
#define PARTICLES_H

#include "graphics.h"

void Particles_Reset(void);
void Particles_Burst(float x, float y, int count, Color color, float speed);
void Particles_Ring(float x, float y, int count, Color color, float speed);
void Particles_Update(float deltaTime);
void Particles_Render(void);
int  Particles_ActiveCount(void);

#endif /* PARTICLES_H */
