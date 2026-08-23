/*
 * snake.h - Snake body state and grid movement.
 *
 * The body is a fixed-size array of grid cells, head first. Each step also
 * records the previous cell of every segment so the renderer can interpolate
 * between grid positions without the simulation leaving the grid.
 */
#ifndef SNAKE_H
#define SNAKE_H

#include "config.h"
#include "types.h"

typedef struct {
    Vector2i segments[MAX_SNAKE_LENGTH];
    Vector2i previous[MAX_SNAKE_LENGTH];
    int length;

    Direction direction;      /* direction applied on the last step        */
    Direction nextDirection;  /* direction that will apply on the next step */

    int pendingGrowth;        /* segments still to be added                 */
} Snake;

void Snake_Init(Snake *snake, int startX, int startY, int length, Direction direction);

/*
 * Queues a direction change. Reversing straight back into the neck is
 * rejected, as is any change while one is already queued for this step.
 * Returns true when the request was accepted.
 */
bool Snake_RequestDirection(Snake *snake, Direction direction);

/* Cell the head will occupy on the next step. */
Vector2i Snake_NextHead(const Snake *snake, bool wrap);

/*
 * Advances one cell. Returns false if the snake left the board and wrapping is
 * disabled, in which case the body is left untouched.
 */
bool Snake_Step(Snake *snake, bool wrap);

void Snake_Grow(Snake *snake, int amount);

bool Snake_HeadHitsBody(const Snake *snake);
/* skipTail ignores the last segment, which moves away on the same step. */
bool Snake_Occupies(const Snake *snake, int x, int y, bool skipTail);

bool Snake_IsFull(const Snake *snake);

#endif /* SNAKE_H */
