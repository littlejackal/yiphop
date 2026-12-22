# Reference exports from a real Tracker

yiphop aims to be faithful to the Tracker (Original) in sound and workflow
(slight visual differences are fine). Its own
reference renders (`tests/references.sh`) only catch changes between yiphop
builds. To measure how close yiphop is to the hardware, the same projects
are exported on a real Tracker and compared with yiphop's renders.

## What to export

The four reference projects in `tests/projects/` (from Polyend's free
Tracker AE projects, [TESTING.md](TESTING.md)):

- `Bogdan Raczynski - bbopp`
- `Pete Cannon - Roller Workout`
- `TECHNOOTJE - LEGOWELT`
- `RATACID - LEGOWELT`

The comparisons in issues [#4](https://github.com/littlejackal/yiphop/issues/4) to [#9](https://github.com/littlejackal/yiphop/issues/9) were made with an earlier,
private set of projects; new exports should use these.

For each one: **Song** and **Song Stems**.

## On the Tracker

1. Note the firmware version (Config > Firmware). yiphop is based on CE
   1.2.0 beta (`docs/UPSTREAM.md`). The closest firmware to that is best;
   either way, record which one was used.
2. Copy the four project folders from the Mac's `tests/projects/` into
   `/Projects/` on the SD card, replacing any copies already there. The
   files must be byte-for-byte the ones in `tests/projects/`.
3. Put the card in the Tracker and turn it on.
4. For each project (the eight buttons under the screen are numbered 1-8
   from the left):
   1. Press **File**, then **Open** (button 2). If it asks to save the
      current project, choose **Don't Save** (button 7).
   2. Pick the project with the arrows or the encoder and press **Open**
      (button 8).
   3. Change nothing: don't edit, play or touch master settings first.
   4. Press **File**, then **Export** (button 6), then **Song** (button 1).
      Wait until it finishes; the export screen comes back.
   5. Press **Song Stems** (button 2). Wait until it finishes.
5. Turn the Tracker off and take the card out.

## Back on the Mac

Copy the card's whole `/Export/` folder to
`build/scratch/tracker-export/`, and note the firmware version next to it
(for example in `build/scratch/tracker-export/FIRMWARE.txt`).

The exports are rendered from the test projects, so they stay in
`build/scratch/` and are never committed (CLAUDE.md).

## What is compared

For each file: length, level, and the difference signal against yiphop's
render (null test, SNR), master and every stem: `compare_wav TRACKER.wav
YIPHOP.wav` (built beside yiphop, `build/<target>/compare_wav`) prints them for
one pair. Bit-identical output is not
expected: the Tracker's ARM build fuses multiply-adds and uses different
code paths in places. The differences show which parts of the engine to
look at.
