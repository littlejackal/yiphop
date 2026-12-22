# yiphop

A free music tracker for SGI IRIX 6.5, built from the source of the
Polyend Tracker Community Edition. It runs the original Tracker's features
in an X11 window, with the same screens, buttons and sound, and reads and
writes the same project files as the Tracker.

yiphop is not affiliated with Polyend.

It is a hobby project, written largely with AI coding assistants, for its
author's own music making. Please read
[VIBECODED-APPLICATION.md](VIBECODED-APPLICATION.md) before relying on
it, and [SECURITY.md](SECURITY.md) on files and networks.

## Goal

Parity with the original Tracker in sound and in workflow: the same steps
to get something done, the same audio from the same project, and project,
pattern and instrument files the Tracker itself can open. Slight visual
differences are fine. The Tracker+, the Tracker Mini and the hardware's
own features (radio, USB, firmware update, battery) are out of scope.

## Status

An early build for testers.

- **IRIX:** runs on a Tezro in an X11 window (MIT-SHM, 24-bit visual) with
  sound through the IRIX audio library; Octane next, O2 later. Built with
  MIPSpro 7.4.4; running it needs nothing beyond IRIX itself.
- **macOS:** builds for development, with SDL2 or X11 windows and SDL2
  sound.
- Opens, plays, edits, saves and exports Tracker projects. Exports match
  the hardware's closely, some bit for bit; the reverb and a few tracks
  still differ ([issues](https://github.com/littlejackal/yiphop/issues?q=label%3Abug)).
- MIDI in and out: serial MIDI on IRIX (libmd), CoreMIDI on the Mac, and
  Network MIDI 2.0 on both, which also works with the Mac's own network
  sessions ([docs/MIDI.md](docs/MIDI.md)). It sends a steady clock and follows
  an external one. A real keyboard works through a USB
  adapter on the Mac; other gear is untested
  ([milestone M6](docs/MILESTONES.md)).
- Not yet tested: the Octane and O2 ([M7](docs/MILESTONES.md)).

Expect bugs, and back up projects before opening them here.

## Building

On a Mac with [Homebrew](https://brew.sh):

```bash
brew install pkg-config sdl2-compat libx11 libxext   # libx11, libxext: optional
make -j8
./build/macos-arm64/yiphop
```

On IRIX 6.5 with MIPSpro 7.4.4 and GNU make (`gmake`, from SGI Freeware or
SGUG; BUILDING.md also covers building without git or GNU make):

```bash
gmake -j4
./build/irix-n32/yiphop
```

[docs/BUILDING.md](docs/BUILDING.md) covers every platform and the build
options; `yiphop --help` lists the command-line options.

## Using it

- **Folders:** everything you work with is in `~/Documents/Y/`:
  `Projects/` (copy projects from a Tracker's card there), `Samples/`,
  `Exports/` (rendered WAVs) and `MOD/` (MOD and IT files). Settings, the System files and the open project's working
  copy are in the hidden data folder `~/.yiphop`, which stands in for the
  rest of the Tracker's SD card. To use other folders, edit the
  `folders.` lines in `~/.yiphop/.config.set` and restart; Config >
  System > Folders shows the folders in use.
  `--data-dir PATH` uses another data folder, with its own `Projects/`
  and `Samples/` unless its settings say otherwise. Your home folder also
  shows as Home in the file browsers.
- **Keys:** the keyboard's four letter rows are the 48 pads, the function
  keys the buttons under the screen, Alt (Option on the Mac) with a
  letter the mode buttons, and the mouse wheel the encoder. The window shows a panel laid out like
  the Tracker's front with each key on its control, and the controls can
  be clicked. [docs/DESKTOP-KEYS.md](docs/DESKTOP-KEYS.md) has the full
  table; the keys can be changed in `.config.kbd` in the data folder.
- **Logs:** yiphop keeps a log in `Logs/` in the data folder; a
  crash adds a report there. Please send them with a bug report.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md): what is in scope, the rules for
the code (Tracker file compatibility, C++98 for MIPSpro, audio that must
not change by accident) and how to run the tests
([docs/TESTING.md](docs/TESTING.md)).

## Documentation

| | |
|---|---|
| [BUILDING.md](docs/BUILDING.md) | building on macOS and IRIX |
| [DESKTOP-KEYS.md](docs/DESKTOP-KEYS.md) | keyboard and mouse |
| [TESTING.md](docs/TESTING.md) | test projects, `make check` |
| [INPUT-SCRIPTS.md](docs/INPUT-SCRIPTS.md) | scripted input for tests |
| [MILESTONES.md](docs/MILESTONES.md) | the plan and TODO log |
| [HISTORY.md](docs/HISTORY.md) | finished milestone items: what was done and why |
| [UPSTREAM.md](docs/UPSTREAM.md) | how yiphop follows Tracker CE |
| [IRIX-TOOLCHAIN.md](docs/IRIX-TOOLCHAIN.md) | MIPSpro and IRIX notes |
| [BENCHMARKS.md](docs/BENCHMARKS.md), [OPTIMIZATION.md](docs/OPTIMIZATION.md) | performance |
| [TRACKER-REFERENCES.md](docs/TRACKER-REFERENCES.md) | comparing with a real Tracker's exports |
| [VIBECODED-APPLICATION.md](VIBECODED-APPLICATION.md), [SECURITY.md](SECURITY.md) | what to expect: maintenance, security |

## License

yiphop is distributed under the Polyend Tracker Community Edition License
(MIT License with Wholesale Commercial Clone Restriction) in [LICENSE](LICENSE).
[NOTICE.md](NOTICE.md) lists the third-party components and their
licenses. "Polyend" and "Polyend Tracker" are trademarks of Polyend Sp.
z o.o.; yiphop uses them only to say where its source comes from and which
files it can read and write.
