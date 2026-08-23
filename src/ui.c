/*
 * ui.c - Shared menu widgets.
 */
#include "ui.h"
#include "config.h"
#include "font.h"

#include <math.h>
#include <string.h>

#define BACKDROP_CELL        24
#define BACKDROP_SNAKE_LEN   14
#define BACKDROP_SNAKE_SIZE  10
#define MENU_ITEM_HEIGHT     26
#define HINT_BAR_HEIGHT      20

void UI_DrawBackground(const Theme *theme, float time)
{
    int i;
    float drift;

    Gfx_GradientRectV(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT,
                      theme->backgroundTop, theme->backgroundBottom);

    /* Slowly drifting dot grid gives the flat background some depth. */
    drift = time * 9.0f;
    drift -= floorf(drift / BACKDROP_CELL) * BACKDROP_CELL;
    for (i = -1; i * BACKDROP_CELL < SCREEN_WIDTH + BACKDROP_CELL; ++i) {
        int j;
        int x = (int)((float)(i * BACKDROP_CELL) + drift);
        for (j = -1; j * BACKDROP_CELL < SCREEN_HEIGHT + BACKDROP_CELL; ++j) {
            int y = (int)((float)(j * BACKDROP_CELL) + drift * 0.5f);
            Gfx_FillRect(x, y, 2, 2, Gfx_WithAlpha(theme->boardGrid, 70));
        }
    }

    /* A snake silhouette wanders across the backdrop on a sine path. */
    Gfx_SetBlendAdditive();
    for (i = BACKDROP_SNAKE_LEN - 1; i >= 0; --i) {
        float phase = time * 0.55f - (float)i * 0.055f;
        float x = SCREEN_WIDTH * 0.5f + cosf(phase) * (SCREEN_WIDTH * 0.42f);
        float y = SCREEN_HEIGHT * 0.5f + sinf(phase * 1.7f) * (SCREEN_HEIGHT * 0.34f);
        int alpha = 40 - i * 2;
        if (alpha < 8) {
            alpha = 8;
        }
        Gfx_FillRect((int)x - BACKDROP_SNAKE_SIZE / 2,
                     (int)y - BACKDROP_SNAKE_SIZE / 2,
                     BACKDROP_SNAKE_SIZE, BACKDROP_SNAKE_SIZE,
                     Gfx_WithAlpha(theme->snakeBody, alpha));
    }
    Gfx_SetBlendAlpha();

    /* Vignette: darker bands top and bottom keep text legible. */
    Gfx_GradientRectV(0, 0, SCREEN_WIDTH, 40,
                      GFX_RGBA(0, 0, 0, 90), GFX_RGBA(0, 0, 0, 0));
    Gfx_GradientRectV(0, SCREEN_HEIGHT - 40, SCREEN_WIDTH, 40,
                      GFX_RGBA(0, 0, 0, 0), GFX_RGBA(0, 0, 0, 110));
}

void UI_DrawPanel(int x, int y, int w, int h, const Theme *theme)
{
    Gfx_RoundedRect(x, y, w, h, 5, theme->panel);
    Gfx_RoundedRectOutline(x, y, w, h, 5, 1, Gfx_WithAlpha(theme->panelBorder, 110));
}

void UI_DrawTitle(int centerX, int y, const char *text, const Theme *theme,
                  float time)
{
    /* Integer scale keeps the glyph edges sharp when the atlas is magnified. */
    const float scale = 2.0f;
    static const int kOffsets[4][2] = { { -2, 0 }, { 2, 0 }, { 0, -2 }, { 0, 2 } };
    float breathe = 0.5f + 0.5f * sinf(time * 2.0f);
    int haloAlpha = 26 + (int)(breathe * 22.0f);
    int i;

    if (!text) {
        return;
    }

    /* Halo built from offset copies of the text itself, so it follows the
     * letter shapes instead of boxing them in. */
    Gfx_SetBlendAdditive();
    for (i = 0; i < 4; ++i) {
        Font_DrawAligned(centerX + kOffsets[i][0], y + kOffsets[i][1], scale,
                         Gfx_WithAlpha(theme->textAccent, haloAlpha),
                         FONT_ALIGN_CENTER, text);
    }
    Gfx_SetBlendAlpha();

    Font_DrawAligned(centerX + 2, y + 2, scale,
                     GFX_RGBA(0, 0, 0, 130), FONT_ALIGN_CENTER, text);
    Font_DrawAligned(centerX, y, scale, theme->textPrimary, FONT_ALIGN_CENTER, text);
}

void UI_DrawSubtitle(int centerX, int y, const char *text, const Theme *theme)
{
    Font_DrawAligned(centerX, y, 1.0f, theme->textDim, FONT_ALIGN_CENTER, text);
}

void UI_DrawMenuItem(int x, int y, int w, const char *label, const char *value,
                     bool selected, const Theme *theme, float time)
{
    int textY = y + (MENU_ITEM_HEIGHT - Font_LineHeight(1.0f)) / 2;
    Color labelColor = selected ? theme->textPrimary : theme->textSecondary;

    if (selected) {
        float pulse = 0.5f + 0.5f * sinf(time * 5.0f);
        int alpha = 45 + (int)(pulse * 40.0f);

        Gfx_RoundedRect(x, y, w, MENU_ITEM_HEIGHT, 4,
                        Gfx_WithAlpha(theme->textAccent, alpha));
        /* Accent bar marks the selection without moving the text. */
        Gfx_FillRect(x, y + 3, 3, MENU_ITEM_HEIGHT - 6, theme->textAccent);
    }

    Font_Draw(x + 12, textY, 1.0f, labelColor, label);

    if (value) {
        Font_DrawAligned(x + w - 12, textY, 1.0f,
                         selected ? theme->textAccent : theme->textDim,
                         FONT_ALIGN_RIGHT, value);
    }
}

void UI_DrawHints(const char *text, const Theme *theme)
{
    int y = SCREEN_HEIGHT - HINT_BAR_HEIGHT;

    /* Opaque: this strip sits over the in-game HUD on overlay screens. */
    Gfx_FillRect(0, y, SCREEN_WIDTH, HINT_BAR_HEIGHT, Gfx_WithAlpha(theme->hud, 255));
    Gfx_HLine(0, y, SCREEN_WIDTH, Gfx_WithAlpha(theme->panelBorder, 70));
    Font_DrawAligned(SCREEN_WIDTH / 2, y + 3, 1.0f, theme->textDim,
                     FONT_ALIGN_CENTER, text);
}

void UI_DimScreen(int alpha)
{
    Gfx_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, GFX_RGBA(0, 0, 0, alpha));
}

void UI_DrawBar(int x, int y, int w, int h, float fill, Color color,
                const Theme *theme)
{
    int filled;

    if (fill < 0.0f) fill = 0.0f;
    if (fill > 1.0f) fill = 1.0f;
    filled = (int)((float)(w - 2) * fill);

    Gfx_FillRect(x, y, w, h, Gfx_WithAlpha(theme->boardBackground, 220));
    Gfx_RectOutline(x, y, w, h, 1, Gfx_WithAlpha(theme->panelBorder, 120));
    if (filled > 0) {
        Gfx_FillRect(x + 1, y + 1, filled, h - 2, color);
    }
}
