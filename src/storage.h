/*
 * storage.h - Resolves save-file paths next to the running EBOOT.
 *
 * On a real PSP the working directory is not guaranteed, so the directory is
 * derived from argv[0] at start-up with a sensible fallback.
 */
#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>
#include <stddef.h>

/* argv0 may be NULL; a default ms0: path is then used. */
void Storage_Init(const char *argv0);

/* Writes "<base dir>/<fileName>" into out. Returns false if it would not fit. */
bool Storage_ResolvePath(const char *fileName, char *out, size_t outSize);

const char *Storage_BaseDirectory(void);

#endif /* STORAGE_H */
