/*
 * overlay.h - Splash, pause and game over screens.
 *
 * Pause and game over draw on top of the frozen play field, so the caller
 * renders the game first and then the overlay.
 */
#ifndef OVERLAY_H
#define OVERLAY_H

#include "game.h"
#include "theme.h"

/* --- Splash ------------------------------------------------------------- */
void Splash_Reset(void);
/* Returns true once the splash has finished (or was skipped). */
bool Splash_Update(float deltaTime);
void Splash_Render(const Theme *theme);

/* --- Pause -------------------------------------------------------------- */
typedef enum {
    PAUSE_ACTION_NONE = 0,
    PAUSE_ACTION_RESUME,
    PAUSE_ACTION_RESTART,
    PAUSE_ACTION_SETTINGS,
    PAUSE_ACTION_QUIT
} PauseAction;

void        Pause_Reset(void);
PauseAction Pause_Update(float deltaTime);
void        Pause_Render(const Theme *theme, float time);

/* --- Game over ---------------------------------------------------------- */
typedef enum {
    GAMEOVER_ACTION_NONE = 0,
    GAMEOVER_ACTION_RETRY,
    GAMEOVER_ACTION_MENU
} GameOverAction;

/* rank is the 0-based high score position, or -1 when the score did not place. */
void           GameOver_Reset(int rank);
GameOverAction GameOver_Update(float deltaTime);
void           GameOver_Render(const Theme *theme, const Game *game, float time);

#endif /* OVERLAY_H */
