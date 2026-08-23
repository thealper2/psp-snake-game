/*
 * overlay.c - Splash, pause and game over screens.
 */
#include "overlay.h"
#include "audio.h"
#include "config.h"
#include "font.h"
#include "graphics.h"
#include "input.h"
#include "particles.h"
#include "ui.h"

#include <pspctrl.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define MENU_ITEM_HEIGHT     26
#define MENU_ITEM_SPACING    4
#define PAUSE_PANEL_WIDTH    220
#define GAMEOVER_PANEL_W     280
#define GAMEOVER_REVEAL_TIME 0.45f

/* --- Splash ------------------------------------------------------------- */
static float g_splashTime = 0.0f;
static bool  g_splashDone = false;

void Splash_Reset(void)
{
    g_splashTime = 0.0f;
    g_splashDone = false;
}

bool Splash_Update(float deltaTime)
{
    g_splashTime += deltaTime;

    /* Any of the confirm buttons skips the intro. */
    if (Input_Pressed(PSP_CTRL_CROSS | PSP_CTRL_START | PSP_CTRL_CIRCLE)) {
        g_splashDone = true;
    }
    if (g_splashTime >= SPLASH_DURATION) {
        g_splashDone = true;
    }
    return g_splashDone;
}

void Splash_Render(const Theme *theme)
{
    const int segmentCount = 8;
    const int segmentSize = 14;
    float progress;
    int fade;
    int i;

    Gfx_GradientRectV(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT,
                      theme->backgroundTop, theme->backgroundBottom);

    /* Fade in over the first third, hold, then fade out at the end. */
    progress = g_splashTime / SPLASH_DURATION;
    if (progress < 0.30f) {
        fade = (int)(255.0f * (progress / 0.30f));
    } else if (progress > 0.82f) {
        fade = (int)(255.0f * (1.0f - (progress - 0.82f) / 0.18f));
    } else {
        fade = 255;
    }
    if (fade < 0)   fade = 0;
    if (fade > 255) fade = 255;

    /* A snake slithers in from the left and settles under the title. */
    for (i = segmentCount - 1; i >= 0; --i) {
        float phase = g_splashTime * 3.2f - (float)i * 0.42f;
        float travel = g_splashTime / SPLASH_DURATION;
        float x;
        float y;
        int size = segmentSize - i;

        if (travel > 1.0f) {
            travel = 1.0f;
        }
        x = -40.0f + (SCREEN_WIDTH * 0.5f + 40.0f) * travel - (float)i * 12.0f;
        y = SCREEN_HEIGHT * 0.62f + sinf(phase) * 10.0f;

        if (size < 5) {
            size = 5;
        }
        Gfx_RoundedRect((int)x, (int)y, size, size, 2,
                        Gfx_WithAlpha(i == 0 ? theme->snakeHead : theme->snakeBody,
                                      fade));
    }

    Font_DrawAligned(SCREEN_WIDTH / 2, 92, 2.0f,
                     Gfx_WithAlpha(theme->textPrimary, fade),
                     FONT_ALIGN_CENTER, "PSP SNAKE");
    Font_DrawAligned(SCREEN_WIDTH / 2, 140, 1.0f,
                     Gfx_WithAlpha(theme->textDim, fade),
                     FONT_ALIGN_CENTER, "A HOMEBREW GAME");
}

/* --- Pause -------------------------------------------------------------- */
typedef enum {
    PAUSE_ITEM_RESUME = 0,
    PAUSE_ITEM_RESTART,
    PAUSE_ITEM_SETTINGS,
    PAUSE_ITEM_QUIT,
    PAUSE_ITEM_COUNT
} PauseItem;

static const char *kPauseLabels[PAUSE_ITEM_COUNT] = {
    "RESUME", "RESTART", "SETTINGS", "QUIT TO MENU"
};

static int g_pauseCursor = 0;

void Pause_Reset(void)
{
    g_pauseCursor = 0;
}

PauseAction Pause_Update(float deltaTime)
{
    Direction direction = Input_MenuDirection();

    (void)deltaTime;

    if (direction == DIR_UP) {
        g_pauseCursor = (g_pauseCursor + PAUSE_ITEM_COUNT - 1) % PAUSE_ITEM_COUNT;
        Audio_PlaySfx(SFX_MENU_MOVE);
    } else if (direction == DIR_DOWN) {
        g_pauseCursor = (g_pauseCursor + 1) % PAUSE_ITEM_COUNT;
        Audio_PlaySfx(SFX_MENU_MOVE);
    }

    /* START toggles pause off, matching how it was entered. */
    if (Input_Pressed(PSP_CTRL_START) || Input_Pressed(PSP_CTRL_CIRCLE)) {
        Audio_PlaySfx(SFX_MENU_BACK);
        return PAUSE_ACTION_RESUME;
    }

    if (Input_Pressed(PSP_CTRL_CROSS)) {
        Audio_PlaySfx(SFX_MENU_SELECT);
        switch (g_pauseCursor) {
            case PAUSE_ITEM_RESUME:   return PAUSE_ACTION_RESUME;
            case PAUSE_ITEM_RESTART:  return PAUSE_ACTION_RESTART;
            case PAUSE_ITEM_SETTINGS: return PAUSE_ACTION_SETTINGS;
            case PAUSE_ITEM_QUIT:     return PAUSE_ACTION_QUIT;
            default: break;
        }
    }
    return PAUSE_ACTION_NONE;
}

