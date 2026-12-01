#include "logo.h"
#include "emu.h"
#include "profiles.h"
#ifdef __ANDROID__
#include "android.h"
#endif


#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#pragma GCC diagnostic ignored "-Wunused-function"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBIW_WINDOWS_UTF8 0
#include "stb_image_write.h"
#pragma GCC diagnostic pop

enum { NLAYERS = 5 }; /* bg0-3, obj */
static volatile bool cancelAll;

static void layers(Emu* e, int only) {
	for (int i = 0; i < NLAYERS; ++i) (void)i; (void)only;
}

/* several layers at once (bit i: BG i, bit 4: sprites) */
static void layer_set(Emu* e, unsigned mask) {
	for (int i = 0; i < NLAYERS; ++i) (void)i; (void)mask;
}

bool logo_extract(const char* romPath, const char* gameCode, const char* outPng) {
	const MapProfile* p = profile_find(gameCode);
	if (!p || (!p->logo.wait && !p->logo.steps[0].frames)) return false;
	Emu e;
	if (!emu_open(&e, romPath, NULL, false)) return false;
	/* the profile's patches for this copy only, all or none (another
	 * revision of the ROM is left alone) */
	bool patchOk = true;
	for (int k = 0; k < 2 && p->logo.patch[k].addr; ++k) {
		const RomPatch* r = &p->logo.patch[k];
		for (int i = 0; i < r->len; ++i) patchOk &= emu_read8(&e, r->addr + i) == (r->orig ? r->orig[i] : 0xFF);
	}
	for (int k = 0; k < 2 && patchOk && p->logo.patch[k].addr; ++k) {
		const RomPatch* r = &p->logo.patch[k];
		for (int i = 0; i < r->len; ++i) emu_write8(&e, r->addr + i, r->bytes[i]);
	}

	for (int i = 0; i < 24 && p->logo.steps[i].frames && !cancelAll; ++i) {
		for (int f = 0; f < p->logo.steps[i].frames && !cancelAll; ++f) emu_frame(&e, p->logo.steps[i].keys);
	}
	for (int f = 0; f < p->logo.wait && !cancelAll; ++f) emu_frame(&e, 0);
	if (p->logo.pressStart) {
		for (int f = 0; f < 4; ++f) emu_frame(&e, K_START);
		for (int f = 0; f < p->logo.wait2 && !cancelAll; ++f) emu_frame(&e, 0);
	}
	if (cancelAll) {
		emu_close(&e);
		return false;
	}

	size_t sz = emu_state_size(&e);
	void* st = malloc(sz);
	uint32_t* back = malloc(SCREEN_W * SCREEN_H * 4);
	uint32_t* fg = malloc(SCREEN_W * SCREEN_H * 4);
	uint8_t* opaque = calloc(SCREEN_W * SCREEN_H, 1);
	emu_state_save(&e, st);
	/* Layer switches only take effect when the display registers are
	 * written; loading the state after setting them rewrites the registers
	 * (some titles, e.g. Circle of the Moon JP, never rewrite them). */
	layers(&e, -1); /* backdrop only */
	emu_state_load(&e, st);
	emu_frame(&e, 0);
	memcpy(back, e.fb, SCREEN_W * SCREEN_H * 4);
	if (p->logo.mask) layers(&e, -2); /* a mask cuts the logo out of the whole picture */
	else if (p->logo.layers) layer_set(&e, p->logo.layers); /* a logo over several layers (FFTA: its shadow) */
	else layers(&e, p->logo.layer);
	emu_state_load(&e, st);
	emu_frame(&e, 0);
	memcpy(fg, e.fb, SCREEN_W * SCREEN_H * 4);
	if (!p->logo.mask && p->logo.layers && p->logo.objMaxY > 0 && p->logo.objMaxY < SCREEN_H) {
		/* below objMaxY, the BG layers without the sprites (Summon Night:
		 * its PRESS START BUTTON is a sprite across the sword's hilt) */
		layer_set(&e, p->logo.layers & ~0x10u);
		emu_state_load(&e, st);
		emu_frame(&e, 0);
		memcpy(fg + p->logo.objMaxY * SCREEN_W, e.fb + p->logo.objMaxY * SCREEN_W, (size_t) (SCREEN_H - p->logo.objMaxY) * SCREEN_W * 4);
	}
	if (!p->logo.mask && p->logo.layers && p->logo.lowFrom > 0 && p->logo.lowFrom < SCREEN_H) {
		/* from lowFrom down, only lowLayers (Sonic Pinball Party: its
		 * badge's lowest rows beside the copyright line's) */
		layer_set(&e, p->logo.lowLayers);
		emu_state_load(&e, st);
		emu_frame(&e, 0);
		memcpy(fg + p->logo.lowFrom * SCREEN_W, e.fb + p->logo.lowFrom * SCREEN_W, (size_t) (SCREEN_H - p->logo.lowFrom) * SCREEN_W * 4);
	}
	layers(&e, -2);
	emu_close(&e);
	free(st);

	if (getenv("PSXDS_LOGO_DEBUG")) {
		char dbg[1200];
		snprintf(dbg, sizeof(dbg), "%s.fg.png", outPng);
		stbi_write_png(dbg, SCREEN_W, SCREEN_H, 4, fg, SCREEN_W * 4);
		snprintf(dbg, sizeof(dbg), "%s.back.png", outPng);
		stbi_write_png(dbg, SCREEN_W, SCREEN_H, 4, back, SCREEN_W * 4);
	}
	uint8_t* inMask = NULL;
	if (p->logo.mask) {
		const LogoMask* m = p->logo.mask;
		inMask = calloc(SCREEN_W * SCREEN_H, 1);
		int pos = 0;
		for (int r = 0; r < m->nRuns; ++r) {
			for (int k = 0; k < m->runs[r] && pos < m->w * m->h; ++k, ++pos) {
				int x = m->x + pos % m->w, y = m->y + pos / m->w;
				if ((r & 1) && x < SCREEN_W && y < SCREEN_H) inMask[y * SCREEN_W + x] = 1;
			}
		}
		for (int i = 0; i < m->nPatch; ++i) {
			int at = m->patchAt[i];
			if (at >= SCREEN_W * SCREEN_H) continue;
			uint32_t c = m->patchRgb[i];
			inMask[at] = 1;
			fg[at] = 0xFF000000u | (c & 0xFF) << 16 | (c & 0xFF00) | (c >> 16 & 0xFF);
		}
	}
	/* opaque mask and bounding box above maxY */
	int x0 = SCREEN_W, y0 = SCREEN_H, x1 = -1, y1 = -1, count = 0;
	int maxY = p->logo.maxY ? p->logo.maxY : SCREEN_H;
	int maxX = p->logo.maxX ? p->logo.maxX : SCREEN_W;
	for (int y = p->logo.minY; y < maxY; ++y) {
		for (int x = p->logo.minX; x < maxX; ++x) {
			uint32_t c = fg[y * SCREEN_W + x];
			bool clear = inMask ? !inMask[y * SCREEN_W + x] : c == back[y * SCREEN_W + x];
			if (p->logo.blackIsClear && (c & 0xFF) < 24 && ((c >> 8) & 0xFF) < 24 && ((c >> 16) & 0xFF) < 24) clear = true;
			if (!clear) opaque[y * SCREEN_W + x] = 1;
		}
	}
	if (p->logo.lightEdgeClear) {
		/* the layer's light background (Pokemon Pinball's white, striped):
		 * light grey to white pixels reached from the picture's edges
		 * through others like them, not the logo's own white inside it */
		int* stack = malloc(sizeof(int) * SCREEN_W * SCREEN_H);
		uint8_t* seen = calloc(SCREEN_W * SCREEN_H, 1);
		int n = 0;
		for (int y = 0; y < maxY; ++y) {
			for (int x = 0; x < SCREEN_W; ++x) {
				if (x == 0 || y == 0 || x == SCREEN_W - 1 || y == maxY - 1) stack[n++] = y * SCREEN_W + x, seen[y * SCREEN_W + x] = 1;
			}
		}
		while (n) {
			int i = stack[--n], x = i % SCREEN_W, y = i / SCREEN_W;
			uint32_t c = fg[i];
			int r = c & 0xFF, g = (c >> 8) & 0xFF, b = (c >> 16) & 0xFF;
			int hi = r > g ? (r > b ? r : b) : (g > b ? g : b), lo = r < g ? (r < b ? r : b) : (g < b ? g : b);
			if (opaque[i] && !(lo >= 190 && hi - lo <= 40)) continue;
			opaque[i] = 0;
			const int nb[4] = { x > 0 ? i - 1 : -1, x < SCREEN_W - 1 ? i + 1 : -1, y > 0 ? i - SCREEN_W : -1, y < maxY - 1 ? i + SCREEN_W : -1 };
			for (int k = 0; k < 4; ++k) {
				if (nb[k] >= 0 && !seen[nb[k]]) seen[nb[k]] = 1, stack[n++] = nb[k];
			}
		}
		free(stack);
		free(seen);
		/* and its white outline back: two pixels around what's left */
		for (int pass = 0; pass < 2; ++pass) {
			memcpy(back, opaque, SCREEN_W * SCREEN_H); /* (back's done with: a scratch copy) */
			const uint8_t* was = (const uint8_t*) back;
			for (int y = 0; y < maxY; ++y) {
				for (int x = 0; x < SCREEN_W; ++x) {
					int i = y * SCREEN_W + x;
					if (was[i]) continue;
					if ((x > 0 && was[i - 1]) || (x < SCREEN_W - 1 && was[i + 1]) || (y > 0 && was[i - SCREEN_W]) || (y < maxY - 1 && was[i + SCREEN_W])) opaque[i] = 1;
				}
			}
		}
	}
	if (p->logo.edgeClear[0]) {
		int* stack = malloc(sizeof(int) * SCREEN_W * SCREEN_H);
		uint8_t* seen = calloc(SCREEN_W * SCREEN_H, 1);
		int n = 0;
		/* (from outside the logo, and from the picture's edges: a layer
		 * that fills the screen with the background, Battle Network
		 * Rockman EXE's blue) */
		for (int i = 0; stack && seen && i < SCREEN_W * maxY; ++i) {
			int x = i % SCREEN_W, y = i / SCREEN_W;
			if (!opaque[i] || x == 0 || x == SCREEN_W - 1 || y == 0 || y == maxY - 1) stack[n++] = i, seen[i] = 1;
		}
		while (stack && seen && n) {
			int i = stack[--n], x = i % SCREEN_W, y = i / SCREEN_W;
			if (opaque[i]) {
				uint32_t c = fg[i];
				int r = c & 0xFF, g = (c >> 8) & 0xFF, b = (c >> 16) & 0xFF;
				bool clearIt = false;
				for (int k = 0; k < 4 && p->logo.edgeClear[k] && !clearIt; ++k) {
					uint32_t e = p->logo.edgeClear[k];
					clearIt = abs(r - (int) (e >> 16 & 0xFF)) + abs(g - (int) (e >> 8 & 0xFF)) + abs(b - (int) (e & 0xFF)) < 20;
				}
				if (!clearIt) continue;
				opaque[i] = 0;
			}
			const int nb[4] = { x > 0 ? i - 1 : -1, x < SCREEN_W - 1 ? i + 1 : -1, y > 0 ? i - SCREEN_W : -1, y < maxY - 1 ? i + SCREEN_W : -1 };
			for (int k = 0; k < 4; ++k) {
				if (nb[k] >= 0 && !seen[nb[k]]) seen[nb[k]] = 1, stack[n++] = nb[k];
			}
		}
		free(stack);
		free(seen);
		/* (and what's left alone: at most one opaque neighbour) */
		memcpy(back, opaque, SCREEN_W * SCREEN_H); /* (back's done with: a scratch copy) */
		const uint8_t* was = (const uint8_t*) back;
		for (int y = 0; y < maxY; ++y) {
			for (int x = 0; x < SCREEN_W; ++x) {
				int i = y * SCREEN_W + x;
				if (!was[i]) continue;
				int nb = (x > 0 && was[i - 1]) + (x < SCREEN_W - 1 && was[i + 1]) + (y > 0 && was[i - SCREEN_W]) + (y < maxY - 1 && was[i + SCREEN_W]);
				if (nb <= 1) opaque[i] = 0;
			}
		}
		/* (and specks: pieces under 16 pixels, 8-connected) */
		int* q = malloc(sizeof(int) * SCREEN_W * SCREEN_H);
		uint8_t* done = calloc(SCREEN_W * SCREEN_H, 1);
		for (int s0 = 0; q && done && s0 < SCREEN_W * maxY; ++s0) {
			if (!opaque[s0] || done[s0]) continue;
			int head = 0, tail = 0;
			q[tail++] = s0;
			done[s0] = 1;
			while (head < tail) {
				int i = q[head++], x = i % SCREEN_W, y = i / SCREEN_W;
				for (int dy = -1; dy <= 1; ++dy) {
					for (int dx = -1; dx <= 1; ++dx) {
						int nx = x + dx, ny = y + dy, j = ny * SCREEN_W + nx;
						if (nx < 0 || nx >= SCREEN_W || ny < 0 || ny >= maxY || !opaque[j] || done[j]) continue;
						done[j] = 1;
						q[tail++] = j;
					}
				}
			}
			if (tail < 16) {
				for (int k = 0; k < tail; ++k) opaque[q[k]] = 0;
			}
		}
		free(q);
		free(done);
	}
	if (p->logo.shadow[0] && p->logo.shadowReach > 0) {
		/* (logo.shadow: row by row, each shadow pixel kept or not) */
		int reach = p->logo.shadowReach;
		uint8_t* shade = calloc(SCREEN_W * SCREEN_H, 1); /* 1 shadow, 2 shadow kept */
		for (int i = 0; shade && i < SCREEN_W * maxY; ++i) {
			if (!opaque[i]) continue;
			uint32_t c = fg[i];
			int r = c & 0xFF, g = (c >> 8) & 0xFF, b = (c >> 16) & 0xFF;
			for (int k = 0; k < 2 && p->logo.shadow[k]; ++k) {
				uint32_t e = p->logo.shadow[k];
				if (abs(r - (int) (e >> 16 & 0xFF)) + abs(g - (int) (e >> 8 & 0xFF)) + abs(b - (int) (e & 0xFF)) < 12) shade[i] = 1;
			}
		}
		for (int y = 0; shade && y < maxY; ++y) {
			for (int x = 0; x < SCREEN_W; ++x) {
				int i = y * SCREEN_W + x;
				if (shade[i] != 1) continue;
				bool keep = false;
				for (int dy = 1; dy <= reach && !keep; ++dy) {
					for (int dx = 0; dx <= reach && !keep; ++dx) {
						int X = x - dx, Y = y - dy, j = Y * SCREEN_W + X;
						if (X >= 0 && Y >= 0 && opaque[j] && shade[j] != 1) keep = true;
					}
				}
				if (keep) shade[i] = 2;
				else opaque[i] = 0;
			}
		}
		free(shade);
	}
	for (int y = 0; y < maxY; ++y) {
		for (int x = 0; x < SCREEN_W; ++x) {
			if (!opaque[y * SCREEN_W + x]) continue;
			++count;
			if (x < x0) x0 = x;
			if (x > x1) x1 = x;
			if (y < y0) y0 = y;
			if (y > y1) y1 = y;
		}
	}
	bool ok = false;
	if (count >= 400) {
		int w = x1 - x0 + 1, h = y1 - y0 + 1;
		uint8_t* rgba = malloc((size_t) w * h * 4);
		for (int y = 0; y < h; ++y) {
			for (int x = 0; x < w; ++x) {
				int i = (y0 + y) * SCREEN_W + x0 + x;
				uint32_t c = fg[i];
				uint8_t* o = &rgba[(y * w + x) * 4];
				o[0] = c & 0xFF;
				o[1] = (c >> 8) & 0xFF;
				o[2] = (c >> 16) & 0xFF;
				o[3] = opaque[i] ? 255 : 0;
			}
		}
		char tmp[1100];
		snprintf(tmp, sizeof(tmp), "%s.tmp", outPng);
		ok = stbi_write_png(tmp, w, h, 4, rgba, w * 4) && rename(tmp, outPng) == 0;
		free(rgba);
		fprintf(stderr, "logo: %s %dx%d -> %s\n", gameCode, w, h, ok ? outPng : "write failed");
	} else {
		fprintf(stderr, "logo: %s not found on the title screen (%d px)\n", gameCode, count);
	}
	free(back);
	free(fg);
	free(opaque);
	free(inMask);
	return ok;
}

