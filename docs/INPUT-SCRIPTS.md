# Input scripts

`--input-script FILE` plays timed input into yiphop, for tests and
screenshots. It works in every build, headless included.

```bash
./build/macos-arm64/yiphop --headless --data-dir build/scratch/data \
    --input-script build/scratch/cfg.script --screenshot build/scratch/cfg.png
```

`--screenshot` saves the screen as it is when the run ends, so the last line
is usually `quit`. Add `--virtual-time` for runs that must give the same
pixels every time (time then moves 1 ms per main-loop pass, and a run takes
a fraction of a second), and `--project NAME` to open `Projects/NAME` at
start; `tests/screenshots.sh` uses both.

## Format

One action per line. A line starts with a time in milliseconds after
start-up, or with `+` and the milliseconds after the line above (`+300 tap
button 22`); lines run in time order. `#` starts a comment.

| Line | Does |
|---|---|
| `2000 tap button 11` | press button 11, release it 100 ms later |
| `2500 press button 29` | hold button 29 down |
| `2600 release button 29` | let it go |
| `3000 tap pad 12` | the same for pad 12 (`press` and `release` work too) |
| `3500 encoder 1` | turn the encoder one notch; negative turns the other way |
| `4000 key alt+m` | type a key (held 100 ms), through the keyboard map; key names as in [DESKTOP-KEYS.md](DESKTOP-KEYS.md#changing-the-keys) |
| `5000 midi 90 3c 64` | MIDI in: hex bytes, any number, as if they came from the MIDI port (works with any MIDI backend; `--midi-log FILE` writes what goes in and out) |
| `8500 screenshot a.png` | save the screen as it is at that moment (a path without spaces, from the current folder); any number in one run |
| `9000 quit` | quit (saves the workspace first, like closing the window) |

Leave about 200 ms between actions: the firmware reads input once per
frame. Start-up takes about 2–3 s before the first screen takes input.
Turn the encoder one notch per line; a larger step in one line may move
less than you expect.

## Buttons

Numbers are the firmware's (`interfaceDefs.h`).

| Button | Number | | Button | Number |
|---|---|---|---|---|
| F1–F8 (under the screen) | 0–7 | | Play | 23 |
| Instrument Parameters | 8 | | Copy | 24 |
| Perform | 9 | | Insert | 25 |
| File | 10 | | Up | 26 |
| Config | 11 | | Delete | 27 |
| Master | 12 | | Rec | 28 |
| Sample Loader | 13 | | Shift | 29 |
| Sample Playback | 14 | | Left | 30 |
| Sample Editor | 15 | | Down | 31 |
| Sample Recorder | 16 | | Right | 32 |
| Song | 17 | | | |
| Note | 18 | | | |
| Instrument | 19 | | | |
| FX2 | 20 | | | |
| FX1 | 21 | | | |
| Pattern | 22 | | | |

A held button with another: `press button 29`, then `tap button 24`, then
`release button 29` is Shift+Copy (Paste).

## Pads

The 48 pads under the screen, numbered 0–47 left to right, top row first
(four rows of twelve). They are note keys.

## Example

Config > System, then change the second item's value:

```
3000 tap button 11      # Config
3300 encoder 1          # down the left list...
3500 encoder 1
3700 encoder 1
3900 encoder 1          # ...to System
4200 tap button 32      # Right: into the items
4500 encoder 1          # second item
5000 tap button 7       # F8: Enter (edit the value)
5400 encoder 1
5900 tap button 7       # done
7000 quit
```
