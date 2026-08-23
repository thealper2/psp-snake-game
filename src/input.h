/*
 * input.h - Controller sampling with edge detection and analog handling.
 *
 * The analog stick is converted to a discrete direction with a dead zone and a
 * dominance margin, so small wobbles never produce spurious turns. Menu
 * navigation additionally goes through a repeat timer.
 */
#ifndef INPUT_H
#define INPUT_H

#include "types.h"

void Input_Init(void);
void Input_Update(float deltaTime);

/* Raw button state for this frame. Masks are PSP_CTRL_* values. */
bool Input_Down(unsigned int buttons);
bool Input_Pressed(unsigned int buttons);
bool Input_Released(unsigned int buttons);

/* Analog stick offset from centre, -128..127. */
int  Input_AnalogX(void);
int  Input_AnalogY(void);

/*
 * Direction currently requested for the snake, or DIR_NONE. Held input keeps
 * reporting the same direction, which is what steering wants.
 */
Direction Input_SteerDirection(ControlMode mode);

/*
 * Direction for menu navigation: fires once on press, then repeats while held.
 * Always accepts both the D-pad and the stick regardless of control mode.
 */
Direction Input_MenuDirection(void);

#endif /* INPUT_H */
