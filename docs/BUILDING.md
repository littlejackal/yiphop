# Building yiphop

yiphop builds with GNU make 3.80 or later: `make` on macOS, `gmake` on
IRIX. Run it from the top of the repository: on its own it builds for the
machine it runs on, or name a target. (Without git or GNU make on IRIX, see
[the end of this file](#without-git-or-gnu-make-on-irix).)

| Command | Builds |
|---|---|
| `make macos-arm64` | macOS on Apple silicon: SDL2 and X11 windows, SDL2 sound |
| `make macos-x86_64` | macOS on Intel, the same |
| `gmake irix-n32` | IRIX 6.5 with MIPSpro: X11 window, dmedia sound |

One binary per platform: `--video sdl|x11|none` and `--audio sdl|dmedia|none`
pick the backends at run time, the first listed being the default
(`yiphop --help` shows what a build has). `--headless` is `--video none`,
silent unless `--audio` names a backend (to test the sound headless).
On macOS the X11 window is built when libX11 is found, and left out with
a note when it is not; `X11=1` requires it, `X11=0` leaves it out;
`gmake irix-n32 SDL=1` adds SDL2 on IRIX.

Each target builds `build/<target>/yiphop` and two tools beside it:
`replay_frames` (replays recorded display lists) and `compare_wav` (compares a
Tracker export with a render, [TRACKER-REFERENCES.md](TRACKER-REFERENCES.md)).

| Command | Does |
|---|---|
| `make check` | checks the generated files, renders the reference projects and compares checksums |
| `tests/bench.sh` | display benchmark, see [BENCHMARKS.md](BENCHMARKS.md) |
| `make generate` | regenerates `OemData.cpp` (from `oem-data/`) and the swap tables (the latter needs python3 and clang) |
| `make clean` | removes the builds (keeps `build/scratch`) |

`OPT=...` sets the optimisation flags (default `-O1 -g` on macOS, `-O2`
with MIPSpro); `-j8` builds in parallel.

Everything is in `GNUmakefile`: the targets, their compiler flags and
backends. Every source file under `src/core` and `src/platforms/posix` is
part of yiphop, so a new one needs no change to it. Objects go in
`build/<target>/obj/`, mirroring `src/`. The compilers record the headers
each object was built from (clang's `-MMD` writes a `.d` file per object,
MIPSpro's `-MDupdate` keeps `build/irix-n32/Makedepend`), so a changed
header rebuilds exactly the files that use it. `GNUmakefile` keeps to GNU
make 3.80 (SGI Freeware's); the small `Makefile` only tells IRIX's own
`make` and `smake` to use `gmake`.

All code is strict C++98 (`-std=c++98 -pedantic-errors`, unsigned `char`),
so the desktop builds catch most problems before MIPSpro sees them.

## macOS

Install the Xcode command line tools (`xcode-select --install`) and, with
[Homebrew](https://brew.sh):

```bash
brew install pkg-config sdl2-compat libx11 libxext
```

Then:

```bash
make -j8
./build/macos-arm64/yiphop
```

Notes:

- `sdl2-compat` provides SDL2 on top of SDL3; Homebrew's `sdl2` works as well.
- X11 is optional: with Homebrew's `libx11` and `libxext` (or XQuartz in
  `/opt/X11`, `X11_DIR=...` for elsewhere) the build includes the X11
  window; without them it builds without it and says so.
  To use it, install [XQuartz](https://www.xquartz.org), start it, then
  `DISPLAY=:0 ./build/macos-arm64/yiphop --video x11`.

## IRIX 6.5

`yiphop` runs on IRIX with the X11 window and dmedia sound; MIDI is
milestone M6 and the rest of the IRIX work M7 ([MILESTONES.md](MILESTONES.md)).

**What to have installed** (tested on IRIX 6.5.30):

- MIPSpro 7.4.4 (`c_fe`, `c++_fe`, `c++_dev`, `compiler_dev`), and `x_dev`
  and `dmedia_dev` from the IRIX development CDs. `versions | grep _dev`
  shows what is there.
- GNU make 3.80 or later as `gmake`: SGI Freeware's `fw_make` (in
  `/usr/freeware/bin`) or [SGUG](https://github.com/sgidevnet/sgug-rse)'s
  (`sudo yum install make`, in `/usr/sgug/bin`).
- git, to get the code: SGUG's (`sudo yum install git`).

Without git or GNU make, see
[the end of this file](#without-git-or-gnu-make-on-irix).

```bash
git clone https://github.com/littlejackal/yiphop.git
cd yiphop
gmake -j4                          # 4 parallel jobs on a multi-CPU machine; plain gmake on one CPU
./build/irix-n32/yiphop
```

On its own `gmake` builds `irix-n32` (it checks `uname`); a Tezro (4 × 700
MHz) takes about 2 minutes. IRIX's own `make` and `smake` only print that
GNU make is needed. Put IRIX's own tools before SGUG's in `PATH` (SGUG's
GNU tools behave differently); `gmake` can be named by its full path. See
[IRIX-TOOLCHAIN.md](IRIX-TOOLCHAIN.md) for MIPSpro's quirks.

The build also gives `replay_frames`, which checks the display renderer:
record `frames.bin` on the Mac with `yiphop --record-frames frames.bin`,
then `./build/irix-n32/replay_frames frames.bin frame.png` renders the last
frame, which should match the Mac's `--screenshot`.

### A tester release

```bash
sh tools/release-irix.sh
```

On the SGI, from a checkout with no uncommitted changes, it does a clean
build and makes `build/release/yiphop-VERSION-COMMIT-irix-n32.tar.gz`:
the binary, `README.txt` (from `tools/release/README.txt`, the testers'
instructions), `LICENSE` and `NOTICE.md`. A copy of the exact binary stays
beside it in `build/release/`, to read testers' core files with
(`dbx yiphop core`).

## Running

```bash
./build/macos-arm64/yiphop                       # window, default data folder
./build/macos-arm64/yiphop --data-dir DIR --scale 2
./build/macos-arm64/yiphop --help                # all options, grouped
```

The data folder (the Tracker's SD card) is `--data-dir` if given, otherwise
`~/.yiphop`. yiphop creates it if needed and writes the System files built
into the binary (from `oem-data/`, which comes from the `sd-card/`
directory of [Tracker CE](https://github.com/polyend/tracker-ce)) when
they are missing or older. Projects, samples, exports and MOD files live
in `~/Documents/Y/` (`Projects/`, `Samples/`, `Exports/`, `MOD/`)
(`folders.projects`, `folders.samples`, `folders.export` and
`folders.mod` in the settings file); with `--data-dir`, the data folder's own `Projects/`
and `Samples/` unless its settings say otherwise.
[DESKTOP-KEYS.md](DESKTOP-KEYS.md) lists the keys; the window also
shows them on a panel laid out like the Tracker.
[INPUT-SCRIPTS.md](INPUT-SCRIPTS.md) describes `--input-script`, timed
input for tests and screenshots.

## Before committing

```bash
make check
```

It uses the test projects in `tests/projects/` ([TESTING.md](TESTING.md)
says where to get them) and skips their checks, with a note, when they
are not there. It renders four of them and compares the WAV
files with `tests/references.cksum` ("all 48 files match the references"),
then draws 15 screens of each of two projects headless and compares the
PNGs with `tests/screenshots.cksum` ("all 30 screenshots match the
references").
After a deliberate change, `tests/references.sh render` or
`tests/screenshots.sh render` rewrites a manifest; commit it with the change.

## Without git or GNU make on IRIX

**No git.** Download the source on another machine
(https://github.com/littlejackal/yiphop/archive/refs/heads/main.tar.gz),
copy it to the SGI (ftp, rcp, NFS, ...) and unpack it with IRIX's own
tools:

```bash
gunzip -c yiphop-main.tar.gz | tar xf -
cd yiphop-main
```

The archive also unpacks a file `pax_global_header`, which can be
deleted. Without git, `yiphop --version` shows the commit as "unknown".

**No GNU make.** Either:

- install `fw_make` from an SGI Freeware CD or archive (GNU make 3.80;
  it needs no other packages), or SGUG's `make`; or
- build GNU make from its source with MIPSpro: unpack a release from
  https://ftp.gnu.org/gnu/make/, then `./configure` and `sh build.sh`,
  which compile it without a make program; copy the resulting `make` into
  your `PATH` as `gmake`.
