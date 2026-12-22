# yiphop. Needs GNU make 3.80 or later: make on macOS, gmake on IRIX (SGI
# Freeware's fw_make, or SGUG's). On its own it builds for the machine it
# runs on; or name a target:
#
#   make macos-arm64            macOS, Apple silicon: SDL2 and X11 windows,
#                               SDL2 sound (X11 when libX11 is found;
#                               X11=1 requires it, X11=0 leaves it out)
#   make macos-x86_64           macOS, Intel (the same)
#   gmake irix-n32              IRIX 6.5, MIPSpro: X11 window, dmedia sound
#                               (SDL=1: SDL2 window and sound as well)
#
# One binary per platform: --video and --audio choose the backends at run
# time (yiphop --help lists the ones built in); --headless is --video none.
#
#   make test                   every test suite (tests/all.sh); SUITES="midi keys" for some
#   make check                  reference renders and screenshots; generated files current (desktop)
#   make generate               regenerate OemData.cpp and the swap tables (python3, clang)
#   make clean                  remove the builds (keeps build/scratch)
#
# Each target builds build/<target>/yiphop and the tools in src/tools
# (replay_frames, compare_wav, ump_check, level_check, test_files). OPT=... sets the optimisation flags.
#
# Every .cpp and .c under src/core and src/platforms/posix is part of
# yiphop: a new source file there needs no change here. Objects go in
# build/<target>/obj/, mirroring src/. The compilers record the headers each
# object was built from, read back at the end of this file.
#
# Written for GNU make 3.80 (SGI Freeware's): no else ifeq, $(eval),
# $(abspath) or other later features. Makefile only tells other makes
# (IRIX make, smake) to use GNU make.

TARGETS = macos-arm64 macos-x86_64 irix-n32
X11 = auto
SDL = 0

# The target: the one named on the command line, else this machine's.
TARGET := $(firstword $(filter $(TARGETS),$(MAKECMDGOALS)))
uname_s := $(shell uname -s)
ifeq ($(TARGET),)
ifeq ($(uname_s),Darwin)
ifeq ($(shell uname -m),arm64)
TARGET := macos-arm64
else
TARGET := macos-x86_64
endif
endif
ifneq ($(findstring IRIX,$(uname_s)),)
TARGET := irix-n32
endif
endif
B = build/$(TARGET)

# Tools the build itself runs (make generate, make check), built for the
# machine make runs on.
ifneq ($(findstring IRIX,$(uname_s)),)
HOST_CXX = CC
else
HOST_CXX = c++
endif

INC = \
	-Isrc/platforms/posix \
	-Isrc/platforms/common \
	-Isrc/core/include \
	-Isrc/core/config \
	-Isrc/core/source \
	-Isrc/core/libs \
	-Isrc/core/libs/Audio \
	-Isrc/core/libs/Audio/utility \
	-Isrc/core/libs/Audio/Polyverb \
	-Isrc/core/libs/ElapsedMillis \
	-Isrc/core/libs/FT812 \
	-Isrc/core/libs/fonts \
	-Isrc/core/libs/NewDisplay \
	-Isrc/core/interface \
	-Isrc/core/effector \
	-Isrc/core/FileManager \
	-Isrc/core/Exporter \
	-Isrc/core/AudioEngine \
	-Isrc/core/AudioEngine/ConstantValues \
	-Isrc/core/AudioEngine/MasterEnhancer
DEFS = -DAUDIO_NULL_IS_SILENCE=1 -DYIPHOP_POSIX

ifeq ($(TARGET),irix-n32)
# MIPSpro 7.4.4, n32, MIPS IV. Exceptions off (none are used; with them on
# every placement new warns); 3968/3970 warn even on explicit casts.
# -no_auto_include: else MIPSpro pulls x.cpp into every file using x.h
# for templates, defining x.cpp's functions many times.
CXX = CC
CC = cc
OPT = -O2
CXXFLAGS = -n32 -mips4 -LANG:std -LANG:exceptions=OFF -no_auto_include -woff 3968,3970 $(OPT)
CFLAGS = -c99 -n32 -mips4 $(OPT)
DEPFLAGS = -MDupdate $(B)/Makedepend
DEPFILES = $(B)/Makedepend
BACKENDS = x11 dmedia libmd
ifneq ($(SDL),0)
BACKENDS += sdl
endif
SDL_FLAGS = $(shell pkg-config --cflags sdl2)
X11_FLAGS =
X11_LIBS = -lX11 -lXext
LIBS = -lpthread -lm
MATHLIB = -lm
endif

