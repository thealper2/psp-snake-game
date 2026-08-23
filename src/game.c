/*
 * game.c - Gameplay simulation and play-field rendering.
 */
#include "game.h"
#include "audio.h"
#include "config.h"
#include "font.h"
#include "graphics.h"
#include "input.h"
#include "particles.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

/* Per-difficulty pacing. */
typedef struct {
    float startInterval;    /* seconds per step at the start of a run      */
    float minInterval;      /* fastest the snake will ever move            */
    float accelPerFood;     /* interval removed for each food eaten        */
} DifficultyTuning;

static const DifficultyTuning kTuning[DIFFICULTY_COUNT] = {
    { 0.200f, 0.120f, 0.0020f },   /* EASY   */
    { 0.150f, 0.085f, 0.0028f },   /* NORMAL */
    { 0.115f, 0.062f, 0.0032f },   /* HARD   */
    { 0.085f, 0.045f, 0.0036f }    /* INSANE */
};

#define SPEED_BOOST_FACTOR   0.60f
#define DEATH_ANIM_DURATION  1.10f
#define SHAKE_DURATION       0.35f
#define SHAKE_AMPLITUDE      4.0f
#define SEGMENT_INSET        0
#define HEAD_GLOW_LAYERS     3
#define FOOD_GLOW_LAYERS     3
#define FOOD_INSET           2

void Game_CellToScreen(int cellX, int cellY, int *outX, int *outY)
{
    if (outX) {
        *outX = BOARD_ORIGIN_X + cellX * CELL_SIZE;
    }
    if (outY) {
        *outY = BOARD_ORIGIN_Y + cellY * CELL_SIZE;
    }
}

static const DifficultyTuning *Tuning(Difficulty difficulty)
{
    if (difficulty < 0 || difficulty >= DIFFICULTY_COUNT) {
        difficulty = DIFFICULTY_NORMAL;
    }
    return &kTuning[difficulty];
}

void Game_Start(Game *game, const Settings *settings, int highScore,
                unsigned int seed)
{
    const DifficultyTuning *tuning;

    if (!game || !settings) {
        return;
    }

    memset(game, 0, sizeof(*game));
    game->settings = settings;
    game->mode = settings->mode;
    game->difficulty = settings->difficulty;
    game->wrapEnabled = (settings->mode == MODE_WRAP);
    game->highScore = highScore;
    game->multiplier = 1;

    tuning = Tuning(game->difficulty);
    game->moveInterval = tuning->startInterval;
    game->minInterval = tuning->minInterval;

    if (game->mode == MODE_TIME_ATTACK) {
        game->timeRemaining = TIME_ATTACK_SECONDS;
    }

    Snake_Init(&game->snake, GRID_WIDTH / 4, GRID_HEIGHT / 2,
               SNAKE_START_LENGTH, DIR_RIGHT);
    Food_InitField(&game->food, seed);
    Food_EnsureNormal(&game->food, &game->snake);
    Particles_Reset();
}

/* --- Collision ---------------------------------------------------------- */
bool Game_CheckWallCollision(const Game *game, Vector2i cell)
{
    if (!game || game->wrapEnabled) {
        return false;
    }
    return cell.x < 0 || cell.y < 0 ||
           cell.x >= GRID_WIDTH || cell.y >= GRID_HEIGHT;
}

bool Game_CheckSelfCollision(const Game *game)
{
    return game ? Snake_HeadHitsBody(&game->snake) : false;
}

Food *Game_CheckFoodCollision(Game *game)
{
    if (!game) {
        return (Food *)0;
    }
    return Food_AtCell(&game->food,
                       game->snake.segments[0].x,
                       game->snake.segments[0].y);
}

