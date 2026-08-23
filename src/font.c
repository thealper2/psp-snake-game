/*
 * font.c - Builds the glyph texture and draws text as batched sprites.
 */
#include "font.h"
#include "font_data.h"

#include <pspkernel.h>
#include <pspgu.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* PSP textures must have power-of-two dimensions. */
#define FONT_TEX_W 256
#define FONT_TEX_H 128

#if FONT_ATLAS_W > FONT_TEX_W || FONT_ATLAS_H > FONT_TEX_H
#error "Generated font atlas does not fit the texture"
#endif

/* Longest string we will draw in one batch; anything longer is truncated. */
#define FONT_MAX_BATCH_CHARS 128
#define FONT_SHADOW_OFFSET   1

static Color __attribute__((aligned(16))) g_fontTexture[FONT_TEX_W * FONT_TEX_H];
static bool g_initialised = false;

bool Font_Init(void)
{
    int y;
    int x;

    if (g_initialised) {
        return true;
    }

    memset(g_fontTexture, 0, sizeof(g_fontTexture));

    /*
     * The generated atlas stores one alpha byte per pixel. Expand it into
     * white texels whose alpha carries the glyph coverage, so vertex colours
     * can tint the text via GU_TFX_MODULATE.
     */
    for (y = 0; y < FONT_ATLAS_H; ++y) {
        for (x = 0; x < FONT_ATLAS_W; ++x) {
            unsigned int alpha = (unsigned char)kFontAlpha[y * FONT_ATLAS_W + x];
            g_fontTexture[y * FONT_TEX_W + x] = GFX_RGBA(255, 255, 255, (int)alpha);
        }
    }

    /* The GE reads texture memory directly, so flush the CPU write cache. */
    sceKernelDcacheWritebackRange(g_fontTexture, sizeof(g_fontTexture));

    g_initialised = true;
    return true;
}

void Font_Shutdown(void)
{
    g_initialised = false;
}

int Font_LineHeight(float scale)
{
    return (int)((float)FONT_CELL_H * scale);
}

int Font_CharWidth(float scale)
{
    return (int)((float)FONT_CELL_W * scale);
}

int Font_TextWidth(const char *text, float scale)
{
    if (!text) {
        return 0;
    }
    return (int)((float)(strlen(text) * FONT_CELL_W) * scale);
}

static int AlignOffset(const char *text, float scale, FontAlign align)
{
    switch (align) {
        case FONT_ALIGN_CENTER: return -Font_TextWidth(text, scale) / 2;
        case FONT_ALIGN_RIGHT:  return -Font_TextWidth(text, scale);
        default:                return 0;
    }
}

void Font_Draw(int x, int y, float scale, Color color, const char *text)
{
    GfxTexVertex *vertices;
    int cellW;
    int cellH;
    int count = 0;
    int i;
    size_t length;

    if (!g_initialised || !text || !*text || (color >> 24) == 0) {
        return;
    }

    length = strlen(text);
    if (length > FONT_MAX_BATCH_CHARS) {
        length = FONT_MAX_BATCH_CHARS;
    }

    vertices = Gfx_AllocTexVertices((int)length * 2);
    if (!vertices) {
        return;
    }

    cellW = Font_CharWidth(scale);
    cellH = Font_LineHeight(scale);
    if (cellW <= 0 || cellH <= 0) {
        return;
    }

    for (i = 0; i < (int)length; ++i) {
        unsigned char c = (unsigned char)text[i];
        int index;
        int su;
        int sv;
        int px = x + i * cellW;

        if (c == ' ') {
            continue;   /* nothing to rasterise; saves two vertices */
        }
        if (c < FONT_FIRST_CHAR || c > FONT_LAST_CHAR) {
            c = '?';
        }
        index = c - FONT_FIRST_CHAR;
        su = (index % FONT_COLS) * FONT_CELL_W;
        sv = (index / FONT_COLS) * FONT_CELL_H;

        vertices[count].u = (short)su;
        vertices[count].v = (short)sv;
        vertices[count].color = color;
        vertices[count].x = (short)px;
        vertices[count].y = (short)y;
        vertices[count].z = 0;
        ++count;

        vertices[count].u = (short)(su + FONT_CELL_W);
        vertices[count].v = (short)(sv + FONT_CELL_H);
        vertices[count].color = color;
        vertices[count].x = (short)(px + cellW);
        vertices[count].y = (short)(y + cellH);
        vertices[count].z = 0;
        ++count;
    }

    if (count == 0) {
        return;
    }

    Gfx_BindTexture(g_fontTexture, FONT_TEX_W, FONT_TEX_H, true);
    Gfx_DrawTexSprites(vertices, count);
    Gfx_UnbindTexture();
}

void Font_DrawAligned(int x, int y, float scale, Color color,
                      FontAlign align, const char *text)
{
    if (!text) {
        return;
    }
    Font_Draw(x + AlignOffset(text, scale, align), y, scale, color, text);
}

void Font_DrawShadowed(int x, int y, float scale, Color color,
                       FontAlign align, const char *text)
{
    int drawX;

    if (!text) {
        return;
    }
    drawX = x + AlignOffset(text, scale, align);
    Font_Draw(drawX + FONT_SHADOW_OFFSET, y + FONT_SHADOW_OFFSET, scale,
              GFX_RGBA(0, 0, 0, (int)((color >> 24) & 0xFF) * 3 / 4), text);
    Font_Draw(drawX, y, scale, color, text);
}

void Font_Printf(int x, int y, float scale, Color color,
                 FontAlign align, const char *format, ...)
{
    char buffer[FONT_MAX_BATCH_CHARS + 1];
    va_list args;

    if (!format) {
        return;
    }
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    buffer[sizeof(buffer) - 1] = '\0';

    Font_DrawAligned(x, y, scale, color, align, buffer);
}