ifneq ($(filter macos-%,$(TARGET)),)
# GCC or Clang: strict C++98 with unsigned char, as MIPSpro and the Tracker.
# -ffp-contract=off: no fused multiply-add, which rounds once where MIPSpro
# rounds twice. With it the Mac renders the same audio as the SGI, bit for
# bit (the reverb's feedback made the difference audible in the hashes).
# Plain -O2 already keeps line numbers, call frames and function names
# (.debug_line, .debug_frame), enough for dbx to show where a tester's core
# crashed. Not -g3: it changed the code (.text 9.6% larger, 2026-12-21).
CXX = c++
CC = cc
OPT = -O1 -g
CXXFLAGS = -std=c++98 -pedantic-errors -Werror=vla -Wno-long-long -funsigned-char -fno-rtti -fno-exceptions -Wall -Wno-unused-parameter -ffp-contract=off $(OPT)
CFLAGS = -funsigned-char -Wall -Wno-unused-parameter -ffp-contract=off $(OPT)
DEPFLAGS = -MMD -MP
DEPFILES = $(ALL_OBJS:.o=.d)
# X11=auto: X11 if pkg-config finds libX11 and libXext (Homebrew's
# libx11 and libxext) or XQuartz is installed in X11_DIR.
X11_DIR = /opt/X11
ifeq ($(X11),auto)
X11 := $(shell (pkg-config --exists x11 xext || test -f $(X11_DIR)/include/X11/extensions/XShm.h) 2>/dev/null && echo 1 || echo 0)
ifeq ($(X11),0)
NOTE = built without X11: libX11 not found (brew install libx11 libxext, or X11=0 to hide this)
endif
endif
BACKENDS = sdl
ifneq ($(X11),0)
BACKENDS += x11
endif
ifeq ($(uname_s),Darwin)
BACKENDS += coremidi
endif
SDL_FLAGS = $(patsubst -I%,-isystem %,$(shell pkg-config --cflags sdl2))
X11_FLAGS = $(patsubst -I%,-isystem %,$(shell pkg-config --cflags x11 xext 2>/dev/null || echo -I$(X11_DIR)/include))
X11_LIBS = $(shell pkg-config --libs x11 xext 2>/dev/null || echo -L$(X11_DIR)/lib -lX11 -lXext)
LIBS = -lpthread
MATHLIB =
endif

# The window, sound and MIDI backends: their sources, their flags with
# -DYIPHOP_<NAME> (WFLAGS, read by HostBackends.cpp: the first it lists is
# the default) and their libraries.
WSRCS =
WFLAGS =
WLIBS =
ifneq ($(filter sdl,$(BACKENDS)),)
WSRCS += src/platforms/sdl/SdlWindow.cpp src/platforms/sdl/SdlAudio.cpp
WFLAGS += $(SDL_FLAGS) -DYIPHOP_SDL
WLIBS += $(shell pkg-config --libs sdl2)
endif
ifneq ($(filter x11,$(BACKENDS)),)
WSRCS += src/platforms/x11/X11Window.cpp
WFLAGS += $(X11_FLAGS) -DYIPHOP_X11
WLIBS += $(X11_LIBS)
endif
ifneq ($(filter coremidi,$(BACKENDS)),)
WSRCS += src/platforms/coremidi/CoreMidiBackend.cpp
WFLAGS += -DYIPHOP_COREMIDI
WLIBS += -framework CoreMIDI -framework CoreFoundation
endif
ifneq ($(filter libmd,$(BACKENDS)),)
WSRCS += src/platforms/libmd/LibmdBackend.cpp
WFLAGS += -DYIPHOP_LIBMD
WLIBS += -lmd
endif
ifneq ($(filter dmedia,$(BACKENDS)),)
WSRCS += src/platforms/dmedia/DmediaAudio.cpp
WFLAGS += -DYIPHOP_DMEDIA
WLIBS += -laudio
endif

# src/foo/bar.cpp -> $(B)/obj/foo/bar.o
objs = $(patsubst src/%,$(B)/obj/%,$(addsuffix .o,$(basename $(1))))

