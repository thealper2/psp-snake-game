/*
 * input.c - Controller sampling, edge detection and analog conditioning.
 */
#include "input.h"

#include <pspctrl.h>
#include <string.h>

/* Stick must leave this radius before it counts as a direction at all. */
#define ANALOG_DEAD_ZONE      42
/* The dominant axis must beat the other by this much to pick a direction,
 * which stops diagonal input from flickering between two directions. */
#define ANALOG_DOMINANCE      12
#define ANALOG_CENTRE         128

#define MENU_REPEAT_DELAY     0.34f
#define MENU_REPEAT_INTERVAL  0.11f

typedef struct {
    unsigned int down;
    unsigned int pressed;
    unsigned int released;
    int analogX;
    int analogY;
    Direction menuDirection;
    Direction lastMenuDirection;
    float repeatTimer;
} InputState;

static InputState g_input;

void Input_Init(void)
{
    memset(&g_input, 0, sizeof(g_input));
    g_input.menuDirection = DIR_NONE;
    g_input.lastMenuDirection = DIR_NONE;

    sceCtrlSetSamplingCycle(0);                    /* sample once per frame */
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);  /* required for the stick */
}

/* Converts the raw stick position into a direction, or DIR_NONE. */
static Direction AnalogDirection(int ax, int ay)
{
    int absX = ax < 0 ? -ax : ax;
    int absY = ay < 0 ? -ay : ay;

    if (absX < ANALOG_DEAD_ZONE && absY < ANALOG_DEAD_ZONE) {
        return DIR_NONE;
    }
    if (absX > absY + ANALOG_DOMINANCE) {
        return ax < 0 ? DIR_LEFT : DIR_RIGHT;
    }
    if (absY > absX + ANALOG_DOMINANCE) {
        return ay < 0 ? DIR_UP : DIR_DOWN;
    }
    return DIR_NONE;   /* too close to a diagonal to be unambiguous */
}

static Direction DpadDirection(unsigned int buttons)
{
    if (buttons & PSP_CTRL_UP)    return DIR_UP;
    if (buttons & PSP_CTRL_DOWN)  return DIR_DOWN;
    if (buttons & PSP_CTRL_LEFT)  return DIR_LEFT;
    if (buttons & PSP_CTRL_RIGHT) return DIR_RIGHT;
    return DIR_NONE;
}

void Input_Update(float deltaTime)
{
    SceCtrlData pad;
    unsigned int previous = g_input.down;
    Direction combined;

    if (sceCtrlReadBufferPositive(&pad, 1) < 0) {
        /* Keep the previous state rather than reporting phantom releases. */
        g_input.pressed = 0;
        g_input.released = 0;
        return;
    }

    g_input.down     = pad.Buttons;
    g_input.pressed  = pad.Buttons & ~previous;
    g_input.released = previous & ~pad.Buttons;
    g_input.analogX  = (int)pad.Lx - ANALOG_CENTRE;
    g_input.analogY  = (int)pad.Ly - ANALOG_CENTRE;

    /* Menu repeat: D-pad first, stick as a fallback. */
    combined = DpadDirection(g_input.down);
    if (combined == DIR_NONE) {
        combined = AnalogDirection(g_input.analogX, g_input.analogY);
    }

    if (combined == DIR_NONE) {
        g_input.menuDirection = DIR_NONE;
        g_input.lastMenuDirection = DIR_NONE;
        g_input.repeatTimer = 0.0f;
    } else if (combined != g_input.lastMenuDirection) {
        g_input.menuDirection = combined;          /* initial press */
        g_input.lastMenuDirection = combined;
        g_input.repeatTimer = MENU_REPEAT_DELAY;
    } else {
        g_input.repeatTimer -= deltaTime;
        if (g_input.repeatTimer <= 0.0f) {
            g_input.menuDirection = combined;      /* auto-repeat */
            g_input.repeatTimer = MENU_REPEAT_INTERVAL;
        } else {
            g_input.menuDirection = DIR_NONE;
        }
    }
}

bool Input_Down(unsigned int buttons)
{
    return (g_input.down & buttons) != 0;
}

bool Input_Pressed(unsigned int buttons)
{
    return (g_input.pressed & buttons) != 0;
}

bool Input_Released(unsigned int buttons)
{
    return (g_input.released & buttons) != 0;
}

int Input_AnalogX(void)
{
    return g_input.analogX;
}

int Input_AnalogY(void)
{
    return g_input.analogY;
}

Direction Input_SteerDirection(ControlMode mode)
{
    Direction direction = DIR_NONE;

    if (mode != CONTROL_ANALOG_ONLY) {
        direction = DpadDirection(g_input.down);
    }
    if (direction == DIR_NONE && mode != CONTROL_DPAD_ONLY) {
        direction = AnalogDirection(g_input.analogX, g_input.analogY);
    }
    return direction;
}

Direction Input_MenuDirection(void)
{
    return g_input.menuDirection;
}
