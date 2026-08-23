/*
 * snake.c - Snake body state and grid movement.
 */
#include "snake.h"

#include <string.h>

static int WrapCoordinate(int value, int limit)
{
    if (value < 0) {
        return limit - 1;
    }
    if (value >= limit) {
        return 0;
    }
    return value;
}

void Snake_Init(Snake *snake, int startX, int startY, int length, Direction direction)
{
    int i;
    Vector2i step;

    if (!snake) {
        return;
    }
    memset(snake, 0, sizeof(*snake));

    if (direction < 0 || direction >= DIR_COUNT) {
        direction = DIR_RIGHT;
    }
    if (length < 1) {
        length = 1;
    }
    if (length > MAX_SNAKE_LENGTH) {
        length = MAX_SNAKE_LENGTH;
    }

    snake->length = length;
    snake->direction = direction;
    snake->nextDirection = direction;
    snake->pendingGrowth = 0;

    /* The body trails straight back from the head, clamped inside the grid. */
    step = kDirectionDelta[direction];
    for (i = 0; i < length; ++i) {
        int x = startX - step.x * i;
        int y = startY - step.y * i;

        if (x < 0) x = 0;
        if (y < 0) y = 0;
        if (x >= GRID_WIDTH)  x = GRID_WIDTH - 1;
        if (y >= GRID_HEIGHT) y = GRID_HEIGHT - 1;

        snake->segments[i].x = x;
        snake->segments[i].y = y;
        snake->previous[i] = snake->segments[i];
    }
}

bool Snake_RequestDirection(Snake *snake, Direction direction)
{
    if (!snake || direction < 0 || direction >= DIR_COUNT) {
        return false;
    }
    if (direction == snake->nextDirection) {
        return false;
    }
    /*
     * Compare against the direction actually travelled, not the queued one:
     * otherwise two quick turns within a single step could fold the snake back
     * into its own neck.
     */
    if (Direction_IsOpposite(direction, snake->direction) && snake->length > 1) {
        return false;
    }
    snake->nextDirection = direction;
    return true;
}

Vector2i Snake_NextHead(const Snake *snake, bool wrap)
{
    Vector2i head;
    Vector2i step;

    head.x = 0;
    head.y = 0;
    if (!snake || snake->length <= 0) {
        return head;
    }

    step = kDirectionDelta[snake->nextDirection];
    head.x = snake->segments[0].x + step.x;
    head.y = snake->segments[0].y + step.y;

    if (wrap) {
        head.x = WrapCoordinate(head.x, GRID_WIDTH);
        head.y = WrapCoordinate(head.y, GRID_HEIGHT);
    }
    return head;
}

bool Snake_Step(Snake *snake, bool wrap)
{
    Vector2i head;
    int i;

    if (!snake || snake->length <= 0) {
        return false;
    }

    head = Snake_NextHead(snake, wrap);
    if (!wrap && (head.x < 0 || head.y < 0 ||
                  head.x >= GRID_WIDTH || head.y >= GRID_HEIGHT)) {
        return false;   /* caller turns this into a wall collision */
    }

    memcpy(snake->previous, snake->segments,
           sizeof(Vector2i) * (size_t)snake->length);

    snake->direction = snake->nextDirection;

    /* Grow before shifting so the new tail cell inherits a valid position. */
    if (snake->pendingGrowth > 0 && snake->length < MAX_SNAKE_LENGTH) {
        snake->previous[snake->length] = snake->segments[snake->length - 1];
        snake->length++;
        snake->pendingGrowth--;
    }

    for (i = snake->length - 1; i > 0; --i) {
        snake->segments[i] = snake->segments[i - 1];
    }
    snake->segments[0] = head;

    return true;
}

void Snake_Grow(Snake *snake, int amount)
{
    if (!snake || amount <= 0) {
        return;
    }
    snake->pendingGrowth += amount;
    /* Never queue more growth than the body can ever hold. */
    if (snake->pendingGrowth > MAX_SNAKE_LENGTH - snake->length) {
        snake->pendingGrowth = MAX_SNAKE_LENGTH - snake->length;
    }
    if (snake->pendingGrowth < 0) {
        snake->pendingGrowth = 0;
    }
}

bool Snake_HeadHitsBody(const Snake *snake)
{
    int i;

    if (!snake || snake->length < 2) {
        return false;
    }
    for (i = 1; i < snake->length; ++i) {
        if (snake->segments[i].x == snake->segments[0].x &&
            snake->segments[i].y == snake->segments[0].y) {
            return true;
        }
    }
    return false;
}

bool Snake_Occupies(const Snake *snake, int x, int y, bool skipTail)
{
    int i;
    int count;

    if (!snake) {
        return false;
    }
    count = snake->length;
    if (skipTail && count > 1) {
        count--;
    }
    for (i = 0; i < count; ++i) {
        if (snake->segments[i].x == x && snake->segments[i].y == y) {
            return true;
        }
    }
    return false;
}

bool Snake_IsFull(const Snake *snake)
{
    return snake && snake->length >= MAX_SNAKE_LENGTH;
}
