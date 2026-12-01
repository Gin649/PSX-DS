/* make test-discid: discid.c on the images tools/make_test_discs.py makes */
#include "../src/discid.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char** argv) {
	static const struct { const char* file; const char* id; char region; } cases[] = {
		{ "cooked.iso", "SLUS-00892", 'E' }, { "game.cue", "SCES-01234", 'P' },
		{ "Game (Track 1).bin", "SCES-01234", 'P' }, { "multi.m3u", "SCES-01234", 'P' },
		{ "game.chd", "SLPS-01701", 'J' }, { "eboot.pbp", "SCUS-94163", 'E' },
		{ "junk.bin", GAME_CODE_NONE, 0 }, { "missing.cue", GAME_CODE_NONE, 0 },
	};
	int bad = 0;
	for (size_t i = 0; i < sizeof cases / sizeof *cases; ++i) {
		char path[1024], id[GAME_CODE_LEN];
		snprintf(path, sizeof path, "%s/%s", argc > 1 ? argv[1] : ".", cases[i].file);
		discid_read(path, id);
		bool ok = !strcmp(id, cases[i].id) && discid_region(id) == cases[i].region;
		printf("%-4s %-20s %s\n", ok ? "ok" : "FAIL", cases[i].file, id);
		bad += !ok;
	}
	printf("%d failed\n", bad);
	return bad != 0;
}