/* --- Simulation --------------------------------------------------------- */
static void EndGame(Game *game, EndReason reason)
{
    int headX;
    int headY;

    if (game->over) {
        return;
    }
    game->over = true;
    game->endReason = reason;
    game->endTimer = 0.0f;
    game->shakeTimer = SHAKE_DURATION;

    Game_CellToScreen(game->snake.segments[0].x, game->snake.segments[0].y,
                      &headX, &headY);
    Particles_Burst((float)headX + CELL_SIZE * 0.5f,
                    (float)headY + CELL_SIZE * 0.5f,
                    28, GFX_RGB(255, 90, 90), 190.0f);
    Audio_PlaySfx(SFX_GAME_OVER);
}

static void ApplyFoodEffect(Game *game, Food *food)
{
    const FoodTypeInfo *info = Food_Info(food->type);
    int centreX;
    int centreY;
    Color burstColor;

    game->score += info->score * game->multiplier;
    game->foodEaten++;
    Snake_Grow(&game->snake, info->growth);

    switch (food->type) {
        case FOOD_SPEED:
            game->speedBoostTimer = SPEED_BOOST_DURATION;
            break;
        case FOOD_MULTIPLIER:
            game->multiplier = MULTIPLIER_FACTOR;
            game->multiplierTimer = MULTIPLIER_DURATION;
            break;
        default:
            break;
    }

    /* Eating accelerates the snake, down to the difficulty floor. */
    game->moveInterval -= Tuning(game->difficulty)->accelPerFood;
    if (game->moveInterval < game->minInterval) {
        game->moveInterval = game->minInterval;
    }

    Game_CellToScreen(food->pos.x, food->pos.y, &centreX, &centreY);
    switch (food->type) {
        case FOOD_BONUS:      burstColor = GFX_RGB(255, 200, 60);  break;
        case FOOD_SPEED:      burstColor = GFX_RGB(110, 190, 255); break;
        case FOOD_MULTIPLIER: burstColor = GFX_RGB(210, 120, 255); break;
        default:              burstColor = GFX_RGB(255, 90, 130);  break;
    }
    Particles_Burst((float)centreX + CELL_SIZE * 0.5f,
                    (float)centreY + CELL_SIZE * 0.5f,
                    food->type == FOOD_NORMAL ? 10 : 18, burstColor, 130.0f);

    game->flashTimer = 0.18f;
    Audio_PlaySfx(food->type == FOOD_NORMAL ? SFX_EAT : SFX_BONUS);

    Food_Remove(&game->food, food);
    Food_EnsureNormal(&game->food, &game->snake);
}

static void StepSimulation(Game *game)
{
    Vector2i next = Snake_NextHead(&game->snake, game->wrapEnabled);
    Food *eaten;

    if (Game_CheckWallCollision(game, next)) {
        EndGame(game, END_WALL);
        return;
    }
    if (!Snake_Step(&game->snake, game->wrapEnabled)) {
        EndGame(game, END_WALL);
        return;
    }
    if (Game_CheckSelfCollision(game)) {
        EndGame(game, END_SELF);
        return;
    }

    eaten = Game_CheckFoodCollision(game);
    if (eaten) {
        ApplyFoodEffect(game, eaten);
    }

    if (Snake_IsFull(&game->snake)) {
        EndGame(game, END_BOARD_FULL);
    }
}

static void UpdateTimers(Game *game, float deltaTime)
{
    game->pulse += deltaTime;
    if (game->pulse > 1000.0f) {
        game->pulse -= 1000.0f;   /* keep the float small and precise */
    }

    if (game->flashTimer > 0.0f) {
        game->flashTimer -= deltaTime;
    }
    if (game->shakeTimer > 0.0f) {
        game->shakeTimer -= deltaTime;
    }
    if (game->speedBoostTimer > 0.0f) {
        game->speedBoostTimer -= deltaTime;
    }
    if (game->multiplierTimer > 0.0f) {
        game->multiplierTimer -= deltaTime;
        if (game->multiplierTimer <= 0.0f) {
            game->multiplier = 1;
        }
    }
}

