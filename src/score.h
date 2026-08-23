/*
 * score.h - Persistent high score table.
 *
 * The table is stored as a fixed-size record with a magic number, a version
 * and a checksum. Missing or corrupt files fall back to an empty table instead
 * of failing, so a bad save can never stop the game from starting.
 */
#ifndef SCORE_H
#define SCORE_H

#include "config.h"
#include "types.h"

typedef struct {
    char name[PLAYER_NAME_LENGTH];
    int  score;
    unsigned char mode;         /* GameMode                                */
    unsigned char difficulty;   /* Difficulty                              */
    unsigned char reserved[2];  /* keeps the record 4-byte aligned         */
} HighScoreEntry;

typedef struct {
    HighScoreEntry entries[HIGHSCORE_COUNT];
    int count;
} HighScoreTable;

void Score_Clear(HighScoreTable *table);

/* Always leaves table in a usable state. Returns false if defaults were used. */
bool Score_Load(HighScoreTable *table);
bool Score_Save(const HighScoreTable *table);

/* Returns the 0-based rank the score reached, or -1 if it did not qualify. */
int Score_Insert(HighScoreTable *table, const char *name, int score,
                 GameMode mode, Difficulty difficulty);

bool Score_Qualifies(const HighScoreTable *table, int score);
int  Score_Best(const HighScoreTable *table);
int  Score_BestFor(const HighScoreTable *table, GameMode mode, Difficulty difficulty);

#endif /* SCORE_H */
