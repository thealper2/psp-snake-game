/*
 * graphics.c - PSP GU setup and 2D primitive rendering.
 */
#include "graphics.h"
#include "config.h"

#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <string.h>

/* Display list. 256 KB is ample for the few thousand sprites we submit. */
#define DISPLAY_LIST_SIZE (256 * 1024)
static unsigned int __attribute__((aligned(16))) g_displayList[DISPLAY_LIST_SIZE / 4];

/* Untransformed 2D vertex: colour must precede position for the GE. */
typedef struct {
    Color color;
    short x, y, z;
} SolidVertex;

static bool g_initialised = false;
static bool g_frameActive = false;

/* --- VRAM allocation ---------------------------------------------------- */
/* The GU addresses VRAM as offsets from the start of the 2 MB block. */
#define VRAM_TOTAL_BYTES (2 * 1024 * 1024)
static unsigned int g_vramOffset = 0;

static unsigned int BytesPerPixel(unsigned int psm)
{
    switch (psm) {
        case GU_PSM_T8:     return 1;
        case GU_PSM_5650:
        case GU_PSM_5551:
        case GU_PSM_4444:
        case GU_PSM_T16:    return 2;
        default:            return 4; /* GU_PSM_8888 / T32 */
    }
}

/*
 * Reserves a block of VRAM and returns its offset from the VRAM base, which is
 * the form sceGuDrawBuffer() and friends expect. Returns NULL when full.
 */
static void *AllocVramOffset(int width, int height, unsigned int psm)
{
    unsigned int size = (unsigned int)width * (unsigned int)height * BytesPerPixel(psm);
    unsigned int result;

    size = (size + 15u) & ~15u;
    if (g_vramOffset + size > VRAM_TOTAL_BYTES) {
        return (void *)0;
    }
    result = g_vramOffset;
    g_vramOffset += size;
    return (void *)result;
}

/* --- Colour helpers ----------------------------------------------------- */
Color Gfx_WithAlpha(Color color, int alpha)
{
    if (alpha < 0)   alpha = 0;
    if (alpha > 255) alpha = 255;
    return (color & 0x00FFFFFFu) | ((unsigned int)alpha << 24);
}

static int LerpChannel(int a, int b, float t)
{
    int v = a + (int)((float)(b - a) * t);
    if (v < 0)   v = 0;
    if (v > 255) v = 255;
    return v;
}

Color Gfx_Lerp(Color a, Color b, float t)
{
    if (t <= 0.0f) return a;
    if (t >= 1.0f) return b;
    return GFX_RGBA(LerpChannel((int)( a        & 0xFF), (int)( b        & 0xFF), t),
                    LerpChannel((int)((a >> 8)  & 0xFF), (int)((b >> 8)  & 0xFF), t),
                    LerpChannel((int)((a >> 16) & 0xFF), (int)((b >> 16) & 0xFF), t),
                    LerpChannel((int)((a >> 24) & 0xFF), (int)((b >> 24) & 0xFF), t));
}

Color Gfx_Scale(Color color, float factor)
{
    int r = (int)((float)( color        & 0xFF) * factor);
    int g = (int)((float)((color >> 8)  & 0xFF) * factor);
    int b = (int)((float)((color >> 16) & 0xFF) * factor);
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    if (r < 0) r = 0;
    if (g < 0) g = 0;
    if (b < 0) b = 0;
    return GFX_RGBA(r, g, b, (int)((color >> 24) & 0xFF));
}

/* --- Lifecycle ---------------------------------------------------------- */
bool Gfx_Init(void)
{
    void *drawBuffer;
    void *dispBuffer;
    void *depthBuffer;

    if (g_initialised) {
        return true;
    }

    g_vramOffset = 0;
    drawBuffer  = AllocVramOffset(BUFFER_WIDTH, SCREEN_HEIGHT, GU_PSM_8888);
    dispBuffer  = AllocVramOffset(BUFFER_WIDTH, SCREEN_HEIGHT, GU_PSM_8888);
    depthBuffer = AllocVramOffset(BUFFER_WIDTH, SCREEN_HEIGHT, GU_PSM_4444);

    sceGuInit();
    sceGuStart(GU_DIRECT, g_displayList);

    sceGuDrawBuffer(GU_PSM_8888, drawBuffer, BUFFER_WIDTH);
    sceGuDispBuffer(SCREEN_WIDTH, SCREEN_HEIGHT, dispBuffer, BUFFER_WIDTH);
    sceGuDepthBuffer(depthBuffer, BUFFER_WIDTH);

    /* The GE works in a 4096x4096 space centred on the screen. */
    sceGuOffset(2048 - (SCREEN_WIDTH / 2), 2048 - (SCREEN_HEIGHT / 2));
    sceGuViewport(2048, 2048, SCREEN_WIDTH, SCREEN_HEIGHT);
    sceGuDepthRange(65535, 0);

    sceGuScissor(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);

    /* Pure 2D: no depth testing, no culling. */
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDepthMask(GU_TRUE);
    sceGuDisable(GU_CULL_FACE);
    sceGuDisable(GU_LIGHTING);
    sceGuDisable(GU_TEXTURE_2D);

    sceGuShadeModel(GU_SMOOTH);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexWrap(GU_CLAMP, GU_CLAMP);

    sceGuFinish();
    sceGuSync(0, 0);

    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    g_initialised = true;
    return true;
}

