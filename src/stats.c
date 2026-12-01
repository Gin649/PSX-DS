#include "stats.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const char statsData[];

int stats_find(const char* code, Stat out[STATS_MAX]) {
	size_t len = strlen(code);
	if (!len) return 0;
	for (const char* l = statsData; *l;) {
		const char* end = strchr(l, '\n');
		if (!end) break;
		if ((size_t) (end - l) > len && !strncmp(l, code, len) && l[len] == '|') {
			int n = 0;
			const char* p = l + len + 1;
			while (p < end && n < STATS_MAX) {
				char label[8];
				int bytes;
				unsigned addr, used = 0;
				if (sscanf(p, "%7[^:]:%d:%x%n", label, &bytes, &addr, &used) != 3 || !used) break;
				snprintf(out[n].label, sizeof(out[n].label), "%s", label);
				out[n].bytes = bytes, out[n].addr = addr;
				++n;
				p += used;
				if (*p == ';') ++p;
			}
			return n;
		}
		l = end + 1;
	}
	return 0;
}
