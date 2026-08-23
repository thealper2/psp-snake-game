/*
 * game.h - Gameplay simulation and play-field rendering.
 *
 * The simulation is grid based and advances on a fixed step derived from the
 * difficulty, independently of the render frame rate. Rendering interpolates
 * between the previous and current grid positions for smooth motion.
 */
#ifndef GAME_H
#define GAME_H

#include "food.h"
#include "settings.h"
#include "snake.h"
#include "theme.h"
#include "types.h"

typedef enum {
    END_NONE = 0,
    END_WALL,
    END_SELF,
    END_TIME_UP,
    END_BOARD_FULL
} EndReason;

typedef struct {
    Snake snake;
    FoodField food;

    GameMode   mode;
    Difficulty difficulty;
    bool wrapEnabled;

    int   score;
    int   foodEaten;
    int   highScore;        /* best for this mode/difficulty, for the HUD  */

    float elapsed;
    float timeRemaining;    /* time attack only                            */

    float moveTimer;        /* counts up to moveInterval                   */
    float moveInterval;     /* current seconds per grid step               */
    float minInterval;

    float speedBoostTimer;
    float multiplierTimer;
    int   multiplier;

    bool      over;
    EndReason endReason;
    float     endTimer;     /* drives the death animation                  */

    float shakeTimer;
    float flashTimer;
    float pulse;            /* free-running animation clock                */

    const Settings *settings;
} Game;

void Game_Start(Game *game, const Settings *settings, int highScore,
                unsigned int seed);
void Game_Update(Game *game, float deltaTime);
void Game_Render(const Game *game, const Theme *theme);

/* Collision helpers, kept separate so each has one clear responsibility. */
bool Game_CheckWallCollision(const Game *game, Vector2i cell);
bool Game_CheckSelfCollision(const Game *game);
Food *Game_CheckFoodCollision(Game *game);

bool  Game_IsOver(const Game *game);
/* True once the death animation has played out and the summary can appear. */
bool  Game_IsDeathAnimationDone(const Game *game);
int   Game_SpeedLevel(const Game *game);
const char *Game_EndReasonText(EndReason reason);

/* Screen position of a grid cell, used by effects that live outside game.c. */
void Game_CellToScreen(int cellX, int cellY, int *outX, int *outY);

#endif /* GAME_H */
