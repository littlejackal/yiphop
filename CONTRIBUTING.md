# Contributing to yiphop

yiphop is the Polyend Tracker Community Edition firmware, ported to run on
SGI IRIX 6.5 (and, for development, macOS). Contributions are
welcome: bug reports, fixes, ports of later CE changes, IRIX work.

## Scope

- **The original Tracker's features only.** Radio, USB, firmware update,
  power and battery, plugins, and the Tracker+, Mini and Motif features are
  out of scope; please don't add them back.
- **Faithful to the Tracker (Original) in sound and workflow.** The real
  hardware is the reference: how yiphop sounds, and its screens, buttons
  and the steps to get something done. When a change could move either,
  prefer what the Tracker does. Slight visual differences are fine.
- **Targets:** Octane (Impact, VPro) and Tezro first, O2 later. On IRIX
  yiphop needs nothing beyond IRIX itself (no SGUG or other runtime
  dependencies).
- **How it runs on IRIX:** the screen is drawn in software into an 800×480
  frame shown through Xlib (MIT-SHM, 24-bit visual), sound goes through
  dmedia, images are to come through IFL and serial MIDI through libmd.
- [docs/MILESTONES.md](docs/MILESTONES.md) is the plan, and the
  [issues](https://github.com/littlejackal/yiphop/issues) hold the known
  bugs and smaller wishes. Look there before starting something big, and
  open an issue to talk it over.

## Maintenance

yiphop is written largely with AI coding assistants and maintained for
its author's own use ([VIBECODED-APPLICATION.md](VIBECODED-APPLICATION.md)).
There is no maintenance plan or release schedule. Changes in later
Community Edition firmware are most likely to be ported when they affect
moving files between yiphop and a real Tracker. Pull requests and issues
are looked at as time allows. Security: [SECURITY.md](SECURITY.md).

## Building and testing

[docs/BUILDING.md](docs/BUILDING.md) says how to build on each platform;
in short, on a Mac with Homebrew's `sdl2-compat`:

```bash
make -j8 macos-arm64
./build/macos-arm64/yiphop
```

Before sending a change, run:

```bash
make test           # every suite: about a minute on an M1 Mac
```

It must end with "all test suites pass". `make test SUITES="keys midi"` runs
only some (`tests/NAME.sh`). The sound and screenshot suites use
projects yiphop generates and, when they are in `tests/projects/`, some of
Polyend's free Tracker AE projects; [docs/TESTING.md](docs/TESTING.md) says
where to get those. Please get them before changing the engine, file loading
or drawing.

## Rules for the code

- **Project files stay compatible with the Tracker.** Project, pattern and
  instrument files are raw copies of structs such as `strInstrument` (372
  bytes) and `strProjectFile`. Never change their layout, and keep
  `CORE_VER` at 1.0.0 (the yiphop version, `YIPHOP_VER_*`, is separate and
  shown only in the UI).
- **The audio must not change by accident.** After any change to the
  engine, the sequencer, file loading or conversions,
  `tests/references.sh check` must still match. Regenerate the references
  (`tests/references.sh render`) only for a change to the sound that is
  meant, and say so in the commit; the same for `tests/screenshots.sh`.
- **C++98 only**, and it must build with MIPSpro 7.4.4. `make` compiles
  strictly (`-std=c++98 -pedantic-errors`), which catches most problems.
  No `auto`, lambdas, `nullptr`, `constexpr`, `override`, scoped enums,
  brace initialization of classes, default member initializers, variadic
  macros or `<cstdint>`; include `<inttypes.h>` for the integer types
  (MIPSpro's `<stdint.h>` refuses C++). C99 float functions (`roundf`,
  `log2f`, ...) need the shims in `src/core/include/mathcompat.h`.
  [docs/IRIX-TOOLCHAIN.md](docs/IRIX-TOOLCHAIN.md) has the details.
- **IRIX is different:** `char` is unsigned, `int`, `long` and pointers are
  32 bits (n32), and it is big-endian. File data is little-endian: use the
  byte-swap helpers (`ByteSwap.h`) when reading or writing words.
- **GNU make 3.80.** `GNUmakefile` must work with GNU make 3.80 (SGI
  Freeware's, the oldest in use; Apple's is 3.81): no `else ifeq`,
  `$(eval)`, `$(abspath)` or other later features. A new source file under
  `src/core` or `src/platforms/posix` is built without any change to it;
  the compilers track which headers each file uses.
- **Standard tools first.** Wherever possible, use POSIX standard
  utilities and the tools IRIX 6.5.22 and 6.5.30 have out of the box
  (`sh`, `sed`, `awk`, `find`, `tar`, `cksum`, MIPSpro, ...), so that the
  build and the tests need nothing extra. The accepted exceptions are git
  and GNU make 3.80 for building, and python3 and clang on the Mac for
  `make generate`. Use only the options both IRIX
  and macOS have: IRIX's `grep`, for example, has no `-A`, `-B`, `-m` or
  `-o`.
- **Tools in C or C++98, glue in sh.** A tool (it reads or writes data, or
  computes something) goes in `src/tools/` and is built by every target,
  so it runs on IRIX too. A script that only runs commands is sh as IRIX's
  `/bin/sh` runs it, an old Bourne shell: backticks, not `$(...)`; `expr`,
  not `$((...))`. Don't add more Python. If it isn't clear which something
  should be, ask in an issue first.
- **Clear names.** Name new files, tools and scripts for what they do, in
  full words: `compare_wav`, not `cmpwav`. CE's own names stay as they are.
- **LF line endings** everywhere; `.gitattributes` makes git store and
  check out text files with LF on every platform. Indent with 4 spaces
  (tabs only in makefiles); `.editorconfig` sets this up in most editors.
- **No Polyend branding** in the product (names, logos, text). Keep
  `LICENSE` unchanged: its MIT terms require the Polyend copyright notice.

## Upstream

yiphop follows Tracker CE. [docs/UPSTREAM.md](docs/UPSTREAM.md) says how
the two relate and how to port a later CE change. When you delete or
rename a CE file on purpose, update it.

## Test data

Never commit `tests/projects/` or anything rendered from it (WAVs,
screenshots): the projects belong to Polyend and the artists. Only the
checksums in `tests/*.cksum` are committed. Working files (data folders,
renders, logs) go in `build/scratch/`, which git ignores.

## Coding agents

Instructions for coding agents are in [AGENTS.md](AGENTS.md) and
[CLAUDE.md](CLAUDE.md). If an agent needs instructions for your own
machines, such as how to reach a remote SGI system (host names,
addresses, logins, remote shells) or how to share it with other agents,
put them in `LOCAL-AGENTS.md` in the repository root. That file is listed
in `.gitignore`: never commit it, and keep such details out of every
tracked file.

## Versions

yiphop's version is `MAJOR.MINOR.PATCH` (`YIPHOP_VER_*` in
`src/core/source/mtStructs.h`) and says what users get:

