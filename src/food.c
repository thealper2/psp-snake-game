/*
 * food.c - Food spawning, lifetimes and the special-food schedule.
 */
#include "food.h"

#include <string.h>

/* Data table driving every food behaviour. */
static const FoodTypeInfo kFoodTypes[FOOD_TYPE_COUNT] = {
    /* name          score growth lifetime          weight */
    { "FOOD",           10,   1,   0.0f,               0 },  /* FOOD_NORMAL     */
    { "BONUS",          50,   1,   7.0f,               5 },  /* FOOD_BONUS      */
    { "SPEED",          15,   1,   6.0f,               3 },  /* FOOD_SPEED      */
    { "MULTIPLIER",     20,   1,   6.0f,               3 }   /* FOOD_MULTIPLIER */
};

const FoodTypeInfo *Food_Info(FoodType type)
{
    if (type < 0 || type >= FOOD_TYPE_COUNT) {
        type = FOOD_NORMAL;
    }
    return &kFoodTypes[type];
}

/* xorshift32: deterministic, allocation free, good enough for placement. */
static unsigned int NextRandom(unsigned int *state)
{
    unsigned int x = *state;

    if (x == 0) {
        x = 0x1234567u;
    }
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static int RandomRange(unsigned int *state, int count)
{
    if (count <= 0) {
        return 0;
    }
    return (int)(NextRandom(state) % (unsigned int)count);
}

static float RandomFloat(unsigned int *state, float low, float high)
{
    float t = (float)(NextRandom(state) & 0xFFFFu) / 65535.0f;
    return low + (high - low) * t;
}

void Food_InitField(FoodField *field, unsigned int seed)
{
    if (!field) {
        return;
    }
    memset(field, 0, sizeof(*field));
    field->rngState = seed ? seed : 0xA5A5A5A5u;
    field->specialTimer = RandomFloat(&field->rngState,
                                      SPECIAL_FOOD_MIN_DELAY,
                                      SPECIAL_FOOD_MAX_DELAY);
}

static Food *FindFreeSlot(FoodField *field)
{
    int i;

    for (i = 0; i < MAX_FOOD_ITEMS; ++i) {
        if (!field->items[i].active) {
            return &field->items[i];
        }
    }
    return (Food *)0;
}

bool Food_Spawn(FoodField *field, FoodType type, const Snake *snake)
{
    unsigned char occupied[GRID_WIDTH * GRID_HEIGHT];
    Food *slot;
    int freeCount = 0;
    int i;
    int pick;

    if (!field || !snake) {
        return false;
    }
    if (type < 0 || type >= FOOD_TYPE_COUNT) {
        return false;
    }

    slot = FindFreeSlot(field);
    if (!slot) {
        return false;
    }

    memset(occupied, 0, sizeof(occupied));
    for (i = 0; i < snake->length; ++i) {
        int x = snake->segments[i].x;
        int y = snake->segments[i].y;
        if (x >= 0 && x < GRID_WIDTH && y >= 0 && y < GRID_HEIGHT) {
            occupied[y * GRID_WIDTH + x] = 1;
        }
    }
    for (i = 0; i < MAX_FOOD_ITEMS; ++i) {
        const Food *food = &field->items[i];
        if (food->active) {
            occupied[food->pos.y * GRID_WIDTH + food->pos.x] = 1;
        }
    }

    for (i = 0; i < GRID_WIDTH * GRID_HEIGHT; ++i) {
        if (!occupied[i]) {
            freeCount++;
        }
    }
    if (freeCount == 0) {
        return false;   /* board is full: the player has effectively won */
    }

    /*
     * Pick the n-th free cell rather than retrying random cells, so spawning
     * stays O(cells) even when the board is nearly full.
     */
    pick = RandomRange(&field->rngState, freeCount);
    for (i = 0; i < GRID_WIDTH * GRID_HEIGHT; ++i) {
        if (occupied[i]) {
            continue;
        }
        if (pick == 0) {
            slot->pos.x = i % GRID_WIDTH;
            slot->pos.y = i / GRID_WIDTH;
            break;
        }
        pick--;
    }

    slot->type = type;
    slot->active = true;
    slot->age = 0.0f;
    slot->life = kFoodTypes[type].lifetime;
    return true;
}

bool Food_EnsureNormal(FoodField *field, const Snake *snake)
{
    int i;

    if (!field) {
        return false;
    }
    for (i = 0; i < MAX_FOOD_ITEMS; ++i) {
        if (field->items[i].active && field->items[i].type == FOOD_NORMAL) {
            return true;
        }
    }
    return Food_Spawn(field, FOOD_NORMAL, snake);
}

/* Picks a special type using the weights in kFoodTypes. */
static FoodType PickSpecialType(unsigned int *state)
{
    int total = 0;
    int roll;
    int i;

    for (i = 0; i < FOOD_TYPE_COUNT; ++i) {
        total += kFoodTypes[i].spawnWeight;
    }
    if (total <= 0) {
        return FOOD_BONUS;
    }
    roll = RandomRange(state, total);
    for (i = 0; i < FOOD_TYPE_COUNT; ++i) {
        roll -= kFoodTypes[i].spawnWeight;
        if (roll < 0) {
            return (FoodType)i;
        }
    }
    return FOOD_BONUS;
}

void Food_Update(FoodField *field, const Snake *snake, float deltaTime)
{
    int i;

    if (!field) {
        return;
    }

    for (i = 0; i < MAX_FOOD_ITEMS; ++i) {
        Food *food = &field->items[i];
        if (!food->active) {
            continue;
        }
        food->age += deltaTime;
        if (food->life > 0.0f) {
            food->life -= deltaTime;
            if (food->life <= 0.0f) {
                food->active = false;
            }
        }
    }

    field->specialTimer -= deltaTime;
    if (field->specialTimer <= 0.0f) {
        Food_Spawn(field, PickSpecialType(&field->rngState), snake);
        field->specialTimer = RandomFloat(&field->rngState,
                                          SPECIAL_FOOD_MIN_DELAY,
                                          SPECIAL_FOOD_MAX_DELAY);
    }

    Food_EnsureNormal(field, snake);
}

Food *Food_AtCell(FoodField *field, int x, int y)
{
    int i;

    if (!field) {
        return (Food *)0;
    }
    for (i = 0; i < MAX_FOOD_ITEMS; ++i) {
        Food *food = &field->items[i];
        if (food->active && food->pos.x == x && food->pos.y == y) {
            return food;
        }
    }
    return (Food *)0;
}

void Food_Remove(FoodField *field, Food *food)
{
    (void)field;
    if (food) {
        food->active = false;
    }
}
