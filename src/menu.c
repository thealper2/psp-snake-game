/*
 * menu.c - Main menu, mode select, settings and high score screens.
 */
#include "menu.h"
#include "audio.h"
#include "config.h"
#include "font.h"
#include "graphics.h"
#include "input.h"
#include "types.h"
#include "ui.h"

#include <pspctrl.h>
#include <stdio.h>
#include <string.h>

#define MENU_ITEM_HEIGHT   26
#define MENU_ITEM_SPACING  3
#define MENU_PANEL_WIDTH   240
#define SETTINGS_PANEL_W   340
#define VOLUME_BAR_WIDTH   80

/*
 * Moves a wrapping cursor and plays the navigation cue. Returns true when the
 * selection actually changed.
 */
static bool MoveCursor(int *cursor, int itemCount, Direction direction)
{
    if (itemCount <= 0) {
        return false;
    }
    if (direction == DIR_UP) {
        *cursor = (*cursor + itemCount - 1) % itemCount;
    } else if (direction == DIR_DOWN) {
        *cursor = (*cursor + 1) % itemCount;
    } else {
        return false;
    }
    Audio_PlaySfx(SFX_MENU_MOVE);
    return true;
}

/* Cycles a bounded value with Left/Right, wrapping at both ends. */
static bool CycleValue(int *value, int count, Direction direction)
{
    if (count <= 0) {
        return false;
    }
    if (direction == DIR_LEFT) {
        *value = (*value + count - 1) % count;
    } else if (direction == DIR_RIGHT) {
        *value = (*value + 1) % count;
    } else {
        return false;
    }
    Audio_PlaySfx(SFX_MENU_MOVE);
    return true;
}

/* Adjusts a clamped value with Left/Right (used for volumes). */
static bool AdjustValue(int *value, int low, int high, Direction direction)
{
    int previous = *value;

    if (direction == DIR_LEFT) {
        (*value)--;
    } else if (direction == DIR_RIGHT) {
        (*value)++;
    } else {
        return false;
    }
    if (*value < low)  *value = low;
    if (*value > high) *value = high;

    if (*value != previous) {
        Audio_PlaySfx(SFX_MENU_MOVE);
        return true;
    }
    return false;
}

/* --- Main menu ---------------------------------------------------------- */
typedef enum {
    MAIN_ITEM_PLAY = 0,
    MAIN_ITEM_MODE,
    MAIN_ITEM_SCORES,
    MAIN_ITEM_SETTINGS,
    MAIN_ITEM_EXIT,
    MAIN_ITEM_COUNT
} MainMenuItem;

static const char *kMainLabels[MAIN_ITEM_COUNT] = {
    "PLAY", "GAME MODE", "HIGH SCORES", "SETTINGS", "EXIT"
};

static int g_mainCursor = 0;

void MainMenu_Reset(void)
{
    g_mainCursor = 0;
}

MenuAction MainMenu_Update(float deltaTime)
{
    Direction direction = Input_MenuDirection();

    (void)deltaTime;
    MoveCursor(&g_mainCursor, MAIN_ITEM_COUNT, direction);

    if (Input_Pressed(PSP_CTRL_CROSS)) {
        Audio_PlaySfx(SFX_MENU_SELECT);
        switch (g_mainCursor) {
            case MAIN_ITEM_PLAY:     return MENU_ACTION_PLAY;
            case MAIN_ITEM_MODE:     return MENU_ACTION_MODE_SELECT;
            case MAIN_ITEM_SCORES:   return MENU_ACTION_HIGH_SCORES;
            case MAIN_ITEM_SETTINGS: return MENU_ACTION_SETTINGS;
            case MAIN_ITEM_EXIT:     return MENU_ACTION_EXIT;
            default: break;
        }
    }
    return MENU_ACTION_NONE;
}

