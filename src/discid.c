/* A PS1 disc's ID: the file named on the BOOT line of SYSTEM.CNF, in the
 * disc's ISO 9660 file system (what SwanStation and other emulators call the
 * game's serial or code). Images: raw (2352-byte sectors) or cooked (2048 or
 * 2336), a .cue's first data file, a CHD (libchdr, the same library
 * SwanStation reads it with), a PSP eboot (.pbp: the DISC_ID of its
 * PARAM.SFO) and an .m3u (its first disc). */
#include "discid.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#ifndef PSXDS_NO_CHD
#include <libchdr/chd.h>
#include <streams/file_stream.h>

/* SwanStation's libchdr reads files through libretro's file streams; outside
 * the core, these are stdio (hidden: the core's own copies stay its own). */
#define HIDDEN __attribute__((visibility("hidden")))
struct RFILE {
	FILE* f;
};

HIDDEN RFILE* filestream_open(const char* path, unsigned mode, unsigned hints) {
	(void) mode, (void) hints;
	FILE* f = fopen(path, "rb");
	if (!f) return NULL;
	RFILE* r = malloc(sizeof *r);
	if (!r) {
		fclose(f);
		return NULL;
	}
	r->f = f;
	return r;
}

HIDDEN int64_t filestream_seek(RFILE* s, int64_t offset, int whence) {
	return fseeko(s->f, (off_t) offset, whence == 2 ? SEEK_END : whence == 1 ? SEEK_CUR : SEEK_SET) ? -1 : 0;
}

HIDDEN int64_t filestream_read(RFILE* s, void* data, int64_t len) { return (int64_t) fread(data, 1, (size_t) len, s->f); }

HIDDEN int64_t filestream_tell(RFILE* s) { return (int64_t) ftello(s->f); }

HIDDEN int filestream_close(RFILE* s) {
	int r = fclose(s->f);
	free(s);
	return r;
}
#endif

typedef struct {
	FILE* f;            /* a plain image, or */
#ifndef PSXDS_NO_CHD
	chd_file* chd;      /* a CHD */
	uint8_t* hunk;
	uint32_t hunkBytes, unitBytes, hunkNo;
#endif
	long sectorSize;    /* plain images: bytes a sector */
	int dataOff;        /* where a sector's 2048 bytes of data start */
} Disc;

static const char* ext_of(const char* path) {
	const char* dot = strrchr(path, '.');
	const char* slash = strrchr(path, '/');
	return dot && (!slash || dot > slash) ? dot + 1 : "";
}

/* path's folder and name joined (name as written in a .cue or .m3u) */
static void sibling(const char* path, const char* name, char* out, size_t n) {
	if (name[0] == '/') {
		snprintf(out, n, "%s", name);
		return;
	}
	const char* slash = strrchr(path, '/');
	int dir = slash ? (int) (slash - path + 1) : 0;
	snprintf(out, n, "%.*s%s", dir, path, name);
	for (char* p = out + dir; *p; ++p) if (*p == '\\') *p = '/';
}

/* the raw unit of sector lba (at least 2352 bytes into buf) */
static bool read_unit(Disc* d, uint32_t lba, uint8_t* buf) {
#ifndef PSXDS_NO_CHD
	if (d->chd) {
		uint64_t off = (uint64_t) lba * d->unitBytes;
		uint32_t h = (uint32_t) (off / d->hunkBytes), in = (uint32_t) (off % d->hunkBytes);
		if (h != d->hunkNo) {
			if (chd_read(d->chd, h, d->hunk) != CHDERR_NONE) return false;
			d->hunkNo = h;
		}
		if (in + 2352 > d->hunkBytes) return false;
		memcpy(buf, d->hunk + in, 2352);
		return true;
	}
#endif
	memset(buf, 0, 2352);
	if (fseek(d->f, (long) lba * d->sectorSize, SEEK_SET) != 0) return false;
	return fread(buf, 1, (size_t) d->sectorSize, d->f) >= 2048;
}