YIPHOP_SRCS := $(sort $(shell find src/core -name '*.cpp' -print -o -name '*.c' -print) \
	$(wildcard src/platforms/posix/*.cpp) \
	src/platforms/common/Ft812Renderer.cpp src/platforms/common/PngWriter.cpp)
YIPHOP_OBJS = $(call objs,$(YIPHOP_SRCS))
WOBJS = $(call objs,$(WSRCS))
REPLAY_FRAMES_OBJS = $(call objs,src/tools/replay_frames.cpp src/platforms/common/Ft812Renderer.cpp src/platforms/common/PngWriter.cpp)
COMPARE_WAV_OBJS = $(call objs,src/tools/compare_wav.cpp)
UMP_CHECK_OBJS = $(call objs,src/tools/ump_check.cpp src/platforms/posix/HostUmp.cpp)
TEST_FILES_OBJS = $(call objs,src/tools/test_files.cpp)
LEVEL_CHECK_OBJS = $(call objs,src/tools/level_check.cpp src/core/libs/Audio/utility/sqrt_integer.c)
ALL_OBJS = $(YIPHOP_OBJS) $(WOBJS) $(call objs,src/tools/replay_frames.cpp src/tools/compare_wav.cpp src/tools/ump_check.cpp src/tools/level_check.cpp src/tools/test_files.cpp)

.PHONY: all $(TARGETS) check test generate clean FORCE

all: $(B)/yiphop $(B)/replay_frames $(B)/compare_wav $(B)/ump_check $(B)/level_check $(B)/test_files
	@echo "built $(B)/yiphop"
	@$(if $(NOTE),echo "$(NOTE)",:)

$(TARGETS): all

ifeq ($(TARGET),)
$(B)/yiphop $(B)/replay_frames $(B)/compare_wav $(B)/ump_check $(B)/level_check $(B)/test_files:
	@echo "no target for $(uname_s): name one (the top of GNUmakefile lists them)"; exit 1
endif

$(B)/obj/%.o: src/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) $(DEFS) $(INC) $(EXTRA) -c -o $@ $<

$(B)/obj/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(DEPFLAGS) $(DEFS) $(INC) -c -o $@ $<

$(WOBJS): EXTRA = $(WFLAGS)

# yiphop is linked every time (FORCE): the link writes the build's commit,
# time and builder (tools/buildinfo.sh) and compiles the backend tables
# for the backends this target links (HostBackends.cpp, from WFLAGS).
$(B)/yiphop: $(YIPHOP_OBJS) $(WOBJS) FORCE
	@sh tools/buildinfo.sh $(B)
	$(CC) $(CFLAGS) -c $(B)/buildinfo.c -o $(B)/obj/buildinfo.o
	$(CXX) $(CXXFLAGS) $(DEFS) $(INC) $(WFLAGS) -c src/platforms/common/HostBackends.cpp -o $(B)/obj/HostBackends.o
	$(CXX) $(CXXFLAGS) -o $@ $(YIPHOP_OBJS) $(WOBJS) $(B)/obj/buildinfo.o $(B)/obj/HostBackends.o $(WLIBS) $(LIBS)

$(B)/replay_frames: $(REPLAY_FRAMES_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(REPLAY_FRAMES_OBJS) $(MATHLIB)

$(B)/compare_wav: $(COMPARE_WAV_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(COMPARE_WAV_OBJS) $(MATHLIB)

$(B)/ump_check: $(UMP_CHECK_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(UMP_CHECK_OBJS)

$(B)/test_files: $(TEST_FILES_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(TEST_FILES_OBJS)

$(B)/level_check: $(LEVEL_CHECK_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(LEVEL_CHECK_OBJS)

# Compiled to an object first: MIPSpro writes its template notes
# (ii_files/) beside the object, so they land in build/host/.
build/host/generate_oem_data: src/tools/generate_oem_data.cpp
	@mkdir -p build/host
	$(HOST_CXX) -c -o build/host/generate_oem_data.o src/tools/generate_oem_data.cpp
	$(HOST_CXX) -o $@ build/host/generate_oem_data.o

check: build/host/generate_oem_data $(B)/level_check
	@TARGET=$(TARGET) tests/generated.sh
	@tests/references.sh check
	@tests/screenshots.sh check

# SUITES and SERIAL: see tests/all.sh.
test: all build/host/generate_oem_data
	@TARGET=$(TARGET) SUITES="$(SUITES)" SERIAL="$(SERIAL)" tests/all.sh

generate: build/host/generate_oem_data
	@build/host/generate_oem_data
	@tools/genswap.py

clean:
	rm -rf build/macos-* build/irix-* build/host

# The headers each object was built from, recorded by the compiler (none
# before the first build, when everything is compiled anyway).
-include $(DEPFILES)
