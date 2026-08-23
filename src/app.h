/*
 * app.h - Application state machine and main loop.
 *
 * App owns every subsystem and the single GameState. Screens report actions;
 * only App_Transition changes state, which keeps the flow in one place.
 */
#ifndef APP_H
#define APP_H

#include <stdbool.h>

/* Initialises subsystems. argv0 locates the save files. */
bool App_Init(const char *argv0);

/* Runs until the player exits or the system requests shutdown. */
void App_Run(void);

void App_Shutdown(void);

/* Called from the exit callback thread. */
void App_RequestExit(void);

#endif /* APP_H */