void MainMenu_Render(const Theme *theme, const Settings *settings,
                     const HighScoreTable *scores, float time)
{
    char buffer[64];
    int panelX = (SCREEN_WIDTH - MENU_PANEL_WIDTH) / 2;
    int step = MENU_ITEM_HEIGHT + MENU_ITEM_SPACING;
    int firstY = 78;
    int summaryY;
    int i;

    UI_DrawBackground(theme, time);
    UI_DrawTitle(SCREEN_WIDTH / 2, 14, "PSP SNAKE", theme, time);
    UI_DrawSubtitle(SCREEN_WIDTH / 2, 54, "A HOMEBREW GAME", theme);

    for (i = 0; i < MAIN_ITEM_COUNT; ++i) {
        UI_DrawMenuItem(panelX, firstY + i * step, MENU_PANEL_WIDTH,
                        kMainLabels[i], (const char *)0,
                        i == g_mainCursor, theme, time);
    }

    /* Selection summary sits between the last row and the hint bar. */
    summaryY = firstY + MAIN_ITEM_COUNT * step + 6;
    snprintf(buffer, sizeof(buffer), "%s / %s    BEST %d",
             GameMode_Name(settings->mode), Difficulty_Name(settings->difficulty),
             Score_Best(scores));
    Font_DrawAligned(SCREEN_WIDTH / 2, summaryY, 1.0f, theme->textAccent,
                     FONT_ALIGN_CENTER, buffer);

    UI_DrawHints("X SELECT   UP/DOWN MOVE", theme);
}

/* --- Mode select -------------------------------------------------------- */
typedef enum {
    MODE_ITEM_MODE = 0,
    MODE_ITEM_DIFFICULTY,
    MODE_ITEM_START,
    MODE_ITEM_COUNT
} ModeSelectItem;

static int g_modeCursor = 0;

void ModeSelect_Reset(void)
{
    g_modeCursor = 0;
}

MenuAction ModeSelect_Update(float deltaTime, Settings *settings)
{
    Direction direction = Input_MenuDirection();
    int value;

    (void)deltaTime;
    MoveCursor(&g_modeCursor, MODE_ITEM_COUNT, direction);

    if (g_modeCursor == MODE_ITEM_MODE) {
        value = (int)settings->mode;
        if (CycleValue(&value, MODE_COUNT, direction)) {
            settings->mode = (GameMode)value;
            return MENU_ACTION_SETTINGS_CHANGED;
        }
    } else if (g_modeCursor == MODE_ITEM_DIFFICULTY) {
        value = (int)settings->difficulty;
        if (CycleValue(&value, DIFFICULTY_COUNT, direction)) {
            settings->difficulty = (Difficulty)value;
            return MENU_ACTION_SETTINGS_CHANGED;
        }
    }

    if (Input_Pressed(PSP_CTRL_CROSS)) {
        Audio_PlaySfx(SFX_MENU_SELECT);
        if (g_modeCursor == MODE_ITEM_START) {
            return MENU_ACTION_PLAY;
        }
    }
    if (Input_Pressed(PSP_CTRL_CIRCLE)) {
        Audio_PlaySfx(SFX_MENU_BACK);
        return MENU_ACTION_BACK;
    }
    return MENU_ACTION_NONE;
}

void ModeSelect_Render(const Theme *theme, const Settings *settings, float time)
{
    int panelX = (SCREEN_WIDTH - SETTINGS_PANEL_W) / 2;
    int firstY = 92;

    UI_DrawBackground(theme, time);
    UI_DrawTitle(SCREEN_WIDTH / 2, 24, "GAME MODE", theme, time);

    UI_DrawPanel(panelX - 10, firstY - 12, SETTINGS_PANEL_W + 20,
                 MODE_ITEM_COUNT * (MENU_ITEM_HEIGHT + MENU_ITEM_SPACING) + 46, theme);

    UI_DrawMenuItem(panelX, firstY, SETTINGS_PANEL_W, "MODE",
                    GameMode_Name(settings->mode),
                    g_modeCursor == MODE_ITEM_MODE, theme, time);
    UI_DrawMenuItem(panelX, firstY + (MENU_ITEM_HEIGHT + MENU_ITEM_SPACING),
                    SETTINGS_PANEL_W, "DIFFICULTY",
                    Difficulty_Name(settings->difficulty),
                    g_modeCursor == MODE_ITEM_DIFFICULTY, theme, time);
    UI_DrawMenuItem(panelX, firstY + 2 * (MENU_ITEM_HEIGHT + MENU_ITEM_SPACING),
                    SETTINGS_PANEL_W, "START GAME", (const char *)0,
                    g_modeCursor == MODE_ITEM_START, theme, time);

    Font_DrawAligned(SCREEN_WIDTH / 2,
                     firstY + 3 * (MENU_ITEM_HEIGHT + MENU_ITEM_SPACING) + 8,
                     1.0f, theme->textDim, FONT_ALIGN_CENTER,
                     GameMode_Description(settings->mode));

    UI_DrawHints("L/R CHANGE   X START   O BACK", theme);
}

