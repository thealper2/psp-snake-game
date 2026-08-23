/*
 * font.h - Textured bitmap text rendering.
 *
 * The glyph atlas is compiled into the binary (src/font_data.h) and expanded
 * into a single RGBA texture at start-up, so no asset files are needed at
 * runtime. Text is drawn as colour-modulated sprites in one batched draw call
 * per string.
 */
#ifndef FONT_H
#define FONT_H

#include "graphics.h"

typedef enum {
    FONT_ALIGN_LEFT = 0,
    FONT_ALIGN_CENTER,
    FONT_ALIGN_RIGHT
} FontAlign;

bool Font_Init(void);
void Font_Shutdown(void);

/* Glyph cell size at scale 1.0, in pixels. */
int  Font_LineHeight(float scale);
int  Font_CharWidth(float scale);
int  Font_TextWidth(const char *text, float scale);

void Font_Draw(int x, int y, float scale, Color color, const char *text);
void Font_DrawAligned(int x, int y, float scale, Color color,
                      FontAlign align, const char *text);
/* Draws a dark offset copy first so text stays readable over busy areas. */
void Font_DrawShadowed(int x, int y, float scale, Color color,
                       FontAlign align, const char *text);
void Font_Printf(int x, int y, float scale, Color color,
                 FontAlign align, const char *format, ...);

#endif /* FONT_H */