void Gfx_Shutdown(void)
{
    if (!g_initialised) {
        return;
    }
    sceGuDisplay(GU_FALSE);
    sceGuTerm();
    g_initialised = false;
}

void Gfx_BeginFrame(void)
{
    if (!g_initialised || g_frameActive) {
        return;
    }
    sceGuStart(GU_DIRECT, g_displayList);
    g_frameActive = true;
}

void Gfx_EndFrame(void)
{
    if (!g_initialised || !g_frameActive) {
        return;
    }
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();   /* caps the frame rate at 60 Hz */
    sceGuSwapBuffers();
    g_frameActive = false;
}

void Gfx_Clear(Color color)
{
    sceGuClearColor(color);
    sceGuClear(GU_COLOR_BUFFER_BIT);
}

void Gfx_SetBlendAlpha(void)
{
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
}

void Gfx_SetBlendAdditive(void)
{
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_FIX, 0, 0xFFFFFFFF);
}

/* --- Primitives --------------------------------------------------------- */
static SolidVertex *AllocSolid(int count)
{
    return (SolidVertex *)sceGuGetMemory((unsigned int)count * sizeof(SolidVertex));
}

void Gfx_FillRect(int x, int y, int w, int h, Color color)
{
    SolidVertex *v;

    if (w <= 0 || h <= 0 || (color >> 24) == 0) {
        return;
    }
    v = AllocSolid(2);
    if (!v) {
        return;
    }
    v[0].color = color;
    v[0].x = (short)x;
    v[0].y = (short)y;
    v[0].z = 0;
    v[1].color = color;
    v[1].x = (short)(x + w);
    v[1].y = (short)(y + h);
    v[1].z = 0;

    sceGuDisable(GU_TEXTURE_2D);
    sceGuDrawArray(GU_SPRITES,
                   GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D,
                   2, 0, v);
}

/*
 * Gradients need per-vertex colours, which GU_SPRITES does not interpolate,
 * so they are drawn as two triangles instead.
 */
static void GradientQuad(int x, int y, int w, int h,
                         Color c0, Color c1, Color c2, Color c3)
{
    SolidVertex *v;

    if (w <= 0 || h <= 0) {
        return;
    }
    v = AllocSolid(6);
    if (!v) {
        return;
    }
    /* Triangle 1: top-left, top-right, bottom-right */
    v[0].color = c0; v[0].x = (short)x;       v[0].y = (short)y;       v[0].z = 0;
    v[1].color = c1; v[1].x = (short)(x + w); v[1].y = (short)y;       v[1].z = 0;
    v[2].color = c2; v[2].x = (short)(x + w); v[2].y = (short)(y + h); v[2].z = 0;
    /* Triangle 2: top-left, bottom-right, bottom-left */
    v[3].color = c0; v[3].x = (short)x;       v[3].y = (short)y;       v[3].z = 0;
    v[4].color = c2; v[4].x = (short)(x + w); v[4].y = (short)(y + h); v[4].z = 0;
    v[5].color = c3; v[5].x = (short)x;       v[5].y = (short)(y + h); v[5].z = 0;

    sceGuDisable(GU_TEXTURE_2D);
    sceGuDrawArray(GU_TRIANGLES,
                   GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D,
                   6, 0, v);
}

void Gfx_GradientRectV(int x, int y, int w, int h, Color top, Color bottom)
{
    GradientQuad(x, y, w, h, top, top, bottom, bottom);
}

void Gfx_GradientRectH(int x, int y, int w, int h, Color left, Color right)
{
    GradientQuad(x, y, w, h, left, right, right, left);
}

void Gfx_HLine(int x, int y, int w, Color color)
{
    Gfx_FillRect(x, y, w, 1, color);
}

void Gfx_VLine(int x, int y, int h, Color color)
{
    Gfx_FillRect(x, y, 1, h, color);
}

void Gfx_RectOutline(int x, int y, int w, int h, int thickness, Color color)
{
    if (thickness <= 0 || w <= 0 || h <= 0) {
        return;
    }
    if (thickness * 2 >= w || thickness * 2 >= h) {
        Gfx_FillRect(x, y, w, h, color);
        return;
    }
    Gfx_FillRect(x, y, w, thickness, color);                          /* top    */
    Gfx_FillRect(x, y + h - thickness, w, thickness, color);          /* bottom */
    Gfx_FillRect(x, y + thickness, thickness, h - thickness * 2, color);
    Gfx_FillRect(x + w - thickness, y + thickness, thickness, h - thickness * 2, color);
}

