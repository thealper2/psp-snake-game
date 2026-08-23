/*
 * config.h - Compile-time tuning for PSP Snake.
 *
 * Everything that would otherwise be a magic number lives here so the layout
 * and balance can be adjusted in one place.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* --- Display ------------------------------------------------------------ */
#define SCREEN_WIDTH        480
#define SCREEN_HEIGHT       272
#define BUFFER_WIDTH        512     /* PSP framebuffer stride, must be 512 */

/* --- Play field --------------------------------------------------------- */
#define CELL_SIZE           14
#define GRID_WIDTH          32
#define GRID_HEIGHT         16

#define BOARD_PIXEL_WIDTH   (GRID_WIDTH * CELL_SIZE)    /* 448 */
#define BOARD_PIXEL_HEIGHT  (GRID_HEIGHT * CELL_SIZE)   /* 224 */

#define HUD_TOP_HEIGHT      26
#define BOARD_ORIGIN_X      ((SCREEN_WIDTH - BOARD_PIXEL_WIDTH) / 2)  /* 16 */
#define BOARD_ORIGIN_Y      HUD_TOP_HEIGHT                            /* 26 */
#define HUD_BOTTOM_Y        (BOARD_ORIGIN_Y + BOARD_PIXEL_HEIGHT)     /* 250 */

/* --- Snake -------------------------------------------------------------- */
#define MAX_SNAKE_LENGTH    (GRID_WIDTH * GRID_HEIGHT)  /* 512, whole board */
#define SNAKE_START_LENGTH  4

/* --- Food --------------------------------------------------------------- */
#define MAX_FOOD_ITEMS      4
#define SPECIAL_FOOD_MIN_DELAY  6.0f    /* seconds between special spawns   */
#define SPECIAL_FOOD_MAX_DELAY  14.0f
#define SPEED_BOOST_DURATION    5.0f
#define MULTIPLIER_DURATION     8.0f
#define MULTIPLIER_FACTOR       2

/* --- Modes -------------------------------------------------------------- */
#define TIME_ATTACK_SECONDS 90.0f

/* --- Scoring ------------------------------------------------------------ */
#define HIGHSCORE_COUNT     10
#define PLAYER_NAME_LENGTH  12
#define DEFAULT_PLAYER_NAME "PLAYER"

/* --- Effects ------------------------------------------------------------ */
#define MAX_PARTICLES       160

/* --- Timing ------------------------------------------------------------- */
#define MAX_DELTA_TIME      0.10f   /* clamp after a long stall             */
#define SPLASH_DURATION     2.2f

/* --- Persistence -------------------------------------------------------- */
#define HIGHSCORE_FILE      "snake_scores.dat"
#define SETTINGS_FILE       "snake_config.dat"

#endif /* CONFIG_H */
