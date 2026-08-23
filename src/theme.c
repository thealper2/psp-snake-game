/*
 * theme.c - Palette definitions.
 */
#include "theme.h"

static const Theme kThemes[THEME_COUNT] = {
    /* THEME_NEON: dark futuristic base with cyan/magenta accents. */
    {
        "NEON",
        GFX_RGB(10, 12, 24), GFX_RGB(4, 5, 12),
        GFX_RGBA(18, 22, 40, 235), GFX_RGB(60, 200, 220), GFX_RGBA(8, 10, 20, 230),
        GFX_RGB(9, 11, 22), GFX_RGBA(40, 60, 90, 90), GFX_RGB(0, 220, 235), GFX_RGBA(0, 220, 235, 120),
        GFX_RGB(120, 255, 200), GFX_RGB(0, 210, 160), GFX_RGB(0, 170, 140), GFX_RGBA(0, 255, 190, 140),
        GFX_RGB(255, 70, 120), GFX_RGB(255, 200, 40), GFX_RGB(90, 180, 255), GFX_RGB(200, 110, 255),
        GFX_RGB(235, 245, 255), GFX_RGB(150, 175, 200), GFX_RGB(80, 95, 120),
        GFX_RGB(0, 230, 245), GFX_RGB(255, 80, 100)
    },
    /* THEME_CLASSIC: muted console greys with a warm accent. */
    {
        "CLASSIC",
        GFX_RGB(28, 30, 36), GFX_RGB(14, 15, 19),
        GFX_RGBA(38, 41, 49, 235), GFX_RGB(120, 130, 145), GFX_RGBA(20, 22, 27, 230),
        GFX_RGB(22, 24, 29), GFX_RGBA(60, 65, 76, 90), GFX_RGB(150, 160, 175), GFX_RGBA(150, 160, 175, 70),
        GFX_RGB(230, 235, 240), GFX_RGB(170, 200, 130), GFX_RGB(140, 170, 105), GFX_RGBA(190, 220, 150, 90),
        GFX_RGB(215, 90, 70), GFX_RGB(230, 185, 90), GFX_RGB(120, 170, 215), GFX_RGB(180, 140, 210),
        GFX_RGB(240, 240, 240), GFX_RGB(165, 170, 180), GFX_RGB(95, 100, 110),
        GFX_RGB(235, 175, 80), GFX_RGB(220, 90, 80)
    },
    /* THEME_MONOCHROME: single-hue high contrast. */
    {
        "MONOCHROME",
        GFX_RGB(16, 16, 16), GFX_RGB(6, 6, 6),
        GFX_RGBA(26, 26, 26, 235), GFX_RGB(190, 190, 190), GFX_RGBA(12, 12, 12, 230),
        GFX_RGB(12, 12, 12), GFX_RGBA(55, 55, 55, 90), GFX_RGB(210, 210, 210), GFX_RGBA(255, 255, 255, 60),
        GFX_RGB(255, 255, 255), GFX_RGB(195, 195, 195), GFX_RGB(160, 160, 160), GFX_RGBA(255, 255, 255, 90),
        GFX_RGB(235, 235, 235), GFX_RGB(255, 255, 255), GFX_RGB(180, 180, 180), GFX_RGB(215, 215, 215),
        GFX_RGB(250, 250, 250), GFX_RGB(175, 175, 175), GFX_RGB(100, 100, 100),
        GFX_RGB(255, 255, 255), GFX_RGB(230, 230, 230)
    },
    /* THEME_RETRO_GREEN: phosphor terminal. */
    {
        "RETRO GREEN",
        GFX_RGB(6, 20, 10), GFX_RGB(2, 8, 4),
        GFX_RGBA(10, 30, 16, 235), GFX_RGB(70, 200, 110), GFX_RGBA(4, 14, 8, 230),
        GFX_RGB(5, 17, 9), GFX_RGBA(30, 80, 45, 90), GFX_RGB(80, 220, 120), GFX_RGBA(80, 255, 130, 110),
        GFX_RGB(200, 255, 190), GFX_RGB(90, 230, 110), GFX_RGB(60, 185, 85), GFX_RGBA(120, 255, 150, 120),
        GFX_RGB(230, 255, 120), GFX_RGB(255, 235, 130), GFX_RGB(150, 255, 200), GFX_RGB(210, 255, 160),
        GFX_RGB(190, 255, 200), GFX_RGB(120, 200, 140), GFX_RGB(60, 110, 75),
        GFX_RGB(140, 255, 170), GFX_RGB(255, 160, 120)
    }
};

const Theme *Theme_Get(ThemeId id)
{
    if (id < 0 || id >= THEME_COUNT) {
        id = THEME_NEON;
    }
    return &kThemes[id];
}

const char *Theme_Name(ThemeId id)
{
    return Theme_Get(id)->name;
}
