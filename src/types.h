/*
 * types.h - Small shared value types and enumerations.
 */
#ifndef TYPES_H
#define TYPES_H

#include <stdbool.h>

typedef struct {
    int x;
    int y;
} Vector2i;

typedef enum {
    DIR_NONE = -1,
    DIR_UP = 0,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT,
    DIR_COUNT
} Direction;

typedef enum {
    MODE_CLASSIC = 0,
    MODE_WRAP,
    MODE_TIME_ATTACK,
    MODE_COUNT
} GameMode;

typedef enum {
    DIFFICULTY_EASY = 0,
    DIFFICULTY_NORMAL,
    DIFFICULTY_HARD,
    DIFFICULTY_INSANE,
    DIFFICULTY_COUNT
} Difficulty;

typedef enum {
    CONTROL_BOTH = 0,
    CONTROL_DPAD_ONLY,
    CONTROL_ANALOG_ONLY,
    CONTROL_MODE_COUNT
} ControlMode;

typedef enum {
    THEME_NEON = 0,
    THEME_CLASSIC,
    THEME_MONOCHROME,
    THEME_RETRO_GREEN,
    THEME_COUNT
} ThemeId;

typedef enum {
    STATE_SPLASH = 0,
    STATE_MAIN_MENU,
    STATE_MODE_SELECT,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_GAME_OVER,
    STATE_HIGH_SCORES,
    STATE_SETTINGS,
    STATE_EXIT,
    STATE_COUNT
} GameState;

/* Unit step for each direction, indexed by Direction. */
extern const Vector2i kDirectionDelta[DIR_COUNT];

/* True when b is the exact opposite of a (used to block 180 degree turns). */
bool Direction_IsOpposite(Direction a, Direction b);

const char *GameMode_Name(GameMode mode);
const char *GameMode_Description(GameMode mode);
const char *Difficulty_Name(Difficulty difficulty);
const char *ControlMode_Name(ControlMode mode);

#endif /* TYPES_H */
