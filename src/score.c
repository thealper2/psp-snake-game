/*
 * score.c - Persistent high score table with corruption-tolerant loading.
 */
#include "score.h"
#include "storage.h"

#include <stdio.h>
#include <string.h>

#define SCORE_FILE_MAGIC   0x534E4B53u   /* 'SNKS' */
#define SCORE_FILE_VERSION 1
#define STORAGE_PATH_MAX   256

typedef struct {
    unsigned int magic;
    unsigned int version;
    unsigned int count;
    unsigned int checksum;
    HighScoreEntry entries[HIGHSCORE_COUNT];
} HighScoreFile;

/* Simple additive checksum over the entry block; enough to catch truncation
 * and bit rot, which is all we need to decide whether to trust the file. */
static unsigned int ComputeChecksum(const HighScoreEntry *entries, unsigned int count)
{
    const unsigned char *bytes = (const unsigned char *)entries;
    size_t total = sizeof(HighScoreEntry) * HIGHSCORE_COUNT;
    unsigned int sum = 0x9E3779B9u ^ count;
    size_t i;

    for (i = 0; i < total; ++i) {
        sum = (sum << 5) + sum + bytes[i];
    }
    return sum;
}

void Score_Clear(HighScoreTable *table)
{
    if (!table) {
        return;
    }
    memset(table, 0, sizeof(*table));
}

static void CopyName(char *destination, const char *source)
{
    size_t i;

    if (!source || !*source) {
        source = DEFAULT_PLAYER_NAME;
    }
    for (i = 0; i + 1 < PLAYER_NAME_LENGTH && source[i]; ++i) {
        destination[i] = source[i];
    }
    destination[i] = '\0';
}

/* Rejects values that would index a table out of range after loading. */
static bool EntryIsSane(const HighScoreEntry *entry)
{
    if (entry->score < 0) {
        return false;
    }
    if (entry->mode >= MODE_COUNT || entry->difficulty >= DIFFICULTY_COUNT) {
        return false;
    }
    /* The name must be NUL terminated inside its buffer. */
    if (entry->name[PLAYER_NAME_LENGTH - 1] != '\0') {
        return false;
    }
    return true;
}

bool Score_Load(HighScoreTable *table)
{
    char path[STORAGE_PATH_MAX];
    HighScoreFile file;
    FILE *handle;
    size_t read;
    unsigned int i;

    if (!table) {
        return false;
    }
    Score_Clear(table);

    if (!Storage_ResolvePath(HIGHSCORE_FILE, path, sizeof(path))) {
        return false;
    }

    handle = fopen(path, "rb");
    if (!handle) {
        return false;   /* first run: an empty table is correct */
    }

    read = fread(&file, 1, sizeof(file), handle);
    fclose(handle);

    if (read != sizeof(file)) {
        return false;
    }
    if (file.magic != SCORE_FILE_MAGIC || file.version != SCORE_FILE_VERSION) {
        return false;
    }
    if (file.count > HIGHSCORE_COUNT) {
        return false;
    }
    if (file.checksum != ComputeChecksum(file.entries, file.count)) {
        return false;   /* corrupt: fall back to an empty table */
    }

    for (i = 0; i < file.count; ++i) {
        if (!EntryIsSane(&file.entries[i])) {
            Score_Clear(table);
            return false;
        }
        table->entries[i] = file.entries[i];
    }
    table->count = (int)file.count;
    return true;
}

bool Score_Save(const HighScoreTable *table)
{
    char path[STORAGE_PATH_MAX];
    HighScoreFile file;
    FILE *handle;
    size_t written;

    if (!table) {
        return false;
    }
    if (!Storage_ResolvePath(HIGHSCORE_FILE, path, sizeof(path))) {
        return false;
    }

    memset(&file, 0, sizeof(file));
    file.magic = SCORE_FILE_MAGIC;
    file.version = SCORE_FILE_VERSION;
    file.count = (unsigned int)(table->count < 0 ? 0 : table->count);
    if (file.count > HIGHSCORE_COUNT) {
        file.count = HIGHSCORE_COUNT;
    }
    memcpy(file.entries, table->entries, sizeof(file.entries));
    file.checksum = ComputeChecksum(file.entries, file.count);

    handle = fopen(path, "wb");
    if (!handle) {
        return false;
    }
    written = fwrite(&file, 1, sizeof(file), handle);
    fclose(handle);

    return written == sizeof(file);
}

bool Score_Qualifies(const HighScoreTable *table, int score)
{
    if (!table || score <= 0) {
        return false;
    }
    if (table->count < HIGHSCORE_COUNT) {
        return true;
    }
    return score > table->entries[HIGHSCORE_COUNT - 1].score;
}

int Score_Insert(HighScoreTable *table, const char *name, int score,
                 GameMode mode, Difficulty difficulty)
{
    int rank;
    int i;

    if (!table || !Score_Qualifies(table, score)) {
        return -1;
    }

    /* Find the insertion point; ties keep the existing entry ahead. */
    for (rank = 0; rank < table->count; ++rank) {
        if (score > table->entries[rank].score) {
            break;
        }
    }

    for (i = HIGHSCORE_COUNT - 1; i > rank; --i) {
        table->entries[i] = table->entries[i - 1];
    }

    memset(&table->entries[rank], 0, sizeof(table->entries[rank]));
    CopyName(table->entries[rank].name, name);
    table->entries[rank].score = score;
    table->entries[rank].mode = (unsigned char)mode;
    table->entries[rank].difficulty = (unsigned char)difficulty;

    if (table->count < HIGHSCORE_COUNT) {
        table->count++;
    }
    return rank;
}

int Score_Best(const HighScoreTable *table)
{
    if (!table || table->count <= 0) {
        return 0;
    }
    return table->entries[0].score;
}

int Score_BestFor(const HighScoreTable *table, GameMode mode, Difficulty difficulty)
{
    int best = 0;
    int i;

    if (!table) {
        return 0;
    }
    for (i = 0; i < table->count; ++i) {
        if (table->entries[i].mode == (unsigned char)mode &&
            table->entries[i].difficulty == (unsigned char)difficulty &&
            table->entries[i].score > best) {
            best = table->entries[i].score;
        }
    }
    return best;
}