/* ------------------------------------------------------------ queue */

typedef struct Job {
	char rom[1024], code[GAME_CODE_LEN], out[1024];
	bool urgent; /* runs while the queue's paused: the game being started or played */
	struct Job* next;
} Job;

static pthread_mutex_t qlock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t qcond = PTHREAD_COND_INITIALIZER;
static Job* queue;
static bool running, stopping;
static pthread_t thread;
static volatile uint32_t generation;
static int pending, finished; /* jobs queued or running / done since the queue last went idle */
static bool paused; /* a game's playing: only urgent jobs run */
static char current[GAME_CODE_LEN]; /* the code of the job running, "" if none */

static bool exists(const char* p) {
	struct stat st;
	return stat(p, &st) == 0;
}

static void do_job(Job* j) {
	if (!exists(j->out)) {
		logo_extract(j->rom, j->code, j->out);
	}
	free(j);
	__atomic_add_fetch(&generation, 1, __ATOMIC_SEQ_CST);
}

static void* worker(void* arg) {
	(void) arg;
	/* background work: let the game (and its audio) have the CPU first */
#ifndef __wasi__
	setpriority(PRIO_PROCESS, (id_t) syscall(SYS_gettid), 19);
#endif
#ifdef __ANDROID__
	android_pin_worker_thread("logo extraction");
#endif
	pthread_mutex_lock(&qlock);
	while (!stopping) {
		/* the first job, or while paused the first urgent one */
		Job** at = &queue;
		while (*at && paused && !(*at)->urgent) at = &(*at)->next;
		Job* j = *at;
		if (!j) {
			pthread_cond_wait(&qcond, &qlock);
			continue;
		}
		*at = j->next;
		snprintf(current, sizeof(current), "%s", j->code);
		pthread_mutex_unlock(&qlock);
		do_job(j);
		pthread_mutex_lock(&qlock);
		current[0] = 0;
		--pending;
		++finished;
		pthread_cond_broadcast(&qcond);
	}
	pthread_mutex_unlock(&qlock);
	return NULL;
}