void Game_Update(Game *game, float deltaTime)
{
    float interval;
    Direction requested;

    if (!game || !game->settings) {
        return;
    }

    if (game->over) {
        game->endTimer += deltaTime;
        UpdateTimers(game, deltaTime);
        Particles_Update(deltaTime);
        return;
    }

    game->elapsed += deltaTime;
    UpdateTimers(game, deltaTime);

    requested = Input_SteerDirection(game->settings->controlMode);
    if (requested != DIR_NONE) {
        Snake_RequestDirection(&game->snake, requested);
    }

    if (game->mode == MODE_TIME_ATTACK) {
        game->timeRemaining -= deltaTime;
        if (game->timeRemaining <= 0.0f) {
            game->timeRemaining = 0.0f;
            EndGame(game, END_TIME_UP);
            return;
        }
    }

    Food_Update(&game->food, &game->snake, deltaTime);

    interval = game->moveInterval;
    if (game->speedBoostTimer > 0.0f) {
        interval *= SPEED_BOOST_FACTOR;
    }
    if (interval < 0.01f) {
        interval = 0.01f;   /* guard against a pathological configuration */
    }

    /*
     * Consume whole steps so the snake keeps a constant grid speed even if a
     * frame runs long. deltaTime is already clamped by the caller.
     */
    game->moveTimer += deltaTime;
    while (game->moveTimer >= interval && !game->over) {
        game->moveTimer -= interval;
        StepSimulation(game);
    }

    Particles_Update(deltaTime);
}

bool Game_IsOver(const Game *game)
{
    return game ? game->over : false;
}

bool Game_IsDeathAnimationDone(const Game *game)
{
    return game && game->over && game->endTimer >= DEATH_ANIM_DURATION;
}

int Game_SpeedLevel(const Game *game)
{
    const DifficultyTuning *tuning;
    float span;
    float position;

    if (!game) {
        return 1;
    }
    tuning = Tuning(game->difficulty);
    span = tuning->startInterval - tuning->minInterval;
    if (span <= 0.0f) {
        return 1;
    }
    position = (tuning->startInterval - game->moveInterval) / span;
    return 1 + (int)(position * 9.0f + 0.5f);   /* 1..10 */
}

const char *Game_EndReasonText(EndReason reason)
{
    switch (reason) {
        case END_WALL:       return "YOU HIT THE WALL";
        case END_SELF:       return "YOU BIT YOURSELF";
        case END_TIME_UP:    return "TIME UP";
        case END_BOARD_FULL: return "BOARD CLEARED";
        default:             return "";
    }
}

/* --- Rendering ---------------------------------------------------------- */

/* Interpolated pixel position of a segment, in board space. */
static void SegmentPosition(const Game *game, int index, float t,
                            float *outX, float *outY)
{
    const Snake *snake = &game->snake;
    Vector2i current = snake->segments[index];
    Vector2i previous = snake->previous[index];
    int deltaX = current.x - previous.x;
    int deltaY = current.y - previous.y;

    /* A jump of more than one cell means the segment wrapped; snap instead of
     * sliding it across the whole board. */
    if (deltaX > 1 || deltaX < -1 || deltaY > 1 || deltaY < -1) {
        previous = current;
    }

    *outX = (float)BOARD_ORIGIN_X +
            ((float)previous.x + (float)(current.x - previous.x) * t) * CELL_SIZE;
    *outY = (float)BOARD_ORIGIN_Y +
            ((float)previous.y + (float)(current.y - previous.y) * t) * CELL_SIZE;
}