/* --- Settings ----------------------------------------------------------- */
typedef enum {
    SET_ITEM_DIFFICULTY = 0,
    SET_ITEM_SFX,
    SET_ITEM_MUSIC,
    SET_ITEM_CONTROLS,
    SET_ITEM_THEME,
    SET_ITEM_GRID,
    SET_ITEM_BACK,
    SET_ITEM_COUNT
} SettingsItem;

static int g_settingsCursor = 0;

void SettingsMenu_Reset(void)
{
    g_settingsCursor = 0;
}

MenuAction SettingsMenu_Update(float deltaTime, Settings *settings)
{
    Direction direction = Input_MenuDirection();
    bool changed = false;
    int value;

    (void)deltaTime;
    MoveCursor(&g_settingsCursor, SET_ITEM_COUNT, direction);

    switch (g_settingsCursor) {
        case SET_ITEM_DIFFICULTY:
            value = (int)settings->difficulty;
            if (CycleValue(&value, DIFFICULTY_COUNT, direction)) {
                settings->difficulty = (Difficulty)value;
                changed = true;
            }
            break;
        case SET_ITEM_SFX:
            if (AdjustValue(&settings->sfxVolume, 0, VOLUME_MAX, direction)) {
                Audio_SetSfxVolume(settings->sfxVolume);
                changed = true;
            }
            break;
        case SET_ITEM_MUSIC:
            if (AdjustValue(&settings->musicVolume, 0, VOLUME_MAX, direction)) {
                Audio_SetMusicVolume(settings->musicVolume);
                changed = true;
            }
            break;
        case SET_ITEM_CONTROLS:
            value = (int)settings->controlMode;
            if (CycleValue(&value, CONTROL_MODE_COUNT, direction)) {
                settings->controlMode = (ControlMode)value;
                changed = true;
            }
            break;
        case SET_ITEM_THEME:
            value = (int)settings->theme;
            if (CycleValue(&value, THEME_COUNT, direction)) {
                settings->theme = (ThemeId)value;
                changed = true;
            }
            break;
        case SET_ITEM_GRID:
            if (direction == DIR_LEFT || direction == DIR_RIGHT) {
                settings->showGrid = !settings->showGrid;
                Audio_PlaySfx(SFX_MENU_MOVE);
                changed = true;
            }
            break;
        default:
            break;
    }

    if (Input_Pressed(PSP_CTRL_CROSS) && g_settingsCursor == SET_ITEM_BACK) {
        Audio_PlaySfx(SFX_MENU_SELECT);
        return MENU_ACTION_BACK;
    }
    if (Input_Pressed(PSP_CTRL_CIRCLE)) {
        Audio_PlaySfx(SFX_MENU_BACK);
        return MENU_ACTION_BACK;
    }
    return changed ? MENU_ACTION_SETTINGS_CHANGED : MENU_ACTION_NONE;
}

void SettingsMenu_Render(const Theme *theme, const Settings *settings, float time)
{
    int panelX = (SCREEN_WIDTH - SETTINGS_PANEL_W) / 2;
    int step = MENU_ITEM_HEIGHT + MENU_ITEM_SPACING;
    /* Seven rows have to fit between the title and the hint bar. */
    int firstY = 44;
    int i;
    char buffer[32];

    UI_DrawBackground(theme, time);
    UI_DrawTitle(SCREEN_WIDTH / 2, 2, "SETTINGS", theme, time);
    UI_DrawPanel(panelX - 10, firstY - 8, SETTINGS_PANEL_W + 20,
                 SET_ITEM_COUNT * step + 8, theme);

    for (i = 0; i < SET_ITEM_COUNT; ++i) {
        int y = firstY + i * step;
        const char *label = "";
        const char *value = (const char *)0;
        bool selected = (i == g_settingsCursor);

        switch (i) {
            case SET_ITEM_DIFFICULTY:
                label = "DIFFICULTY";
                value = Difficulty_Name(settings->difficulty);
                break;
            case SET_ITEM_SFX:
                label = "SOUND VOLUME";
                break;
            case SET_ITEM_MUSIC:
                label = "MUSIC VOLUME";
                break;
            case SET_ITEM_CONTROLS:
                label = "CONTROL MODE";
                value = ControlMode_Name(settings->controlMode);
                break;
            case SET_ITEM_THEME:
                label = "THEME";
                value = Theme_Name(settings->theme);
                break;
            case SET_ITEM_GRID:
                label = "SHOW GRID";
                value = settings->showGrid ? "ON" : "OFF";
                break;
            default:
                label = "BACK";
                break;
        }

        UI_DrawMenuItem(panelX, y, SETTINGS_PANEL_W, label, value, selected,
                        theme, time);

        /* Volume rows get a bar instead of a plain number. */
        if (i == SET_ITEM_SFX || i == SET_ITEM_MUSIC) {
            int volume = (i == SET_ITEM_SFX) ? settings->sfxVolume
                                             : settings->musicVolume;
            int barX = panelX + SETTINGS_PANEL_W - 12 - VOLUME_BAR_WIDTH;
            int barY = y + (MENU_ITEM_HEIGHT - 8) / 2;

            UI_DrawBar(barX, barY, VOLUME_BAR_WIDTH, 8,
                       (float)volume / (float)VOLUME_MAX,
                       selected ? theme->textAccent : theme->textSecondary, theme);
            snprintf(buffer, sizeof(buffer), "%d", volume);
            Font_DrawAligned(barX - 8, y + (MENU_ITEM_HEIGHT - Font_LineHeight(1.0f)) / 2,
                             1.0f, theme->textDim, FONT_ALIGN_RIGHT, buffer);
        }
    }

    UI_DrawHints("L/R CHANGE   O BACK", theme);
}

