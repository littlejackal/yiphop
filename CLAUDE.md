# Working on yiphop (coding agents)

yiphop is a port of the Polyend Tracker Community Edition firmware to SGI
IRIX 6.5 (see `README.md`). These instructions are for coding agents, on
top of what applies to everyone.

**Read [CONTRIBUTING.md](CONTRIBUTING.md) first and follow it**: scope,
the rules for the code (Tracker file compatibility, C++98 and MIPSpro,
audio that must not change by accident, GNU make 3.80) and
the test data. Those rules are not repeated here.

## Local instructions

If `LOCAL-AGENTS.md` exists in the repository root, read it and follow it
too. It holds instructions for one maintainer's own machines (for example
how to reach and share a remote SGI system) and is not in git. Claude
Code loads it from here when it exists:

@LOCAL-AGENTS.md

Anything an agent needs that is specific to someone's machines (host
names, addresses, logins, remote access, coordination with other agents
on a shared machine) goes in `LOCAL-AGENTS.md`, never in a tracked file.

## Building and testing

```sh
make                       # builds for this machine (macos-arm64 here); or name a target
make -j8 macos-arm64       # build/macos-arm64/yiphop (docs/BUILDING.md)
make generate              # after changing oem-data/ or a file struct (OemData.cpp, swap tables)
./build/macos-arm64/yiphop --headless --data-dir DIR --seconds 3   # smoke test
./build/macos-arm64/yiphop --data-dir DIR --render song|stems --project NAME
./build/macos-arm64/yiphop --headless --input-script FILE          # scripted input
./build/macos-arm64/yiphop --video x11 --audio none                # pick backends
make test                  # every suite below and make check (docs/TESTING.md); SUITES="midi keys" for some
make check                 # reference renders and screenshots (docs/TESTING.md)
tests/config.sh            # settings changed through the UI reach the settings file
tests/keys.sh              # keyboard map: default and changed keys reach the right controls
tests/files.sh             # save and reopen, .it export, MOD/IT import, older project versions
tests/recorder.sh          # Sample Recorder: records a WAV played in with --audio-in
tests/midi.sh              # MIDI: scripted MIDI in, the MIDI log out (--midi-log),
                           # the MIDI thread (--midi loopback), CoreMIDI on macOS,
                           # UMP conversion, a network MIDI session (UDP 15673-4)
tests/bench.sh             # display benchmark (docs/BENCHMARKS.md)
```

- Apple's `make` (3.81) interleaves parallel output. To collect compiler
  errors use a newer GNU make if installed: `gmake -k -j8 -O macos-arm64
  OPT="-O0 -ferror-limit=0"`. On IRIX GNU make is `gmake`.
- The data folder stands in for the Tracker's SD card. `--data-dir` always
  wins; otherwise `~/.yiphop`. yiphop creates the folder if needed and
  writes the System files built into the binary
  (`src/tools/generate_oem_data.cpp` makes `OemData.cpp` from
  `oem-data/`; `make generate` runs it).
- Real Tracker exports for comparing the sound are described in
  `docs/TRACKER-REFERENCES.md`.

## Reference material that may not be published

Documentation pulled down to read (IRIX man pages and headers from an SGI,
specifications, vendor manuals: anything whose copyright is unclear or
does not allow publishing) goes in `docs/untracked/`, one folder per topic
with a short `NOTES.md` saying where it came from and what matters in it.
The folder is ignored by git: never commit it or quote it at length in
tracked files; summarise in your own words instead.

## Working files

Put all working files (data folders, renders, logs, scripts, probes) in
`build/scratch/`, which is ignored by git. Do not use `/tmp`.

## Git

- Commit only when asked, except on branches where the maintainer has
  approved checkpoint commits. Never push or merge into `main` without
  approval.
- Small, focused commits with a message that says what changed and why.
- One purpose per branch. Before starting a task, and again when a task
  grows, check that it fits the branch you are on: `git branch
  --show-current`, the branch's name, its commits since `main` (`git log
  --oneline main..HEAD`) and the milestone it belongs to in
  `docs/MILESTONES.md`. If it does not fit, say so before changing
  anything and suggest a new branch (from `main` unless the work depends
  on unmerged commits); create it only when the maintainer agrees.

## Other rules

- Everything goes through GitHub, in two repositories:
  - `littlejackal/yiphop-dev` (private; the remote `origin`) has the full
    history and is where all work happens: code reaches other machines by
    pushing a branch there and pulling it.
  - `littlejackal/yiphop` (public; the remote `public`) has the issues
    (bugs and wishes; pass `-R littlejackal/yiphop` to `gh issue`) and a
    flat `main`: one commit per published version, with no development
    history. Never push a development branch, `main` included, there.
    Publish only when the maintainer asks, as one new commit whose
    parent is `public/main` and whose tree is that of `main`. Set the
    version first (CONTRIBUTING.md, "Versions"), and tag that commit
    `vMAJOR.MINOR.PATCH`: the only tags that go there, never one on a
    development commit.

- Do not write custom network clients or similar tools without asking
  first.
- Use POSIX standard utilities and the tools IRIX 6.5.22/6.5.30 have out
  of the box wherever possible; new tools are C or C++98 in `src/tools/`,
  scripts are Bourne sh as IRIX's `/bin/sh` runs it, and no new Python
  (CONTRIBUTING.md). When it is unclear whether something should be a
  script or a tool, ask the maintainer.
- Keep `docs/` current as you work: issues a later milestone has to handle
  go under that milestone in `docs/MILESTONES.md` straight away. Bugs and
  wishes are GitHub issues (labels `bug` and `enhancement`; `gh issue
  create`), and the milestone that is to fix one lists it as "Fix
  [#n](https://github.com/littlejackal/yiphop/issues/n)". An issue
  stays open until its fix is in the public repository's `main`. In the
  development repository, say "Closes issue n" in the commit or merge
  message, in words: GitHub acts on "Closes littlejackal/yiphop#n" from
  there too, which would close it early. When publishing, find them with
  `git log --grep='Closes issue'`, put "Closes #n" in the public commit,
  and comment on each issue saying how it was fixed.
- When deleting or renaming a CE file on purpose, or changing something
  across the board, update `docs/UPSTREAM.md`.
