/*
 * types.c - Lookup tables and name strings for the shared enumerations.
 */
#include "types.h"

const Vector2i kDirectionDelta[DIR_COUNT] = {
    {  0, -1 },   /* DIR_UP    */
    {  0,  1 },   /* DIR_DOWN  */
    { -1,  0 },   /* DIR_LEFT  */
    {  1,  0 }    /* DIR_RIGHT */
};

bool Direction_IsOpposite(Direction a, Direction b)
{
    if (a < 0 || b < 0 || a >= DIR_COUNT || b >= DIR_COUNT) {
        return false;
    }
    return kDirectionDelta[a].x == -kDirectionDelta[b].x &&
           kDirectionDelta[a].y == -kDirectionDelta[b].y;
}

const char *GameMode_Name(GameMode mode)
{
    switch (mode) {
        case MODE_CLASSIC:     return "CLASSIC";
        case MODE_WRAP:        return "WRAP";
        case MODE_TIME_ATTACK: return "TIME ATTACK";
        default:               return "UNKNOWN";
    }
}

const char *GameMode_Description(GameMode mode)
{
    switch (mode) {
        case MODE_CLASSIC:     return "Walls are lethal. Grow and survive.";
        case MODE_WRAP:        return "Edges wrap. Only you can kill you.";
        case MODE_TIME_ATTACK: return "Score as much as you can in 90s.";
        default:               return "";
    }
}

const char *Difficulty_Name(Difficulty difficulty)
{
    switch (difficulty) {
        case DIFFICULTY_EASY:   return "EASY";
        case DIFFICULTY_NORMAL: return "NORMAL";
        case DIFFICULTY_HARD:   return "HARD";
        case DIFFICULTY_INSANE: return "INSANE";
        default:                return "UNKNOWN";
    }
}

const char *ControlMode_Name(ControlMode mode)
{
    switch (mode) {
        case CONTROL_BOTH:        return "D-PAD + STICK";
        case CONTROL_DPAD_ONLY:   return "D-PAD ONLY";
        case CONTROL_ANALOG_ONLY: return "STICK ONLY";
        default:                  return "UNKNOWN";
    }
}