/* --- High scores -------------------------------------------------------- */
void HighScores_Reset(void)
{
}

MenuAction HighScores_Update(float deltaTime)
{
    (void)deltaTime;
    if (Input_Pressed(PSP_CTRL_CIRCLE) || Input_Pressed(PSP_CTRL_CROSS)) {
        Audio_PlaySfx(SFX_MENU_BACK);
        return MENU_ACTION_BACK;
    }
    return MENU_ACTION_NONE;
}

void HighScores_Render(const Theme *theme, const HighScoreTable *scores,
                       float time)
{
    const int rowHeight = 17;
    const int panelX = 30;
    const int panelW = SCREEN_WIDTH - 60;
    /* Column anchors, kept wide enough for "WRAP INSANE" without clipping. */
    const int scoreRight = panelX + panelW - 132;
    const int modeLeft   = panelX + panelW - 126;
    int firstY = 70;
    int i;
    char buffer[64];

    UI_DrawBackground(theme, time);
    UI_DrawTitle(SCREEN_WIDTH / 2, 6, "HIGH SCORES", theme, time);
    UI_DrawPanel(panelX - 8, firstY - 26, panelW + 16,
                 HIGHSCORE_COUNT * rowHeight + 36, theme);

    /* Column headings */
    Font_Draw(panelX + 6, firstY - 20, 0.9f, theme->textDim, "#  NAME");
    Font_DrawAligned(scoreRight, firstY - 20, 0.9f, theme->textDim,
                     FONT_ALIGN_RIGHT, "SCORE");
    Font_Draw(modeLeft, firstY - 20, 0.9f, theme->textDim, "MODE");

    if (scores->count == 0) {
        Font_DrawAligned(SCREEN_WIDTH / 2, firstY + 56, 2.0f, theme->textSecondary,
                         FONT_ALIGN_CENTER, "NO SCORES YET");
        Font_DrawAligned(SCREEN_WIDTH / 2, firstY + 94, 1.0f, theme->textDim,
                         FONT_ALIGN_CENTER, "PLAY A ROUND TO SET ONE");
    }

    for (i = 0; i < scores->count && i < HIGHSCORE_COUNT; ++i) {
        const HighScoreEntry *entry = &scores->entries[i];
        int y = firstY + i * rowHeight;
        Color rowColor = (i == 0) ? theme->textAccent : theme->textSecondary;

        if (i % 2 == 0) {
            Gfx_FillRect(panelX, y - 1, panelW, rowHeight,
                         Gfx_WithAlpha(theme->boardBackground, 90));
        }

        snprintf(buffer, sizeof(buffer), "%2d %s", i + 1, entry->name);
        Font_Draw(panelX + 6, y, 1.0f, rowColor, buffer);

        snprintf(buffer, sizeof(buffer), "%d", entry->score);
        Font_DrawAligned(scoreRight, y, 1.0f, theme->textPrimary,
                         FONT_ALIGN_RIGHT, buffer);

        snprintf(buffer, sizeof(buffer), "%s %s",
                 GameMode_Name((GameMode)entry->mode),
                 Difficulty_Name((Difficulty)entry->difficulty));
        Font_Draw(modeLeft, y, 0.85f, theme->textDim, buffer);
    }

    UI_DrawHints("O BACK", theme);
}