static bool read_sector(Disc* d, uint32_t lba, uint8_t out[2048]) {
	uint8_t u[2352];
	if (!read_unit(d, lba, u)) return false;
	memcpy(out, u + d->dataOff, 2048);
	return true;
}

/* finds the volume descriptor (sector 16) to learn the sector layout */
static bool find_layout(Disc* d) {
	static const long sizes[] = { 2352, 2048, 2336 };
	static const int offs[] = { 24, 16, 0, 8 };
	int nSizes = 3;
#ifndef PSXDS_NO_CHD
	if (d->chd) nSizes = 1; /* (units: the sector size doesn't apply) */
#endif
	for (int s = 0; s < nSizes; ++s) {
		d->sectorSize = sizes[s];
		uint8_t u[2352];
		if (!read_unit(d, 16, u)) continue;
		for (int o = 0; o < 4; ++o) {
			if (offs[o] + 6 <= (int) sizeof u && !memcmp(u + offs[o], "\x01" "CD001", 6)) {
				d->dataOff = offs[o];
				return true;
			}
		}
	}
	return false;
}

static uint32_t le32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t) p[3] << 24; }

/* the root directory's entry called name ("SYSTEM.CNF"): its first sector and size */
static bool find_file(Disc* d, const char* name, uint32_t* lba, uint32_t* size) {
	uint8_t s[2048];
	if (!read_sector(d, 16, s)) return false;
	uint32_t dir = le32(s + 156 + 2), dirSize = le32(s + 156 + 10);
	if (dirSize > 64 * 2048) dirSize = 64 * 2048;
	size_t len = strlen(name);
	for (uint32_t i = 0; i * 2048 < dirSize; ++i) {
		if (!read_sector(d, dir + i, s)) return false;
		for (int o = 0; o < 2048 - 33;) {
			int rl = s[o];
			if (!rl) break; /* (the rest of this sector is empty) */
			int nl = s[o + 32];
			if (o + 33 + nl > 2048) break;
			const char* n = (const char*) s + o + 33;
			if (nl >= (int) len && !strncasecmp(n, name, len) && (nl == (int) len || n[len] == ';')) {
				*lba = le32(s + o + 2);
				*size = le32(s + o + 10);
				return true;
			}
			o += rl;
		}
	}
	return false;
}

/* "cdrom:\SLUS_000.67;1" as "SLUS-00067" (or the name, upper case, if it isn't shaped like an ID) */
static bool code_from_boot(const char* boot, char code[GAME_CODE_LEN]) {
	const char* b = boot;
	for (const char* p = boot; *p; ++p) if (*p == '\\' || *p == ':' || *p == '/') b = p + 1;
	char name[GAME_CODE_LEN];
	int n = 0;
	for (const char* p = b; *p && *p != ';' && !isspace((unsigned char) *p) && n < GAME_CODE_LEN - 1; ++p) name[n++] = (char) toupper((unsigned char) *p);
	name[n] = 0;
	if (!n) return false;
	char letters[8], digits[8];
	int nl = 0, nd = 0;
	for (int i = 0; i < n; ++i) {
		if (isalpha((unsigned char) name[i]) && !nd && nl < 7) letters[nl++] = name[i];
		else if (isdigit((unsigned char) name[i]) && nd < 7) digits[nd++] = name[i];
	}
	letters[nl] = digits[nd] = 0;
	if (nl == 4 && nd >= 3) snprintf(code, GAME_CODE_LEN, "%s-%s", letters, digits);
	else snprintf(code, GAME_CODE_LEN, "%s", name);
	return true;
}

