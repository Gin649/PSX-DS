# PSX-DS build
#
#   scripts/setup-host.sh     first time: fetches and builds SwanStation and SDL2 into deps/, then builds
#   make / make tools         host build (build/host/psx-ds, build/host/harness)
#   (the Android build is scripts/build-android.sh, on GitHub Actions)
#
# ZLIB       how to link zlib (default -lz; ZLIB_INC its include flags)
# SDL_PREFIX an SDL2 install prefix (include/SDL2, lib/libSDL2.so)

CROSS      ?=
CC         := $(CROSS)gcc
SDL_PREFIX ?= deps/sdl-host
OUT        ?= build/$(if $(CROSS),$(patsubst %-,%,$(CROSS)),host)

VERSION    := $(shell cat VERSION 2>/dev/null || echo dev)
# SIDE=name: a side build, installed beside the main one to try a branch's
# work (PSXDS_SIDE): its version is VERSION+name, with no updates
# SIDE_CODES: the game codes its game list shows (space-separated; the
# others aren't listed: only the game being worked on and its releases)
SIDE       ?=
SIDE_CODES ?=
ifneq ($(SIDE),)
VERSION    := $(VERSION)+$(SIDE)
SIDE_DEF   := -DPSXDS_SIDE='"$(SIDE)"'
ifneq ($(SIDE_CODES),)
SIDE_DEF   += -DPSXDS_SIDE_CODES='"$(SIDE_CODES)"'
endif
endif
OPTFLAGS   ?= -O2 -g

override CFLAGS := $(OPTFLAGS) -std=gnu11 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers \
              -DPSXDS_VERSION='"$(VERSION)"' $(SIDE_DEF) -I$(SDL_PREFIX)/include/SDL2 $(ZLIB_INC) -D_REENTRANT
LDFLAGS    += -L$(SDL_PREFIX)/lib -Wl,-rpath-link,$(SDL_PREFIX)/lib
# the PlayStation core (SwanStation) is loaded at run time (emu.c), not linked
ZLIB       ?= -lz
LIBS       := -lSDL2 $(ZLIB) -ldl -lpthread -lm

CORE_SRC   := src/emu.c src/discid.c src/patch.c src/mapcap.c src/profiles.c src/logo_masks.c
# CHD images (disc IDs, discid.c): SwanStation's libchdr (BSD), built with CMake
CHDR_DIR   := deps/swanstation/dep/libchdr
CHDR_OUT   := $(OUT)/chdr
CHDR_LIBS  := $(CHDR_OUT)/libchdr-static.a $(CHDR_OUT)/deps/lzma-25.01/libchdr-lzma.a \
              $(CHDR_OUT)/deps/zstd-1.5.7/libzstd.a $(CHDR_OUT)/deps/miniz-3.1.1/libminiz.a
CHDR_INC   := -I$(CHDR_DIR)/include -Ideps/swanstation/dep/libretro-common/include
# RetroAchievements: rcheevos (MIT), vendored in third_party/rcheevos
RC_DIR     := third_party/rcheevos
RC_SRC     := $(wildcard $(RC_DIR)/src/*.c $(RC_DIR)/src/rapi/*.c $(RC_DIR)/src/rcheevos/*.c $(RC_DIR)/src/rhash/*.c)
RC_OBJ     := $(patsubst $(RC_DIR)/src/%.c,$(OUT)/rcheevos/%.o,$(RC_SRC))
# WebP logos: libwebp's decoder (BSD), vendored in third_party/libwebp
WEBP_DIR   := third_party/libwebp
WEBP_SRC   := $(wildcard $(WEBP_DIR)/src/dec/*.c $(WEBP_DIR)/src/dsp/*.c $(WEBP_DIR)/src/utils/*.c)
WEBP_OBJ   := $(patsubst $(WEBP_DIR)/src/%.c,$(OUT)/libwebp/%.o,$(WEBP_SRC))

APP_SRC    := src/main.c src/config.c src/i18n.c src/i18n_data.c src/font.c src/ui.c src/library.c src/mapper.c src/hotkeys.c src/game.c src/paths.c src/image.c src/brand_data.c src/bezel.c src/bezel_logo.c src/logo.c src/cheats.c src/textfont.c src/fonts_data.c src/ra.c src/http.c src/sha256.c src/update.c src/unzip.c src/clocks.c src/stats.c src/stats_data.c src/screens_data.c $(CORE_SRC)

all: $(OUT)/psx-ds

# the built-in second screens (screens/*.txt) in the app
src/screens_data.c: tools/embed_screens.py $(wildcard screens/*.txt)
	python3 tools/embed_screens.py

$(OUT)/psx-ds: $(APP_SRC) src/*.h VERSION $(RC_OBJ) $(WEBP_OBJ) $(CHDR_LIBS)
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) $(CHDR_INC) -DPSXDS_RA -I$(RC_DIR)/include -I$(RC_DIR)/src -I$(WEBP_DIR) -o $@ $(APP_SRC) $(RC_OBJ) $(WEBP_OBJ) $(CHDR_LIBS) $(LDFLAGS) $(LIBS)

$(CHDR_LIBS) &:
	cmake -S $(CHDR_DIR) -B $(CHDR_OUT) -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF \
		-DCMAKE_C_COMPILER=$(CC) -DCMAKE_C_FLAGS="-I$(abspath deps/swanstation/dep/libretro-common/include)"
	$(MAKE) -C $(CHDR_OUT) chdr-static

$(OUT)/rcheevos/%.o: $(RC_DIR)/src/%.c $(wildcard $(RC_DIR)/include/*.h)
	@mkdir -p $(dir $@)
	$(CC) $(OPTFLAGS) -std=gnu11 -DRC_HASH_NO_ENCRYPTED -I$(RC_DIR)/include -c $< -o $@

$(OUT)/libwebp/%.o: $(WEBP_DIR)/src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(OPTFLAGS) -std=gnu11 -I$(WEBP_DIR) -c $< -o $@

# development tools (host only; need libpng)
tools: $(OUT)/harness

$(OUT)/harness: tools/harness.c tools/png.c $(CORE_SRC) src/logo.c src/*.h $(CHDR_LIBS)
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) $(CHDR_INC) -o $@ tools/harness.c tools/png.c $(CORE_SRC) src/logo.c $(CHDR_LIBS) $(ZLIB) -lpng -ldl -lpthread -lm

clean:
	rm -rf build

.PHONY: all tools clean test-discid

# tests for the interface's language and its fonts (tools/test_i18n.c); DejaVu Sans is
# only the stand-in fallback face for the font part
test-i18n: tools/test_i18n.c src/i18n.c src/textfont.c src/fonts_data.c
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) -o $(OUT)/test-i18n $^ -lm -lpthread
	$(OUT)/test-i18n $(firstword $(wildcard /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf))

# tests for reading disc IDs (tools/test_discid.c, on tools/make_test_discs.py's images)
test-discid: tools/test_discid.c src/discid.c src/discid.h $(CHDR_LIBS)
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) $(CHDR_INC) -o $(OUT)/test-discid tools/test_discid.c src/discid.c $(CHDR_LIBS) -lpthread -lm
	python3 tools/make_test_discs.py $(OUT)/discs
	$(OUT)/test-discid $(OUT)/discs