void Gfx_RoundedRect(int x, int y, int w, int h, int radius, Color color)
{
    int limit;

    if (w <= 0 || h <= 0) {
        return;
    }
    /*
     * The chamfer is three bands; if the radius approaches half the size the
     * middle band collapses and the shape degenerates into a plus. Cap the
     * radius at a third of the smaller side to keep it reading as a rectangle.
     */
    limit = ((w < h) ? w : h) / 3;
    if (radius > limit) {
        radius = limit;
    }
    if (radius <= 0 || radius * 2 >= w || radius * 2 >= h) {
        Gfx_FillRect(x, y, w, h, color);
        return;
    }
    /* Centre band plus two inset bands produce a chamfered silhouette. */
    Gfx_FillRect(x, y + radius, w, h - radius * 2, color);
    Gfx_FillRect(x + radius, y, w - radius * 2, radius, color);
    Gfx_FillRect(x + radius, y + h - radius, w - radius * 2, radius, color);
}

void Gfx_RoundedRectOutline(int x, int y, int w, int h, int radius,
                            int thickness, Color color)
{
    if (w <= 0 || h <= 0 || thickness <= 0) {
        return;
    }
    if (radius <= 0 || radius * 2 >= w || radius * 2 >= h) {
        Gfx_RectOutline(x, y, w, h, thickness, color);
        return;
    }
    Gfx_FillRect(x + radius, y, w - radius * 2, thickness, color);
    Gfx_FillRect(x + radius, y + h - thickness, w - radius * 2, thickness, color);
    Gfx_FillRect(x, y + radius, thickness, h - radius * 2, color);
    Gfx_FillRect(x + w - thickness, y + radius, thickness, h - radius * 2, color);
    /* Corner steps approximate the chamfer used by Gfx_RoundedRect. */
    Gfx_FillRect(x + thickness, y + radius - thickness, radius - thickness, thickness, color);
    Gfx_FillRect(x + w - radius, y + radius - thickness, radius - thickness, thickness, color);
    Gfx_FillRect(x + thickness, y + h - radius, radius - thickness, thickness, color);
    Gfx_FillRect(x + w - radius, y + h - radius, radius - thickness, thickness, color);
}

void Gfx_Glow(int x, int y, int w, int h, int layers, int spread, Color color)
{
    int i;
    int baseAlpha = (int)((color >> 24) & 0xFF);

    if (layers <= 0 || spread <= 0) {
        return;
    }

    /*
     * Concentric rounded rects with a quadratic alpha falloff. Rounding the
     * corners and keeping the outer layers very faint avoids the stack of
     * hard-edged squares that a linear falloff produces on a dark background.
     */
    Gfx_SetBlendAdditive();
    for (i = layers; i >= 1; --i) {
        int pad = (spread * i) / layers;
        int alpha = (baseAlpha * (layers - i + 1) * (layers - i + 1)) /
                    ((layers + 1) * (layers + 1) * 2);
        if (alpha <= 0) {
            continue;
        }
        Gfx_RoundedRect(x - pad, y - pad, w + pad * 2, h + pad * 2, pad + 2,
                        Gfx_WithAlpha(color, alpha));
    }
    Gfx_SetBlendAlpha();
}

/* --- Textures ----------------------------------------------------------- */
void Gfx_BindTexture(const void *pixels, int width, int height, bool linear)
{
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexMode(GU_PSM_8888, 0, 0, 0);          /* no mipmaps, not swizzled */
    sceGuTexImage(0, width, height, width, pixels);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(linear ? GU_LINEAR : GU_NEAREST,
                   linear ? GU_LINEAR : GU_NEAREST);
    sceGuTexScale(1.0f, 1.0f);                   /* texture coords in texels */
    sceGuTexOffset(0.0f, 0.0f);
}

void Gfx_UnbindTexture(void)
{
    sceGuDisable(GU_TEXTURE_2D);
}

GfxTexVertex *Gfx_AllocTexVertices(int vertexCount)
{
    if (vertexCount <= 0) {
        return (GfxTexVertex *)0;
    }
    return (GfxTexVertex *)sceGuGetMemory((unsigned int)vertexCount * sizeof(GfxTexVertex));
}

void Gfx_DrawTexSprites(const GfxTexVertex *vertices, int vertexCount)
{
    if (!vertices || vertexCount < 2) {
        return;
    }
    sceGuDrawArray(GU_SPRITES,
                   GU_TEXTURE_16BIT | GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D,
                   vertexCount, 0, vertices);
}
