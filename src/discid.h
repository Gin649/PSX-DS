/* A PS1 disc's ID (its serial, such as SLUS-00067), read from the image. */
#ifndef PSXDS_DISCID_H
#define PSXDS_DISCID_H

#include <stdbool.h>

#define GAME_CODE_LEN 16 /* an ID and its terminator */
#define GAME_CODE_NONE "UNKNOWN"

/* The ID of the disc at path (.cue, .bin, .img, .iso, .chd, .pbp, .m3u: the
 * first disc), from the BOOT line of its SYSTEM.CNF ("SLUS_000.67" gives
 * "SLUS-00067"). False (and GAME_CODE_NONE in code) if it can't be read. */
bool discid_read(const char* path, char code[GAME_CODE_LEN]);

/* The region of an ID, as the letter a GBA code ended with (the cheat
 * lists and region flags use them): 'E' USA, 'P' Europe, 'J' Japan, 0. */
char discid_region(const char* code);

/* The 4-letter prefix and the number of an ID such as SLUS-00067, as one
 * string ("SLUS00067"), for matching IDs written without the dash. */
void discid_compact(const char* code, char out[GAME_CODE_LEN]);

#endif
