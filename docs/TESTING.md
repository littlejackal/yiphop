# Testing

`make check` renders test projects and draws screens of them, and compares
the results with checksums in the repository: `tests/references.cksum`
(audio, bit-exact) and `tests/screenshots.cksum` (screens). They are POSIX
`cksum` lines (CRC-32 and length): built into macOS and IRIX, light on old
CPUs, and enough to show that a file changed. The projects
are not in the repository; they are Polyend's free Tracker Artist Edition
(AE) projects, which anyone can download.

## Getting the test projects

1. Download the three zips from Polyend's page
   [Polyend Tracker AE: Projects Download](https://polyend.com/whats-up/tracker-artists-edition-projects/):

   | Zip | Projects | SHA-256 |
   |---|---|---|
   | `Polyend-Tracker-AE-Bogdan-Raczynski-Projects.zip` | 4 | `08a05a1f1181cb4d99a43bbcbc6bece95468fe5759396d13c44d64b9d837a4cf` |
   | `Polyend-Tracker-AE-Legowelt-Projects.zip` | 26 | `edd487ce6f7555a8aa17cb6ead3ca26c1f5c476d0af674b74209a4b16b3a0b47` |
   | `Polyend-Tracker-AE-Pete-Cannon-Projects.zip` | 4 | `bf75d6dd0815a51eda7757ff18aee3e137793be3d8570374f43f90bcae3ecd90` |

   Check them with `shasum -a 256 *.zip` (or `sha256sum`). Other
   files give other renders, and `make check` will not match.

2. Unpack them and move every project folder (the folders holding a
   `project.mt`) into `tests/projects/`, so that for example
   `tests/projects/Pete Cannon - Roller Workout/project.mt` exists:

   ```sh
   mkdir -p build/scratch/ae && cd build/scratch/ae
   for z in /path/to/Polyend-Tracker-AE-*.zip; do unzip -q "$z" -x '__MACOSX/*'; done
   mkdir -p ../../../tests/projects
   mv */*/ ../../../tests/projects/
   ```

`tests/projects/` is ignored by git. The projects are Polyend's and the
artists': never commit them, or anything rendered from them.

## What uses them

| Script | Projects |
|---|---|
| `tests/references.sh` (in `make check`) | Bogdan Raczynski - bbopp, Pete Cannon - Roller Workout, TECHNOOTJE - LEGOWELT, RATACID - LEGOWELT: song and stems, 48 WAV files |
| `tests/screenshots.sh` (in `make check`) | Pete Cannon - Tracker Hardcore, Bogdan Raczynski - bbopp: 15 screens each |
| `tests/bench.sh` | Bogdan Raczynski - bbopp, Pete Cannon - Tracker Hardcore (`PROJECTS=` for others) |

Between them they cover single shot, ping-pong, wavetable, granular and
beat-slice instruments, a song that clips and a quiet one, and the older
project format the Legowelt projects were saved in.

`tests/config.sh`, `tests/keys.sh` and `tests/midi.sh` need no projects.
`tests/midi.sh` uses UDP ports 15673 and 15674 on this machine for its
network MIDI case ([MIDI.md](MIDI.md)).

Without the projects, `make check` still builds and checks the generated
files, and skips the renders and screenshots with a note ("skipped: no
test projects"). `REQUIRE_PROJECTS=1 make check` fails instead, for
machines that must run them. If only some of the projects are there, or
when rendering new references, a missing project is always an error.
Without python3 and clang++ (on IRIX, say) it skips checking the swap
tables, also with a note; `OemData.cpp` is checked everywhere.

## When the audio changes

`tests/references.sh check` must report that all files match after any
change to the engine, the sequencer or file loading. Regenerate the
references (`tests/references.sh render`, `tests/screenshots.sh render`)
only for a change to the sound or the screens that is intended, and say
so in the commit.
