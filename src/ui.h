/*
 * ui.h - Reusable widgets shared by every menu and overlay screen.
 *
 * Keeping the drawing here means the screen modules only describe layout and
 * behaviour, and a theme change is picked up everywhere at once.
 */
#ifndef UI_H
#define UI_H

#include "graphics.h"
#include "theme.h"

/* Animated menu backdrop: gradient, drifting grid and a roaming snake motif. */
void UI_DrawBackground(const Theme *theme, float time);

/* Translucent card used to group content. */
void UI_DrawPanel(int x, int y, int w, int h, const Theme *theme);

/* Large glowing wordmark, centred on centerX. */
void UI_DrawTitle(int centerX, int y, const char *text, const Theme *theme,
                  float time);

/* Small caption under a title. */
void UI_DrawSubtitle(int centerX, int y, const char *text, const Theme *theme);

/*
 * One menu row. value may be NULL for plain entries; when present it is right
 * aligned, which is what the settings screen needs.
 */
void UI_DrawMenuItem(int x, int y, int w, const char *label, const char *value,
                     bool selected, const Theme *theme, float time);

/* Button hint strip along the bottom of the screen. */
void UI_DrawHints(const char *text, const Theme *theme);

/* Full-screen dim, used behind pause and game over. */
void UI_DimScreen(int alpha);

/* Horizontal 0..1 progress bar. */
void UI_DrawBar(int x, int y, int w, int h, float fill, Color color,
                const Theme *theme);

#endif /* UI_H */