static bool code_from_disc(Disc* d, char code[GAME_CODE_LEN]) {
	if (!find_layout(d)) return false;
	uint32_t lba, size;
	if (!find_file(d, "SYSTEM.CNF", &lba, &size)) {
		if (find_file(d, "PSX.EXE", &lba, &size)) {
			snprintf(code, GAME_CODE_LEN, "PSX.EXE");
			return true;
		}
		return false;
	}
	uint8_t s[2049];
	if (!read_sector(d, lba, s)) return false;
	s[size < 2048 ? size : 2048] = 0;
	for (char* line = (char*) s; line && *line;) {
		char* next = strpbrk(line, "\r\n");
		if (next) *next++ = 0;
		while (isspace((unsigned char) *line)) ++line;
		if (!strncasecmp(line, "BOOT", 4)) {
			char* eq = strchr(line, '=');
			if (eq) return code_from_boot(eq + 1, code);
		}
		line = next;
	}
	return false;
}

static bool read_plain(const char* path, char code[GAME_CODE_LEN]) {
	Disc d = { 0 };
	d.f = fopen(path, "rb");
	if (!d.f) return false;
	bool ok = code_from_disc(&d, code);
	fclose(d.f);
	return ok;
}

#ifndef PSXDS_NO_CHD
static bool read_chd(const char* path, char code[GAME_CODE_LEN]) {
	Disc d = { 0 };
	if (chd_open(path, CHD_OPEN_READ, NULL, &d.chd) != CHDERR_NONE) return false;
	const chd_header* h = chd_get_header(d.chd);
	bool ok = false;
	if (h && h->hunkbytes && h->unitbytes >= 2352) {
		d.hunkBytes = h->hunkbytes, d.unitBytes = h->unitbytes, d.hunkNo = UINT32_MAX;
		d.hunk = malloc(d.hunkBytes);
		ok = d.hunk && code_from_disc(&d, code);
		free(d.hunk);
	}
	chd_close(d.chd);
	return ok;
}
#endif

/* a .cue's first file */
static bool read_cue(const char* path, char code[GAME_CODE_LEN]) {
	FILE* f = fopen(path, "r");
	if (!f) return false;
	char line[1200], file[1024] = "";
	while (!file[0] && fgets(line, sizeof line, f)) {
		char* p = line;
		while (isspace((unsigned char) *p)) ++p;
		if (strncasecmp(p, "FILE", 4)) continue;
		p += 4;
		while (isspace((unsigned char) *p)) ++p;
		char* end;
		if (*p == '"') end = strchr(++p, '"');
		else end = p + strcspn(p, " \t\r\n");
		if (end) *end = 0;
		sibling(path, p, file, sizeof file);
	}
	fclose(f);
	return file[0] && read_plain(file, code);
}

/* a .m3u's first disc */
static bool read_m3u(const char* path, char code[GAME_CODE_LEN], int depth) {
	FILE* f = fopen(path, "r");
	if (!f) return false;
	char line[1024], disc[1100] = "";
	while (!disc[0] && fgets(line, sizeof line, f)) {
		line[strcspn(line, "\r\n")] = 0;
		char* p = line;
		while (isspace((unsigned char) *p)) ++p;
		if (*p && *p != '#') sibling(path, p, disc, sizeof disc);
	}
	fclose(f);
	if (!disc[0] || depth > 2) return false;
	if (!strcasecmp(ext_of(disc), "m3u")) return read_m3u(disc, code, depth + 1);
	return discid_read(disc, code);
}