static void RenderBoardBackground(const Game *game, const Theme *theme,
                                  int offsetX, int offsetY)
{
    int x;
    int y;

    Gfx_FillRect(BOARD_ORIGIN_X + offsetX, BOARD_ORIGIN_Y + offsetY,
                 BOARD_PIXEL_WIDTH, BOARD_PIXEL_HEIGHT, theme->boardBackground);

    if (game->settings->showGrid) {
        for (x = 1; x < GRID_WIDTH; ++x) {
            Gfx_VLine(BOARD_ORIGIN_X + offsetX + x * CELL_SIZE,
                      BOARD_ORIGIN_Y + offsetY, BOARD_PIXEL_HEIGHT, theme->boardGrid);
        }
        for (y = 1; y < GRID_HEIGHT; ++y) {
            Gfx_HLine(BOARD_ORIGIN_X + offsetX,
                      BOARD_ORIGIN_Y + offsetY + y * CELL_SIZE,
                      BOARD_PIXEL_WIDTH, theme->boardGrid);
        }
    }

    /*
     * A solid border means lethal walls; in wrap mode it is thinner and
     * shimmers, which reads as "this edge is passable".
     */
    if (game->wrapEnabled) {
        int alpha = 90 + (int)(50.0f * (0.5f + 0.5f * sinf(game->pulse * 2.4f)));
        Gfx_RectOutline(BOARD_ORIGIN_X + offsetX - 2, BOARD_ORIGIN_Y + offsetY - 2,
                        BOARD_PIXEL_WIDTH + 4, BOARD_PIXEL_HEIGHT + 4, 1,
                        Gfx_WithAlpha(theme->boardBorder, alpha));
    } else {
        Gfx_RectOutline(BOARD_ORIGIN_X + offsetX - 2, BOARD_ORIGIN_Y + offsetY - 2,
                        BOARD_PIXEL_WIDTH + 4, BOARD_PIXEL_HEIGHT + 4, 2,
                        theme->boardBorder);
    }
}

static void RenderFood(const Game *game, const Theme *theme,
                       int offsetX, int offsetY)
{
    int i;

    for (i = 0; i < MAX_FOOD_ITEMS; ++i) {
        const Food *food = &game->food.items[i];
        const FoodTypeInfo *info;
        Color color;
        float pulse;
        int size;
        int x;
        int y;
        int inset;

        if (!food->active) {
            continue;
        }
        info = Food_Info(food->type);

        switch (food->type) {
            case FOOD_BONUS:      color = theme->foodBonus;      break;
            case FOOD_SPEED:      color = theme->foodSpeed;      break;
            case FOOD_MULTIPLIER: color = theme->foodMultiplier; break;
            default:              color = theme->foodNormal;     break;
        }

        /* Specials blink faster as they run out of time. */
        pulse = 0.5f + 0.5f * sinf(food->age * (food->type == FOOD_NORMAL ? 4.0f : 9.0f));
        if (info->lifetime > 0.0f && food->life < 1.5f) {
            if (sinf(food->life * 22.0f) < 0.0f) {
                continue;   /* flash off */
            }
        }

        Game_CellToScreen(food->pos.x, food->pos.y, &x, &y);
        x += offsetX;
        y += offsetY;

        /*
         * The size is fixed so the shape never degenerates into a cross at the
         * small end of the pulse; the animation lives in the glow instead.
         */
        inset = FOOD_INSET;
        size = CELL_SIZE - inset * 2;

        Gfx_Glow(x + inset, y + inset, size, size, FOOD_GLOW_LAYERS, 5,
                 Gfx_WithAlpha(color, 100 + (int)(pulse * 100.0f)));
        Gfx_RoundedRect(x + inset, y + inset, size, size, 2, color);

        /* Specials get a bright core so they stand out from normal food. */
        if (food->type != FOOD_NORMAL) {
            int coreInset = inset + 3;
            int coreSize = CELL_SIZE - coreInset * 2;
            if (coreSize > 0) {
                Gfx_FillRect(x + coreInset, y + coreInset, coreSize, coreSize,
                             GFX_RGBA(255, 255, 255, 160 + (int)(pulse * 95.0f)));
            }
        }
    }
}