| Part | Goes up for |
|---|---|
| PATCH | an ordinary publish: fixes and smaller features |
| MINOR | a milestone users notice, such as the first ready-made downloads or a newly supported machine |
| MAJOR | 1.0.0 is the first version to recommend to any Tracker user, not only to testers |

- Every publish that changes the program gets a new version; one that
  changes only documentation keeps the old one.
- The version goes up just before publishing, not in a pull request. In
  between, `yiphop --version` shows the commit.
- A published version is tagged `vMAJOR.MINOR.PATCH` in the public
  repository.
- The version in project files (`CORE_VER`) is the Tracker's and stays
  1.0.0.

## Commits and pull requests

- Small, focused commits whose message says what changed and why.
- One topic per pull request. Say how you tested it, and on which
  platforms (macOS, IRIX and which machine).
- New bugs and wishes are
  [GitHub issues](https://github.com/littlejackal/yiphop/issues) (labels
  `bug` and `enhancement`); work for a later milestone goes under that
  milestone in [docs/MILESTONES.md](docs/MILESTONES.md).
- Files in `docs/` are named in upper case with hyphens
  (`DESKTOP-KEYS.md`).

## License

By contributing you agree that your contribution is distributed under the
terms in [LICENSE](LICENSE). See [NOTICE.md](NOTICE.md) for the third-party
components.
