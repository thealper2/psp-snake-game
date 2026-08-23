/*
 * main.c - PSP entry point.
 *
 * Sets up the exit callback thread required by PSP homebrew, then hands
 * control to the application state machine in app.c.
 */
#include "app.h"

#include <pspkernel.h>

PSP_MODULE_INFO("PSPSnake", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(4096);

static int ExitCallback(int arg1, int arg2, void *common)
{
    (void)arg1;
    (void)arg2;
    (void)common;

    /* Ask the main loop to unwind; it exits the game once it has cleaned up. */
    App_RequestExit();
    return 0;
}

static int CallbackThread(SceSize args, void *argp)
{
    int callbackId;

    (void)args;
    (void)argp;

    callbackId = sceKernelCreateCallback("Exit Callback", ExitCallback, NULL);
    if (callbackId >= 0) {
        sceKernelRegisterExitCallback(callbackId);
    }
    sceKernelSleepThreadCB();
    return 0;
}

static void SetupCallbacks(void)
{
    int threadId = sceKernelCreateThread("update_thread", CallbackThread,
                                         0x11, 0xFA0, 0, 0);
    if (threadId >= 0) {
        sceKernelStartThread(threadId, 0, 0);
    }
}

int main(int argc, char *argv[])
{
    SetupCallbacks();

    if (App_Init(argc > 0 ? argv[0] : (const char *)0)) {
        App_Run();
        App_Shutdown();
    }

    sceKernelExitGame();
    return 0;
}