void Pause_Render(const Theme *theme, float time)
{
    int panelX = (SCREEN_WIDTH - PAUSE_PANEL_WIDTH) / 2;
    int panelY = 64;
    int panelH = PAUSE_ITEM_COUNT * (MENU_ITEM_HEIGHT + MENU_ITEM_SPACING) + 50;
    int i;

    UI_DimScreen(170);
    UI_DrawPanel(panelX - 12, panelY - 12, PAUSE_PANEL_WIDTH + 24, panelH, theme);

    Font_DrawAligned(SCREEN_WIDTH / 2, panelY - 2, 2.0f, theme->textAccent,
                     FONT_ALIGN_CENTER, "PAUSED");

    for (i = 0; i < PAUSE_ITEM_COUNT; ++i) {
        int y = panelY + 30 + i * (MENU_ITEM_HEIGHT + MENU_ITEM_SPACING);
        UI_DrawMenuItem(panelX, y, PAUSE_PANEL_WIDTH, kPauseLabels[i],
                        (const char *)0, i == g_pauseCursor, theme, time);
    }

    UI_DrawHints("X SELECT   START RESUME", theme);
}

/* --- Game over ---------------------------------------------------------- */
static int   g_gameOverRank = -1;
static float g_gameOverTime = 0.0f;
static bool  g_celebrated = false;

void GameOver_Reset(int rank)
{
    g_gameOverRank = rank;
    g_gameOverTime = 0.0f;
    g_celebrated = false;
}

GameOverAction GameOver_Update(float deltaTime)
{
    g_gameOverTime += deltaTime;

    /* One celebratory burst when a new high score is revealed. */
    if (g_gameOverRank == 0 && !g_celebrated && g_gameOverTime > GAMEOVER_REVEAL_TIME) {
        g_celebrated = true;
        Particles_Ring((float)SCREEN_WIDTH * 0.5f, 118.0f, 22,
                       GFX_RGB(255, 210, 90), 150.0f);
        Audio_PlaySfx(SFX_HIGH_SCORE);
    }
    Particles_Update(deltaTime);

    /* Ignore input during the reveal so a held button cannot skip the screen. */
    if (g_gameOverTime < GAMEOVER_REVEAL_TIME) {
        return GAMEOVER_ACTION_NONE;
    }
    if (Input_Pressed(PSP_CTRL_CROSS)) {
        Audio_PlaySfx(SFX_MENU_SELECT);
        return GAMEOVER_ACTION_RETRY;
    }
    if (Input_Pressed(PSP_CTRL_CIRCLE) || Input_Pressed(PSP_CTRL_START)) {
        Audio_PlaySfx(SFX_MENU_BACK);
        return GAMEOVER_ACTION_MENU;
    }
    return GAMEOVER_ACTION_NONE;
}

void GameOver_Render(const Theme *theme, const Game *game, float time)
{
    char buffer[64];
    int panelX = (SCREEN_WIDTH - GAMEOVER_PANEL_W) / 2;
    int panelY = 44;
    int panelH = 154;
    float reveal = g_gameOverTime / GAMEOVER_REVEAL_TIME;
    int dim;

    if (reveal > 1.0f) {
        reveal = 1.0f;
    }
    dim = (int)(180.0f * reveal);

    UI_DimScreen(dim);
    Particles_Render();

    if (reveal < 1.0f) {
        /* Panel slides in as the dim fades up. */
        panelY += (int)((1.0f - reveal) * 20.0f);
    }

    UI_DrawPanel(panelX, panelY, GAMEOVER_PANEL_W, panelH, theme);

    Font_DrawAligned(SCREEN_WIDTH / 2, panelY + 10, 2.0f, theme->textDanger,
                     FONT_ALIGN_CENTER, "GAME OVER");
    Font_DrawAligned(SCREEN_WIDTH / 2, panelY + 46, 1.0f, theme->textDim,
                     FONT_ALIGN_CENTER, Game_EndReasonText(game->endReason));

    snprintf(buffer, sizeof(buffer), "SCORE  %d", game->score);
    Font_DrawAligned(SCREEN_WIDTH / 2, panelY + 66, 2.0f, theme->textPrimary,
                     FONT_ALIGN_CENTER, buffer);

    snprintf(buffer, sizeof(buffer), "BEST   %d",
             game->score > game->highScore ? game->score : game->highScore);
    Font_DrawAligned(SCREEN_WIDTH / 2, panelY + 102, 1.0f, theme->textSecondary,
                     FONT_ALIGN_CENTER, buffer);

    if (g_gameOverRank >= 0 && g_gameOverTime > GAMEOVER_REVEAL_TIME) {
        /* Pulsing banner so a new record is unmissable. */
        float pulse = 0.5f + 0.5f * sinf(time * 7.0f);
        Color color = Gfx_Lerp(theme->textAccent, GFX_RGB(255, 235, 140), pulse);

        if (g_gameOverRank == 0) {
            snprintf(buffer, sizeof(buffer), "NEW HIGH SCORE!");
        } else {
            snprintf(buffer, sizeof(buffer), "RANKED #%d", g_gameOverRank + 1);
        }
        Font_DrawAligned(SCREEN_WIDTH / 2, panelY + 124, 1.0f, color,
                         FONT_ALIGN_CENTER, buffer);
    } else {
        snprintf(buffer, sizeof(buffer), "LENGTH %d   FOOD %d",
                 game->snake.length, game->foodEaten);
        Font_DrawAligned(SCREEN_WIDTH / 2, panelY + 124, 1.0f, theme->textDim,
                         FONT_ALIGN_CENTER, buffer);
    }

    UI_DrawHints("X PLAY AGAIN   O MENU", theme);
}