/* a PSP eboot: PARAM.SFO's DISC_ID ("SLUS00067") */
static bool read_pbp(const char* path, char code[GAME_CODE_LEN]) {
	FILE* f = fopen(path, "rb");
	if (!f) return false;
	uint8_t h[40], sfo[4096];
	bool ok = false;
	size_t n = 0;
	if (fread(h, 1, sizeof h, f) == sizeof h && !memcmp(h, "\0PBP", 4)) {
		uint32_t at = le32(h + 8), end = le32(h + 12);
		size_t len = end > at && end - at < sizeof sfo ? end - at : sizeof sfo;
		if (fseek(f, (long) at, SEEK_SET) == 0) n = fread(sfo, 1, len, f);
	}
	fclose(f);
	if (n < 20 || memcmp(sfo, "\0PSF", 4)) return false;
	uint32_t keys = le32(sfo + 8), data = le32(sfo + 12), count = le32(sfo + 16);
	for (uint32_t i = 0; i < count && 20 + i * 16 + 16 <= n; ++i) {
		const uint8_t* e = sfo + 20 + i * 16;
		uint32_t k = keys + (e[0] | e[1] << 8), dl = le32(e + 4), d = data + le32(e + 12);
		if (k + 8 > n || d + dl > n || memcmp(sfo + k, "DISC_ID", 8)) continue;
		char id[GAME_CODE_LEN] = "";
		snprintf(id, sizeof id, "%.*s", (int) (dl < sizeof id - 1 ? dl : sizeof id - 1), (const char*) sfo + d);
		if (strlen(id) == 9) snprintf(code, GAME_CODE_LEN, "%.4s-%s", id, id + 4);
		else snprintf(code, GAME_CODE_LEN, "%s", id);
		ok = id[0] != 0;
		break;
	}
	return ok;
}

struct DiscReader {
	Disc d;
};

DiscReader* disc_open(const char* path) {
	DiscReader* r = calloc(1, sizeof(*r));
	if (!r) return NULL;
#ifndef PSXDS_NO_CHD
	if (!strcasecmp(ext_of(path), "chd")) {
		const chd_header* h;
		if (chd_open(path, CHD_OPEN_READ, NULL, &r->d.chd) == CHDERR_NONE && (h = chd_get_header(r->d.chd)) && h->hunkbytes && h->unitbytes >= 2352) {
			r->d.hunkBytes = h->hunkbytes, r->d.unitBytes = h->unitbytes, r->d.hunkNo = UINT32_MAX;
			r->d.hunk = malloc(r->d.hunkBytes);
			if (r->d.hunk && find_layout(&r->d)) return r;
		}
		disc_close(r);
		return NULL;
	}
#endif
	r->d.f = fopen(path, "rb");
	if (r->d.f && find_layout(&r->d)) return r;
	disc_close(r);
	return NULL;
}

bool disc_read(DiscReader* r, unsigned lba, unsigned char out[2048]) {
	return r && read_sector(&r->d, lba, out);
}

void disc_close(DiscReader* r) {
	if (!r) return;
	if (r->d.f) fclose(r->d.f);
#ifndef PSXDS_NO_CHD
	if (r->d.chd) chd_close(r->d.chd);
	free(r->d.hunk);
#endif
	free(r);
}

bool discid_read(const char* path, char code[GAME_CODE_LEN]) {
	const char* e = ext_of(path);
	bool ok;
	if (!strcasecmp(e, "cue")) ok = read_cue(path, code);
	else if (!strcasecmp(e, "m3u")) ok = read_m3u(path, code, 0);
	else if (!strcasecmp(e, "pbp")) ok = read_pbp(path, code);
#ifndef PSXDS_NO_CHD
	else if (!strcasecmp(e, "chd")) ok = read_chd(path, code);
#endif
	else ok = read_plain(path, code);
	if (!ok) snprintf(code, GAME_CODE_LEN, "%s", GAME_CODE_NONE);
	return ok;
}

char discid_region(const char* code) {
	if (!code || strlen(code) < 6 || code[4] != '-') return 0; /* (not an ID: UNKNOWN, PSX.EXE) */
	switch (code[2]) {
	case 'U': return 'E';
	case 'E': return 'P';
	case 'P': case 'K': return 'J'; /* (K: Korea, shown as Japan's) */
	default: return 0;
	}
}

void discid_compact(const char* code, char out[GAME_CODE_LEN]) {
	int n = 0;
	for (const char* p = code; *p && n < GAME_CODE_LEN - 1; ++p) if (*p != '-' && *p != '_' && *p != '.') out[n++] = (char) toupper((unsigned char) *p);
	out[n] = 0;
}
