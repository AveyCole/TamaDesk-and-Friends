#pragma once
typedef struct {
 int checked,added,known,unknown,conflict,errors,stopped;
} ImportStats;
typedef int (*ImportProgress)(const ImportStats *stats);
// Returns the index of the first new model in models.csv or -1.
int import_roms(int force,ImportStats *stats,ImportProgress progress);
