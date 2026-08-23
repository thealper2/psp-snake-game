/*
 * menu.h - Navigational screens: main menu, mode select, settings, scores.
 *
 * Each screen exposes Reset/Update/Render. Update returns an action for the
 * application state machine to act on, so the screens never change state
 * themselves.
 */
#ifndef MENU_H
#define MENU_H

#include "score.h"
#include "settings.h"
#include "theme.h"

typedef enum {
    MENU_ACTION_NONE = 0,
    MENU_ACTION_PLAY,
    MENU_ACTION_MODE_SELECT,
    MENU_ACTION_HIGH_SCORES,
    MENU_ACTION_SETTINGS,
    MENU_ACTION_EXIT,
    MENU_ACTION_BACK,
    MENU_ACTION_SETTINGS_CHANGED
} MenuAction;

/* --- Main menu ---------------------------------------------------------- */
void       MainMenu_Reset(void);
MenuAction MainMenu_Update(float deltaTime);
void       MainMenu_Render(const Theme *theme, const Settings *settings,
                           const HighScoreTable *scores, float time);

/* --- Mode and difficulty select ----------------------------------------- */
void       ModeSelect_Reset(void);
MenuAction ModeSelect_Update(float deltaTime, Settings *settings);
void       ModeSelect_Render(const Theme *theme, const Settings *settings,
                             float time);

/* --- Settings ----------------------------------------------------------- */
void       SettingsMenu_Reset(void);
MenuAction SettingsMenu_Update(float deltaTime, Settings *settings);
void       SettingsMenu_Render(const Theme *theme, const Settings *settings,
                               float time);

/* --- High scores -------------------------------------------------------- */
void       HighScores_Reset(void);
MenuAction HighScores_Update(float deltaTime);
void       HighScores_Render(const Theme *theme, const HighScoreTable *scores,
                             float time);

#endif /* MENU_H */