/* Outputs already tried this run. A job that couldn't make its file (the
 * logo not found on the title screen, or the folder not writable) isn't
 * queued again until the next start: each finished job makes the game list
 * reload its logos, which asked for the missing one again, so one failure
 * looped for ever (and "Preparing games" counted up without end). */
static char (*tried)[1024];
static int nTried, capTried;

static bool tried_before(const char* out) {
	for (int i = 0; i < nTried; ++i) {
		if (!strcmp(tried[i], out)) return true;
	}
	if (nTried == capTried) {
		int cap = capTried ? capTried * 2 : 32;
		char (*t)[1024] = realloc(tried, sizeof(*tried) * cap);
		if (!t) return false;
		tried = t;
		capTried = cap;
	}
	snprintf(tried[nTried++], sizeof(*tried), "%s", out);
	return false;
}

static void enqueue(const char* romPath, const char* gameCode, const char* outPng) {
	pthread_mutex_lock(&qlock);
	for (Job* j = queue; j; j = j->next) {
		if (!strcmp(j->out, outPng)) {
			pthread_mutex_unlock(&qlock);
			return;
		}
	}
	if (tried_before(outPng)) {
		pthread_mutex_unlock(&qlock);
		return;
	}
	Job* j = calloc(1, sizeof(*j));
	snprintf(j->rom, sizeof(j->rom), "%s", romPath);
	snprintf(j->code, sizeof(j->code), "%s", gameCode);
	snprintf(j->out, sizeof(j->out), "%s", outPng);
	j->urgent = paused; /* (asked for by the game being played: its own logo) */
	if (!pending) finished = 0;
	++pending;
	Job** tail = &queue;
	if (j->urgent) {
		while (*tail && (*tail)->urgent) tail = &(*tail)->next; /* (after the other urgent ones) */
		j->next = *tail;
	} else {
		while (*tail) tail = &(*tail)->next;
	}
	*tail = j;
	/* (PSXDS_SYNC=1, regression tests: inline too, like the web build) */
	if (!running && !(getenv("PSXDS_SYNC") && atoi(getenv("PSXDS_SYNC")))) running = pthread_create(&thread, NULL, worker, NULL) == 0;
	if (!running) {
		/* no threads (the web build), or PSXDS_SYNC: the work now */
#ifdef __wasi__
		/* (the web build: only a game's own logo, asked for while it's
		 * played; the rest one a frame, logo_step, so the game list shows
		 * at once and the logos fill in, as a thread's would) */
		if (!j->urgent) {
			pthread_mutex_unlock(&qlock);
			return;
		}
		for (Job** at = &queue; *at;) {
			Job* q = *at;
			if (!q->urgent) {
				at = &q->next;
				continue;
			}
			*at = q->next;
			do_job(q);
			--pending;
			++finished;
		}
#else
		while (queue) {
			Job* q = queue;
			queue = q->next;
			do_job(q);
			--pending;
			++finished;
		}
#endif
		pthread_mutex_unlock(&qlock);
		return;
	}
	pthread_cond_signal(&qcond);
	pthread_mutex_unlock(&qlock);
}

