/*
 * settings.c - Loading, validation and saving of user settings.
 */
#include "settings.h"
#include "config.h"
#include "storage.h"

#include <stdio.h>
#include <string.h>

#define SETTINGS_MAGIC   0x534E4B43u   /* 'SNKC' */
#define SETTINGS_VERSION 1
#define STORAGE_PATH_MAX 256

typedef struct {
    unsigned int magic;
    unsigned int version;
    int mode;
    int difficulty;
    int theme;
    int controlMode;
    int sfxVolume;
    int musicVolume;
    int showGrid;
} SettingsFile;

void Settings_Defaults(Settings *settings)
{
    if (!settings) {
        return;
    }
    settings->mode        = MODE_CLASSIC;
    settings->difficulty  = DIFFICULTY_NORMAL;
    settings->theme       = THEME_NEON;
    settings->controlMode = CONTROL_BOTH;
    settings->sfxVolume   = 7;
    settings->musicVolume = 5;
    settings->showGrid    = true;
}

static int ClampInt(int value, int low, int high)
{
    if (value < low)  return low;
    if (value > high) return high;
    return value;
}

/* Repairs any field outside its valid range. */
static void Sanitise(Settings *settings)
{
    settings->mode        = (GameMode)   ClampInt((int)settings->mode,        0, MODE_COUNT - 1);
    settings->difficulty  = (Difficulty) ClampInt((int)settings->difficulty,  0, DIFFICULTY_COUNT - 1);
    settings->theme       = (ThemeId)    ClampInt((int)settings->theme,       0, THEME_COUNT - 1);
    settings->controlMode = (ControlMode)ClampInt((int)settings->controlMode, 0, CONTROL_MODE_COUNT - 1);
    settings->sfxVolume   = ClampInt(settings->sfxVolume,   0, VOLUME_MAX);
    settings->musicVolume = ClampInt(settings->musicVolume, 0, VOLUME_MAX);
}

bool Settings_Load(Settings *settings)
{
    char path[STORAGE_PATH_MAX];
    SettingsFile file;
    FILE *handle;
    size_t read;

    if (!settings) {
        return false;
    }
    Settings_Defaults(settings);

    if (!Storage_ResolvePath(SETTINGS_FILE, path, sizeof(path))) {
        return false;
    }

    handle = fopen(path, "rb");
    if (!handle) {
        return false;   /* first run */
    }
    read = fread(&file, 1, sizeof(file), handle);
    fclose(handle);

    if (read != sizeof(file) ||
        file.magic != SETTINGS_MAGIC ||
        file.version != SETTINGS_VERSION) {
        return false;
    }

    settings->mode        = (GameMode)file.mode;
    settings->difficulty  = (Difficulty)file.difficulty;
    settings->theme       = (ThemeId)file.theme;
    settings->controlMode = (ControlMode)file.controlMode;
    settings->sfxVolume   = file.sfxVolume;
    settings->musicVolume = file.musicVolume;
    settings->showGrid    = file.showGrid != 0;
    Sanitise(settings);
    return true;
}

bool Settings_Save(const Settings *settings)
{
    char path[STORAGE_PATH_MAX];
    SettingsFile file;
    FILE *handle;
    size_t written;

    if (!settings) {
        return false;
    }
    if (!Storage_ResolvePath(SETTINGS_FILE, path, sizeof(path))) {
        return false;
    }

    memset(&file, 0, sizeof(file));
    file.magic        = SETTINGS_MAGIC;
    file.version      = SETTINGS_VERSION;
    file.mode         = (int)settings->mode;
    file.difficulty   = (int)settings->difficulty;
    file.theme        = (int)settings->theme;
    file.controlMode  = (int)settings->controlMode;
    file.sfxVolume    = settings->sfxVolume;
    file.musicVolume  = settings->musicVolume;
    file.showGrid     = settings->showGrid ? 1 : 0;

    handle = fopen(path, "wb");
    if (!handle) {
        return false;
    }
    written = fwrite(&file, 1, sizeof(file), handle);
    fclose(handle);
    return written == sizeof(file);
}
