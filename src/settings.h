/*
 * settings.h - Persistent user settings.
 *
 * Loading validates every field and repairs anything out of range, so an old
 * or damaged config file degrades to defaults rather than corrupting state.
 */
#ifndef SETTINGS_H
#define SETTINGS_H

#include "types.h"

#define VOLUME_MAX  10

typedef struct {
    GameMode    mode;
    Difficulty  difficulty;
    ThemeId     theme;
    ControlMode controlMode;
    int         sfxVolume;      /* 0..VOLUME_MAX */
    int         musicVolume;    /* 0..VOLUME_MAX */
    bool        showGrid;
} Settings;

void Settings_Defaults(Settings *settings);
bool Settings_Load(Settings *settings);
bool Settings_Save(const Settings *settings);

#endif /* SETTINGS_H */