/* The web build (no threads): the next job, as the worker would take it (while
 * a game's played, only urgent ones), once a frame: the game list and the
 * game call it before each frame they draw. Elsewhere a thread does them. */
#ifdef __wasi__
void logo_step(void) {
	pthread_mutex_lock(&qlock);
	Job** at = &queue;
	while (*at && paused && !(*at)->urgent) at = &(*at)->next;
	Job* j = *at;
	if (j) {
		*at = j->next;
		snprintf(current, sizeof(current), "%s", j->code);
		pthread_mutex_unlock(&qlock);
		do_job(j);
		pthread_mutex_lock(&qlock);
		current[0] = 0;
		--pending;
		++finished;
	}
	pthread_mutex_unlock(&qlock);
}
#endif

void logo_request(const char* romPath, const char* gameCode, const char* outPng) {
	if (exists(outPng)) return;
	const MapProfile* p = profile_find(gameCode);
	if (!p || (!p->logo.wait && !p->logo.steps[0].frames)) return;
	enqueue(romPath, gameCode, outPng);
}

void logo_front(const char* gameCode, bool urgent) {
	pthread_mutex_lock(&qlock);
	Job *mine = NULL, **mineTail = &mine;
	for (Job** at = &queue; *at;) {
		Job* j = *at;
		if (!strcmp(j->code, gameCode)) {
			*at = j->next;
			j->next = NULL;
			j->urgent |= urgent;
			*mineTail = j, mineTail = &j->next;
		} else {
			at = &j->next;
		}
	}
	if (mine) {
		*mineTail = queue;
		queue = mine;
		pthread_cond_signal(&qcond);
	}
	pthread_mutex_unlock(&qlock);
}

bool logo_busy(const char* gameCode) {
	pthread_mutex_lock(&qlock);
	bool busy = (gameCode && !strcmp(current, gameCode)) || (!gameCode && current[0]);
	for (Job* j = queue; j && gameCode && !busy; j = j->next) busy = !strcmp(j->code, gameCode);
	pthread_mutex_unlock(&qlock);
	return busy;
}

void logo_pause(bool on) {
	pthread_mutex_lock(&qlock);
	paused = on;
	pthread_cond_signal(&qcond);
	pthread_mutex_unlock(&qlock);
}

void logo_progress(int* done, int* total) {
	pthread_mutex_lock(&qlock);
	*done = finished;
	*total = finished + pending;
	pthread_mutex_unlock(&qlock);
}

uint32_t logo_generation(void) {
	return __atomic_load_n(&generation, __ATOMIC_SEQ_CST);
}

void logo_shutdown(void) {
	cancelAll = true;
	pthread_mutex_lock(&qlock);
	stopping = true;
	while (queue) {
		Job* j = queue;
		queue = j->next;
		free(j);
	}
	pending = 0;
	pthread_cond_signal(&qcond);
	pthread_mutex_unlock(&qlock);
	if (running) pthread_join(thread, NULL);
	running = false;
}
