/*
 * theme.h - Named colour palettes.
 *
 * Every colour the game draws comes from a Theme, so adding a new look means
 * adding one table entry in theme.c and nothing else.
 */
#ifndef THEME_H
#define THEME_H

#include "graphics.h"
#include "types.h"

typedef struct {
    const char *name;

    /* Background and chrome */
    Color backgroundTop;
    Color backgroundBottom;
    Color panel;
    Color panelBorder;
    Color hud;

    /* Play field */
    Color boardBackground;
    Color boardGrid;
    Color boardBorder;
    Color boardGlow;

    /* Snake */
    Color snakeHead;
    Color snakeBody;
    Color snakeBodyAlt;
    Color snakeGlow;

    /* Food, indexed to match FoodType ordering */
    Color foodNormal;
    Color foodBonus;
    Color foodSpeed;
    Color foodMultiplier;

    /* Text */
    Color textPrimary;
    Color textSecondary;
    Color textDim;
    Color textAccent;
    Color textDanger;
} Theme;

const Theme *Theme_Get(ThemeId id);
const char  *Theme_Name(ThemeId id);

#endif /* THEME_H */