static void RenderSnake(const Game *game, const Theme *theme,
                        int offsetX, int offsetY)
{
    const Snake *snake = &game->snake;
    float t = 1.0f;
    float interval = game->moveInterval;
    int i;
    float headX;
    float headY;
    int deathFade = 255;

    if (game->speedBoostTimer > 0.0f) {
        interval *= SPEED_BOOST_FACTOR;
    }
    if (interval > 0.0f && !game->over) {
        t = game->moveTimer / interval;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
    }

    if (game->over) {
        float fade = 1.0f - (game->endTimer / DEATH_ANIM_DURATION);
        if (fade < 0.25f) {
            fade = 0.25f;
        }
        deathFade = (int)(255.0f * fade);
    }

    /* Tail first so the head draws on top. */
    for (i = snake->length - 1; i >= 1; --i) {
        float x;
        float y;
        float ratio = (float)i / (float)(snake->length > 1 ? snake->length - 1 : 1);
        Color color = Gfx_Lerp(theme->snakeBody, theme->snakeBodyAlt, ratio);
        bool isTail = (i == snake->length - 1);
        /*
         * Body segments fill their whole cell with square corners so the body
         * reads as one continuous piece; only the tail tip is inset and
         * rounded, which gives the taper. Colour carries the rest.
         */
        int inset = isTail ? 1 : SEGMENT_INSET;
        int size = CELL_SIZE - inset * 2;

        SegmentPosition(game, i, t, &x, &y);
        if (size < 2) {
            size = 2;
        }
        Gfx_RoundedRect((int)x + inset + offsetX, (int)y + inset + offsetY,
                        size, size, isTail ? 2 : 0, Gfx_WithAlpha(color, deathFade));
    }

    SegmentPosition(game, 0, t, &headX, &headY);
    {
        int hx = (int)headX + offsetX;
        int hy = (int)headY + offsetY;
        int size = CELL_SIZE - SEGMENT_INSET * 2;
        Color headColor = Gfx_WithAlpha(theme->snakeHead, deathFade);
        int eyeSize = 3;
        Color eyeColor = GFX_RGBA(10, 14, 22, deathFade);
        int ex1;
        int ey1;
        int ex2;
        int ey2;
        Vector2i step = kDirectionDelta[snake->direction];

        Gfx_Glow(hx + SEGMENT_INSET, hy + SEGMENT_INSET, size, size,
                 HEAD_GLOW_LAYERS, 6, Gfx_WithAlpha(theme->snakeGlow, deathFade));
        Gfx_RoundedRect(hx + SEGMENT_INSET, hy + SEGMENT_INSET, size, size, 4,
                        headColor);

        /* Eyes sit on the leading edge, offset across the direction of travel. */
        ex1 = hx + CELL_SIZE / 2 - eyeSize / 2 + step.x * 3 - step.y * 3;
        ey1 = hy + CELL_SIZE / 2 - eyeSize / 2 + step.y * 3 - step.x * 3;
        ex2 = hx + CELL_SIZE / 2 - eyeSize / 2 + step.x * 3 + step.y * 3;
        ey2 = hy + CELL_SIZE / 2 - eyeSize / 2 + step.y * 3 + step.x * 3;

        if (!game->over) {
            Gfx_FillRect(ex1, ey1, eyeSize, eyeSize, eyeColor);
            Gfx_FillRect(ex2, ey2, eyeSize, eyeSize, eyeColor);
        }
    }
}

