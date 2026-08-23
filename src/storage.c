/*
 * storage.c - Save-file path resolution.
 */
#include "storage.h"

#include <stdio.h>
#include <string.h>

#define STORAGE_PATH_MAX 256
#define STORAGE_FALLBACK_DIR "ms0:/PSP/GAME/PSPSNAKE"

static char g_baseDirectory[STORAGE_PATH_MAX] = STORAGE_FALLBACK_DIR;

void Storage_Init(const char *argv0)
{
    const char *slash;
    size_t length;

    if (!argv0 || !*argv0) {
        return;
    }

    /* argv[0] is the full path of the EBOOT; keep everything before the name. */
    slash = strrchr(argv0, '/');
    if (!slash) {
        slash = strrchr(argv0, '\\');
    }
    if (!slash) {
        return;   /* no directory component; keep the fallback */
    }

    length = (size_t)(slash - argv0);
    if (length == 0 || length >= sizeof(g_baseDirectory)) {
        return;
    }

    memcpy(g_baseDirectory, argv0, length);
    g_baseDirectory[length] = '\0';
}

bool Storage_ResolvePath(const char *fileName, char *out, size_t outSize)
{
    int written;

    if (!fileName || !out || outSize == 0) {
        return false;
    }
    written = snprintf(out, outSize, "%s/%s", g_baseDirectory, fileName);
    if (written < 0 || (size_t)written >= outSize) {
        out[0] = '\0';
        return false;
    }
    return true;
}

const char *Storage_BaseDirectory(void)
{
    return g_baseDirectory;
}
