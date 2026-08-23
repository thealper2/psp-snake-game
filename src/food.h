/*
 * food.h - Food spawning and the special-food table.
 *
 * Food types are described by a data table, so a new type only needs a new
 * enum value plus one row in kFoodTypes (food.c) and a colour in the theme.
 */
#ifndef FOOD_H
#define FOOD_H

#include "config.h"
#include "snake.h"
#include "types.h"

typedef enum {
    FOOD_NORMAL = 0,
    FOOD_BONUS,
    FOOD_SPEED,
    FOOD_MULTIPLIER,
    FOOD_TYPE_COUNT
} FoodType;

typedef struct {
    const char *name;
    int   score;        /* points awarded, before any multiplier            */
    int   growth;       /* segments gained                                  */
    float lifetime;     /* seconds before it disappears; <= 0 means forever */
    int   spawnWeight;  /* relative chance among special foods              */
} FoodTypeInfo;

typedef struct {
    Vector2i pos;
    FoodType type;
    bool  active;
    float life;         /* remaining seconds, unused when lifetime <= 0     */
    float age;          /* seconds since spawn, drives the pulse animation  */
} Food;

typedef struct {
    Food items[MAX_FOOD_ITEMS];
    float specialTimer;     /* seconds until the next special spawn attempt */
    unsigned int rngState;
} FoodField;

const FoodTypeInfo *Food_Info(FoodType type);

void Food_InitField(FoodField *field, unsigned int seed);

/*
 * Places a food of the given type on a free cell. Returns false when the board
 * is full or no slot is available.
 */
bool Food_Spawn(FoodField *field, FoodType type, const Snake *snake);

/* Ensures exactly one FOOD_NORMAL is present. */
bool Food_EnsureNormal(FoodField *field, const Snake *snake);

/* Ages special foods and schedules new ones. */
void Food_Update(FoodField *field, const Snake *snake, float deltaTime);

Food *Food_AtCell(FoodField *field, int x, int y);
void  Food_Remove(FoodField *field, Food *food);

#endif /* FOOD_H */