static void RenderHud(const Game *game, const Theme *theme)
{
    char buffer[48];
    int barY = HUD_BOTTOM_Y + 4;
    int badgeX = BOARD_ORIGIN_X;

    /* Top bar */
    Gfx_FillRect(0, 0, SCREEN_WIDTH, HUD_TOP_HEIGHT - 2, theme->hud);
    Gfx_HLine(0, HUD_TOP_HEIGHT - 2, SCREEN_WIDTH, Gfx_WithAlpha(theme->boardBorder, 90));

    Font_Draw(BOARD_ORIGIN_X, 6, 1.0f, theme->textDim, "SCORE");
    snprintf(buffer, sizeof(buffer), "%d", game->score);
    Font_Draw(BOARD_ORIGIN_X + Font_TextWidth("SCORE ", 1.0f), 6, 1.0f,
              theme->textPrimary, buffer);

    if (game->mode == MODE_TIME_ATTACK) {
        int seconds = (int)(game->timeRemaining + 0.999f);
        Color timeColor = (game->timeRemaining <= 10.0f)
                        ? theme->textDanger : theme->textAccent;
        snprintf(buffer, sizeof(buffer), "%d:%02d", seconds / 60, seconds % 60);
        Font_DrawAligned(SCREEN_WIDTH / 2, 6, 1.0f, timeColor,
                         FONT_ALIGN_CENTER, buffer);
    }

    snprintf(buffer, sizeof(buffer), "BEST %d", game->highScore);
    Font_DrawAligned(SCREEN_WIDTH - BOARD_ORIGIN_X, 6, 1.0f, theme->textSecondary,
                     FONT_ALIGN_RIGHT, buffer);

    /* Bottom bar */
    Gfx_FillRect(0, HUD_BOTTOM_Y + 2, SCREEN_WIDTH, SCREEN_HEIGHT - HUD_BOTTOM_Y - 2,
                 theme->hud);

    snprintf(buffer, sizeof(buffer), "%s  %s", GameMode_Name(game->mode),
             Difficulty_Name(game->difficulty));
    Font_Draw(badgeX, barY, 1.0f, theme->textSecondary, buffer);

    snprintf(buffer, sizeof(buffer), "LEN %d   SPD %d",
             game->snake.length, Game_SpeedLevel(game));
    Font_DrawAligned(SCREEN_WIDTH - BOARD_ORIGIN_X, barY, 1.0f, theme->textDim,
                     FONT_ALIGN_RIGHT, buffer);

    /* Active power-ups, centred between the two labels. */
    if (game->multiplierTimer > 0.0f || game->speedBoostTimer > 0.0f) {
        char status[32];
        status[0] = '\0';
        if (game->multiplierTimer > 0.0f) {
            snprintf(status, sizeof(status), "x%d", game->multiplier);
        }
        if (game->speedBoostTimer > 0.0f) {
            size_t used = strlen(status);
            snprintf(status + used, sizeof(status) - used, "%sBOOST",
                     used ? " " : "");
        }
        Font_DrawAligned(SCREEN_WIDTH / 2, barY, 1.0f, theme->textAccent,
                         FONT_ALIGN_CENTER, status);
    }
}

void Game_Render(const Game *game, const Theme *theme)
{
    int offsetX = 0;
    int offsetY = 0;

    if (!game || !theme || !game->settings) {
        return;
    }

    Gfx_GradientRectV(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT,
                      theme->backgroundTop, theme->backgroundBottom);

    /* Screen shake on impact, decaying with the timer. */
    if (game->shakeTimer > 0.0f) {
        float strength = game->shakeTimer / SHAKE_DURATION;
        offsetX = (int)(sinf(game->shakeTimer * 70.0f) * SHAKE_AMPLITUDE * strength);
        offsetY = (int)(cosf(game->shakeTimer * 61.0f) * SHAKE_AMPLITUDE * strength);
    }

    RenderBoardBackground(game, theme, offsetX, offsetY);
    RenderFood(game, theme, offsetX, offsetY);
    RenderSnake(game, theme, offsetX, offsetY);
    Particles_Render();
    RenderHud(game, theme);

    /* Brief white flash when food is collected. */
    if (game->flashTimer > 0.0f) {
        int alpha = (int)(60.0f * (game->flashTimer / 0.18f));
        Gfx_FillRect(BOARD_ORIGIN_X, BOARD_ORIGIN_Y,
                     BOARD_PIXEL_WIDTH, BOARD_PIXEL_HEIGHT,
                     GFX_RGBA(255, 255, 255, alpha));
    }
}
