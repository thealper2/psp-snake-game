/*
 * graphics.h - PSP GU setup and immediate-mode 2D primitives.
 *
 * All colours are PSP native 0xAABBGGRR. Use GFX_RGBA() to build them.
 * Every draw call batches its vertices into the current display list via
 * sceGuGetMemory(), so no per-frame heap allocation takes place.
 */
#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <stdbool.h>

typedef unsigned int Color;

#define GFX_RGBA(r, g, b, a) \
    ((Color)(((a) << 24) | ((b) << 16) | ((g) << 8) | (r)))
#define GFX_RGB(r, g, b) GFX_RGBA(r, g, b, 255)

/* Replaces the alpha channel of an existing colour (0..255). */
Color Gfx_WithAlpha(Color color, int alpha);
/* Linear blend between two colours, t in 0..1. */
Color Gfx_Lerp(Color a, Color b, float t);
/* Multiplies the RGB channels by a scalar, keeping alpha. */
Color Gfx_Scale(Color color, float factor);

bool Gfx_Init(void);
void Gfx_Shutdown(void);

void Gfx_BeginFrame(void);
void Gfx_EndFrame(void);

void Gfx_Clear(Color color);

/* Normal alpha blending is the default; additive is used for glow passes. */
void Gfx_SetBlendAlpha(void);
void Gfx_SetBlendAdditive(void);

void Gfx_FillRect(int x, int y, int w, int h, Color color);
void Gfx_GradientRectV(int x, int y, int w, int h, Color top, Color bottom);
void Gfx_GradientRectH(int x, int y, int w, int h, Color left, Color right);
void Gfx_RectOutline(int x, int y, int w, int h, int thickness, Color color);
/* Chamfered rectangle: cheap stand-in for rounded corners, 3 sprites. */
void Gfx_RoundedRect(int x, int y, int w, int h, int radius, Color color);
void Gfx_RoundedRectOutline(int x, int y, int w, int h, int radius,
                            int thickness, Color color);
/* Additive halo drawn as concentric fading rectangles. */
void Gfx_Glow(int x, int y, int w, int h, int layers, int spread, Color color);
void Gfx_HLine(int x, int y, int w, Color color);
void Gfx_VLine(int x, int y, int h, Color color);

/* --- Texture support (used by the font module) -------------------------- */
void Gfx_BindTexture(const void *pixels, int width, int height, bool linear);
void Gfx_UnbindTexture(void);

/* Textured, colour-modulated quad. Texture coordinates are in texels. */
typedef struct {
    short u, v;
    Color color;
    short x, y, z;
} GfxTexVertex;

/* Submits count/2 sprite pairs built by the caller. */
void Gfx_DrawTexSprites(const GfxTexVertex *vertices, int vertexCount);
/* Allocates vertexCount vertices from the display list (valid for this frame). */
GfxTexVertex *Gfx_AllocTexVertices(int vertexCount);

#endif /* GRAPHICS_H */
