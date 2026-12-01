/* A game's numbers worth showing on the second screen (money, health,
 * lives...), from stats_data.c (tools/make_stats.py: libretro's cheat lists). */
#ifndef PSXDS_STATS_H
#define PSXDS_STATS_H

#include <stdint.h>

#define STATS_MAX 4

typedef struct {
	char label[8];
	int bytes;     /* 1, 2 or 4 */
	uint32_t addr; /* in PS1 RAM (0 to 0x1FFFFF) */
} Stat;

/* the game's stats (at most STATS_MAX), by disc ID; 0 if none */
int stats_find(const char* gameCode, Stat out[STATS_MAX]);

#endif
