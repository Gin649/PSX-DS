# Native part of the Android app: libSDL2.so (built from source) and
# libmain.so (PSX-DS itself, the same sources as the desktop build, plus
# src/android.c). SwanStation isn't linked: scripts/build-android.sh packs
# two copies of its libretro core in the APK, which emu.c loads at run time.
#
# Set by android/app/build.gradle from Gradle properties:
#   PSXDS_SDL_SRC     SDL2 source tree (scripts/deps.sh)
#   PSXDS_VERSION     version string
cmake_minimum_required(VERSION 3.18)
project(psxds C CXX)

get_filename_component(PSXDS_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../.." ABSOLUTE)
foreach(v PSXDS_SDL_SRC)
	if(NOT ${v})
		message(FATAL_ERROR "${v} is not set (build with scripts/build-android.sh)")
	endif()
endforeach()

# --- SDL2 (shared: SDLActivity loads libSDL2.so, then libmain.so) ---
set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
add_subdirectory("${PSXDS_SDL_SRC}" SDL)

# --- rcheevos (RetroAchievements, MIT), vendored; the same files as the Makefile's RC_SRC ---
set(RC "${PSXDS_ROOT}/third_party/rcheevos")
file(GLOB RC_SRC "${RC}/src/*.c" "${RC}/src/rapi/*.c" "${RC}/src/rcheevos/*.c" "${RC}/src/rhash/*.c")
add_library(rcheevos STATIC ${RC_SRC})
# (PS1 game hashes: discs; not the encrypted 3DS ones)
target_compile_definitions(rcheevos PRIVATE RC_HASH_NO_ENCRYPTED)
set_target_properties(rcheevos PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)
target_include_directories(rcheevos PUBLIC "${RC}/include" PRIVATE "${RC}/src")

# --- libwebp's decoder (WebP logos, BSD), vendored; the same files as the Makefile's WEBP_SRC ---
set(WEBP "${PSXDS_ROOT}/third_party/libwebp")
file(GLOB WEBP_SRC "${WEBP}/src/dec/*.c" "${WEBP}/src/dsp/*.c" "${WEBP}/src/utils/*.c")
add_library(webpdec STATIC ${WEBP_SRC})
set_target_properties(webpdec PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)
target_include_directories(webpdec PUBLIC "${WEBP}")

# --- libchdr (CHD images: disc IDs, src/discid.c; BSD), from SwanStation's tree ---
set(SWAN "${PSXDS_ROOT}/deps/swanstation")
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
add_subdirectory("${SWAN}/dep/libchdr" chdr EXCLUDE_FROM_ALL)
target_include_directories(chdr-static PUBLIC "${SWAN}/dep/libchdr/include" "${SWAN}/dep/libretro-common/include")

# --- PSX-DS ---
set(S "${PSXDS_ROOT}/src")
add_library(main SHARED
	${S}/main.c ${S}/config.c ${S}/font.c ${S}/ui.c ${S}/library.c ${S}/game.c ${S}/paths.c ${S}/image.c ${S}/mapper.c ${S}/hotkeys.c
	${S}/brand_data.c ${S}/bezel.c ${S}/bezel_logo.c ${S}/logo.c ${S}/cheats.c ${S}/esde.c ${S}/textfont.c ${S}/fonts_data.c ${S}/i18n.c ${S}/i18n_data.c
	${S}/emu.c ${S}/discid.c ${S}/stats.c ${S}/stats_data.c ${S}/screens_data.c ${S}/patch.c ${S}/mapcap.c ${S}/profiles.c ${S}/logo_masks.c ${S}/ra.c ${S}/update.c ${S}/http.c ${S}/sha256.c ${S}/unzip.c
	${S}/android.c)
set_target_properties(main PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)
target_compile_options(main PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
target_compile_definitions(main PRIVATE PSXDS_VERSION="${PSXDS_VERSION}" PSXDS_RA)
target_include_directories(main PRIVATE "${RC}/src")
target_link_libraries(main PRIVATE SDL2::SDL2 rcheevos webpdec chdr-static android log EGL z dl m)
