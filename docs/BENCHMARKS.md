# Benchmarks

`tests/bench.sh` measures what the display does in a few scripted sessions,
so that a change can be shown to do less work, and how long that work takes
on a given machine. The goal is the SGI: numbers from an Octane or Tezro
are the ones that count, and the Mac's only show the direction.

```sh
tests/bench.sh                  # this build, drawing directly vs. through display lists
tests/bench.sh HEAD~1 .         # an older commit against the working tree
RUNS=9 PROJECTS="chopbrk|boc triangle" tests/bench.sh
VIDEO=x11 tests/bench.sh        # include showing the frames in a window
```

## How it works

- **Same work every run.** The sessions in `tests/bench/*.script` run on
  virtual time, which stands still while the display works. Every run of one
  configuration draws exactly the same frames, however fast the machine is.
- **Counts.** `YIPHOP_BENCH=1` makes the program print one `bench` line at
  exit. Its counts don't depend on the machine, so they compare exactly even
  on the Mac:

  | measure | meaning |
  |---|---|
  | `frames` | new frames rendered (shown, with a window) |
  | `composed` | frames composed directly (the M4 path) |
  | `lists_built` | controls built into display lists |
  | `controls_direct`, `controls_lists` | controls drawn into composed boxes, each way |
  | `pixels_composed` | area of the boxes composed |
  | `pixel_writes` | pixels written or blended by the renderer (overdraw included) |
  | `ft812_calls` | FT812 API calls (see `YIPHOP_FT812` for which control makes them) |

- **Times.** These are wall-clock times of the display's stages, in ms, with
  the median and range over `RUNS` runs. `draw` is the total: `display`
  (cDisplay's work: building, composing, measuring) plus `render` (rendering
  display lists into the frame) plus `present` (showing the frame).
  `cpu_user` and `cpu_sys` cover the whole process, including start-up and
  the audio engine, which are the same in every configuration.
- **Configurations.** A configuration is a git revision, or `.` for the
  working tree. Add `:lists` to draw with `--draw lists`, which builds every
  control into a display list and renders it as before M4, while ported
  controls write their lists through DisplayListCanvas. In the same binary,
  `.` against `.:lists` is the direct path against the old pipeline. A
  revision other than `.` must include `YIPHOP_BENCH`.
- The projects come from `tests/projects` ([TESTING.md](TESTING.md)). The
  default is now Bogdan Raczynski - bbopp and Pete Cannon - Tracker
  Hardcore, from Polyend's free Tracker AE projects. The results below
  were measured on an earlier, private set of projects (Lien Debt and
  Vision Therapy, Legowelt, Tele, Jungle Book), so compare new runs with
  each other, not with them. Nothing rendered from the projects is
  committed; the numbers below are only summaries.

## The sessions

| session | what it does |
|---|---|
| `tour` | every mode screen, 1.5 s each, stopped |
| `pattern-play` | pattern screen, 20 s of playback |
| `song-play` | song screen, 20 s of playback |
| `pattern-edit` | pattern screen, stopped: 40 steps down, 10 encoder turns, 40 up |

## Results

### 2026-12-20, M4 after the tracker and song grid ports (Mac, Apple M1 Pro)

`tests/bench.sh` (5 runs, headless, Legowelt - Tracker Demo). Times in ms,
medians:

| session | `draw`, direct | `draw`, lists | `pixel_writes`, direct | `pixel_writes`, lists | `ft812_calls`, direct | `ft812_calls`, lists |
|---|---|---|---|---|---|---|
| tour | 37.4 | 51.8 | 41.6 M | 50.6 M | 5,613 | 40,161 |
| pattern-play | 181.6 | 432.1 | 146.5 M | 341.5 M | 1,456 | 185,977 |
| song-play | 225.9 | 379.9 | 203.4 M | 337.6 M | 1,456 | 216,331 |
| pattern-edit | 93.0 | 136.7 | 85.6 M | 121.9 M | 1,456 | 99,050 |

Drawing directly takes 28–58% less time and writes 18–57% fewer pixels.
The direct path still composes more frames than the list path shows (470
against 385 in song-play): the list path drops a frame whose list is the
same as the last one's, while the direct path composes every change. It also
redraws large boxes: about 55% of the screen per frame in pattern-edit.
Both are candidates for the next optimizations.

Skipping identical frames (2026-12-20): a control drawn directly is
fingerprinted when rebuilt (a hash of its Canvas calls), and one that
rebuilds to the same picture is not drawn again. The direct path now
composes as many frames as the list path shows. Median of 5 runs, the
commit before against this one, on the Mac (draw in ms):

| session | frames | `draw` | `pixel_writes` |
|---|---|---|---|
| pattern-edit | 210 → 167 | 89.7 → 53.3 | 79.9 M → 47.7 M |
| pattern-play | 419 → 418 | 179.2 → 182.6 | 140.8 M → 139.9 M |
| song-play | 470 → 385 | 225.5 → 131.2 | 197.6 M → 112.2 M |
| tour | 103 → 86 | 35.2 → 19.3 | 35.9 M → 21.5 M |

(Rows fixed 2026-12-20: tour and pattern-edit were swapped in this table
and the next.) Fingerprinting costs under 1 ms a session (`build`). Pattern-play gains
nothing: every frame there shows a new playhead position.

Redrawing only changed tiles (2026-12-20): a control covering a sixth of
the screen or more also keeps a fingerprint per 32 x 16 tile (the calls
whose conservative box touches the tile, and the state they were made
in), and only the tiles whose fingerprint changed are drawn again.
Against the commit before:

| session | `pixels_composed` | `draw` | `pixel_writes` |
|---|---|---|---|
| pattern-edit | 25.4 M → 13.3 M | 52.9 → 42.3 | 47.7 M → 31.9 M |
| pattern-play | 65.2 M → 43.8 M | 178.2 → 148.7 | 139.9 M → 105.0 M |
| song-play | 49.6 M → 4.7 M | 128.7 → 19.0 | 112.2 M → 12.1 M |
| tour | 14.4 M → 5.7 M | 18.6 → 14.9 | 21.5 M → 12.8 M |

The tile fingerprints cost about 1 ms a session more (`build`). Against
the display-list path at the start of M4 (pattern-play 432.1 ms,
song-play 379.9 ms), drawing now takes 66% and 95% less time.

Since 2026-12-20 each session runs on two projects by default, Legowelt -
Tracker Demo and Tele Completed Proj, with a table per session and
project (`PROJECTS="a|b"` picks others, `PROJECT=name` one).

### 2026-12-20, M4 at ddcc41f on the Tezro (4 x 700 MHz R16000, IRIX 6.5)

`RUNS=3 tests/bench.sh` on the SGI (headless, MIPSpro `-O2`, clean build),
both projects. `draw` in ms, median of 3 (the ranges are within 1%):

| session | project | frames | `draw`, direct | `draw`, lists | change |
|---|---|---|---|---|---|
| tour | Legowelt | 86 | 463.4 | 1242.2 | −63% |
| pattern-play | Legowelt | 424 | 3397.3 | 9179.5 | −63% |
| song-play | Legowelt | 390 | 598.3 | 8322.0 | −93% |
| pattern-edit | Legowelt | 167 | 1008.1 | 2890.8 | −65% |
| tour | Tele | 73 | 423.4 | 816.6 | −48% |
| pattern-play | Tele | 410 | 3914.9 | 9099.2 | −57% |
| song-play | Tele | 303 | 417.1 | 4326.1 | −90% |
| pattern-edit | Tele | 160 | 1141.1 | 2646.5 | −57% |

On the SGI the direct path's gain is larger than on the Mac. Pattern-play
goes from about 21.6 ms a frame to 8–9.5 ms, and song-play from about
21 ms to 1.4–1.5 ms. The counts (frames, pixels, FT812 calls) are the same
as on the Mac.

What is left is composing: in pattern-play `compose` is 94% of `draw`,
about 14 M pixels/s (44.6 M pixels in 3.2 s). Building and measuring
controls cost little (2–3%). `present` (60–75 ms a session) is the copy to
the null video backend, about the same on both paths.

The Tele playback sessions (pattern-play, song-play) show about 15.8 s of
system CPU, against 0.3–0.7 s for the other sessions, on both paths alike.
It is not the display; to be looked into.

## High watermark projects (2026-12-21)

The bench uses the most taxing sample projects, measured on the Mac at
34f1201 over all 25 in `tests/projects`:

- **Drawing:** the pattern-play session's compose time. Bogdan Raczynski -
  Lien Debt is far ahead: 101 M pixels composed in 251 ms, against
  Stazma - The Naive Mind 156 ms, Legowelt 107 ms, Tele 93 ms, and as
  little as 35 ms (Sam Slater - To Know a Vale).
- **Sound:** CPU time of `--render song` per second of song. Lightbath -
  Vision Therapy is the heaviest at 0.87% of a Mac core (Barker -
  Polystart 0.72%, Legowelt 0.36%, the lightest). These are whole-song
  averages; a dense passage can cost more, and a peak measure is to come.

Earlier tables (Legowelt and Tele) are not comparable with later ones.

### 2026-12-21, M5 at 426f5eb on the Tezro (4 x 700 MHz R16000)

`RUNS=3`, Bogdan Raczynski - Lien Debt, 366d67c (M5's audio thread, before
the compose work) against 426f5eb (plain-state text rows, one-pass
gradients, glyph rows read straight from RAM_G). Medians in ms; the counts
are the same in both (pixel writes differ only by the version text).

| session | frames | compose 366d67c | compose 426f5eb | change |
| --- | --- | --- | --- | --- |
| pattern-edit | 161 | 901.2 | 704.7 | −22% |
| pattern-play | 411 | 3337.4 | 2355.1 | −29% |
| song-play | 307 | 281.8 | 231.4 | −18% |
| tour | 74 | 310.1 | 227.2 | −27% |

Pattern-play composes in 5.7 ms a frame, down from 8.1 ms. Lightbath -
Vision Therapy at 426f5eb (older builds crash on it, B9): compose 685.7
(pattern-edit), 2281.1 (pattern-play), 185.3 (song-play), 181.8 (tour).

### 2026-12-21, audio thread with dmedia on the Tezro

Headless with `--audio dmedia`, Legowelt pattern-play for 30 s,
`YIPHOP_TIMING=1`; `YIPHOP_STALL_MS=40` slows every frame by 40 ms.

| audio thread | stall | dry passes a second | lock held max |
| --- | --- | --- | --- |
| on | 0 | 0 | 5.0 ms |
| off | 0 | 0 | — |
| on | 40 ms | 0 | 17.6 ms |
| off | 40 ms | 10–15 | — |

IRIX gives the lock priority inheritance and the thread its raised
priority. Heard on the machine: clean with the thread, dropouts without.

### 2026-12-21, SpeedShop and perfex profile of playback on the Tezro (521c34c)

The first profile with SpeedShop 1.4.6. Tele Completed Proj, pattern
screen, 60 s of playback after loading, in real time with the window on
the Tezro's own display (`--video x11 --audio dmedia`, MIT-SHM, 40 ms audio
latency); the plain `-O2` build. Experiments: `ssrun -fpcsampx`
(1 ms PC samples, user time), `ssrun -usertime` (call stacks every 30 ms,
user and system time) and `perfex -a -y -mp`. The screensaver came on
briefly during the perfex run (a separate process; our counts exclude it).

Overall: yiphop used about a quarter of one CPU (17.5 s of 72 s in
`usertime`), with 1–2 dropouts per run, at start-up. `YIPHOP_TIMING`:
the main loop sleeps 72–78% of each second, about 20 frames a second.

Where the time goes (`usertime`, inclusive, share of all yiphop's CPU):

| Part | Share |
| --- | --- |
| Main thread | 60.5% |
| – tracker update and compose (`cDisplay::update`) | 27% |
| – – the pattern grid (`cTracker::draw`) | 21% |
| – – text (`String2Bitmaps` → `glyph`) | 12.5% |
| – present (`X11Window::draw`) | 24% |
| – – `X11Window::convert` (ARGB to the visual's format) | 16.6% |
| Audio thread (`HostAudioThread run`) | 34% |
| – audio graph (`AudioStream::update_all`) | 16% |
| – envelopes (`envelopeGenerator`) | ~5% |
| **The clock: `gettimeofday`, anywhere** | **11.5%** |

Exclusive, by 1 ms PC sampling (user time only): `convert` 23%,
`lumRowPlain` (glyph rows) 9%, `Ft812Renderer::clear` 8%, `memcpy` 6%,
`drawBitmap` 6%, `X11Window::draw` 5%, `fillSpan` 3.5%,
`String2Bitmaps` 3.5%, `segmentDistance` 3%. All the audio DSP together
is under 6%.

The clock: `HostTimer::micros()` and `millis()` call `gettimeofday`, a
system call on IRIX. Most calls come from the envelope generators
(`elapsedMicros` in `elapsedMillis.h`, several per voice per block), then
the tracker loop (`Tracker.cpp` 124) and the audio thread's `nowUs`. In
PC sampling (user time only) it is 3%, so most of its cost is in the
kernel.

perfex (whole run): 1.07 graduated instructions per cycle (peak 4);
L1 data hit rate 96.3%, L2 92.5%; "time accessing memory" 49%. Memory
stalls are about half the time: work on fewer bytes per frame (fewer
passes over the frame, the frame in the visual's own format) should pay
more than shaving arithmetic.

Experiment files: `build/scratch/prof/` on the Tezro.

### 2026-12-21, the clock from the cycle counter (5857e63) on the Tezro

`hostClockUs()` reads the mapped hardware cycle counter (0.14 us a read)
instead of `gettimeofday` (a system call, 2.3 us). The same Tele playback
as above, without a profiler, `timex`, two runs of each build alternated
(screensaver off):

| Build | real | user | sys | user + sys |
| --- | --- | --- | --- | --- |
| before (521c34c), run 1 | 72.6 s | 20.36 s | 2.77 s | 23.13 s |
| after (5857e63), run 1 | 72.6 s | 19.93 s | 1.43 s | 21.36 s |
| before, run 2 | 72.6 s | 20.36 s | 2.71 s | 23.07 s |
| after, run 2 | 72.6 s | 19.96 s | 1.49 s | 21.45 s |

7.4% less CPU in all, system time about halved; one dropout per run in
both (at start-up). The `usertime` profile had put the clock at 11.5%:
its 30 ms call-stack samples overstate short system calls, so compare
builds with `timex`, not with profiles. Audio references and screenshots
match on the Tezro.

### 2026-12-21, XBGR conversion two pixels at a time (2e1df9b) on the Tezro

`X11Window::convert` at scale 1 now uses `x11ConvertRow32`: the Tezro's
24-bit visual is XBGR (red mask 0xff), MSB-first like the CPU, so each
pixel is a red/blue swap, done two pixels per 64-bit word. Micro
benchmark, a full 800x480 frame: 4.35 ms -> 2.40 ms. In yiphop (Tele
playback, `timex`, `YIPHOP_TIMING`, alternated, screensaver off), against
a876837:

| Build | user | sys | user + sys | convert per draw |
| --- | --- | --- | --- | --- |
| before, run 1 | 19.87 s | 1.49 s | 21.36 s | 0.95 ms |
| after, run 1 | 18.75 s | 1.49 s | 20.24 s | 0.63 ms |
| before, run 2 | 20.16 s | 1.54 s | 21.70 s | 0.93 ms |
| after, run 2 | 18.71 s | 1.48 s | 20.19 s | 0.62 ms |

6.1% less CPU in all; converting a draw takes a third less time. With
the clock change, playback uses 12.6% less CPU than at 521c34c
(23.1 s -> 20.2 s). Screenshots match on the Tezro (they do not use the
X11 path; the conversion is checked against the old loop by a separate
test, `build/scratch/convtest`).

### 2026-12-21, cached L4 text blends (30b6c51) on the Tezro

Partly transparent glyph edges now reuse the blend for the last
background per texel value (exact). On the Mac, 20 s of Tele pattern
playback: 1.47 million cache hits, 166,000 misses (90% hits). On the Tezro,
against 2e1df9b, alternated, screensaver off:

| Build | user | sys | user + sys | tracker (main loop) |
| --- | --- | --- | --- | --- |
| before, run 1 | 19.11 s | 1.50 s | 20.61 s | 97 ms/s |
| after, run 1 | 18.23 s | 1.47 s | 19.70 s | 89 ms/s |
| before, run 2 | 18.87 s | 1.52 s | 20.39 s | 96 ms/s |
| after, run 2 | 18.48 s | 1.51 s | 19.99 s | 91 ms/s |

About 3% less CPU in all (runs vary by about 1.5%), 7% less time in the
tracker's update and drawing. Screenshots match on the Mac and the Tezro.
Next in the same profile: clears (`memset`, mostly the stencil clear,
9.9%, and the colour clear, 7.5%).

### 2026-12-21, lazy colour clears (98cb9f9) on the Tezro

Each dirty box was cleared to the background and then mostly painted
over by the pattern grid's opaque rectangle; clears are now filled per
row just before drawing, and only around an opaque span. Against
f875db2, alternated, screensaver off:

| Build | user | sys | user + sys | tracker (main loop) |
| --- | --- | --- | --- | --- |
| before, run 1 | 18.52 s | 1.51 s | 20.03 s | 91 ms/s |
| after, run 1 | 17.93 s | 1.50 s | 19.43 s | 84 ms/s |
| before, run 2 | 18.34 s | 1.52 s | 19.86 s | 89 ms/s |
| after, run 2 | 17.92 s | 1.51 s | 19.43 s | 84 ms/s |

About 2.5% less CPU in all, 7% less time in the tracker's update and
drawing. Screenshots match on the Mac and the Tezro. The stencil clear
(`memset`, about 1% inclusive in the call-stack profile) was left as is.
Since the morning (23.1 s): 16% less CPU.

### The synthetic stress project

`yiphop --data-dir DIR --make-stress-project "yiphop Stress"` (undocumented)
writes a project made only to load the system: every step of the 8 tracks
plays a note at 400 BPM; the 48 instruments cycle through the granular,
wavetable, slice and ping-pong engines with the filter, overdrive, bit
crusher, both sends and every envelope and LFO on; each step carries two
per-voice effects (LFOs, roll, slides, arpeggio, random note); the song
alternates 4 patterns of 64 steps. It is generated, so it can be shared and
committed, unlike `tests/projects/`. Play it with the undocumented
`--prjdbgfixvol`, which keeps yiphop's own output at -40 dB (not silent)
without touching the system level; the engine does all its work as usual.

First look, Mac, 28 s headless with SDL sound, pattern playback
(`tests/bench/pattern-play.script`): user CPU 2.43 s against Tele's 1.48 s
(1.6x), no dropouts.

### 2026-12-21, the stress project on the Tezro (e57aaeb)

Windowed on the Tezro, 72 s, `--prjdbgfixvol`, `timex`:

| Project | user | sys | frames/s | tracker | panel | present (ms per s) |
| --- | --- | --- | --- | --- | --- | --- |
| Tele | 18.17 s | 1.58 s | 20 | 96 | 3 | 81 |
| yiphop Stress | 66.98 s | 1.34 s | 24 | 331 | 128 | 525 |

The main thread is saturated (about 985 ms of work per second); audio
held up (1 dropout, as with Tele). The files it generates are identical
on the Mac and the Tezro.

`ssrun -fpcsampx` (56.7 s of samples): presenting over 40%
(`X11Window::convert` 22.8%, `memcpy` 10.2%, and `X11Window::draw` 8.2%,
which is its loop comparing the frame with the last one sent; the
`memcpy` is mostly the copy of the changed area into that last frame),
drawing about 35% (`fillSpan` 13.3%, the L4 text row 8.1%,
`drawBitmap` 4.1%, `plot` 3.8%, `drawRect` 3.7%, `segmentDistance`
2.2%), the audio engine under 10% (the state-variable filter 1.9%,
reverb 1.1%).

### 2026-12-21, compare-and-copy (81bcc67) on the stress project

Against 1720637, alternated, Tezro, stress project:

| Build | user + sys | frames/s | tracker | present (ms per s) | present per frame |
| --- | --- | --- | --- | --- | --- |
| before, run 1 | 68.44 s | 24 | 328 | 528 | 22.0 ms |
| after, run 1 | 68.29 s | 25 | 338 | 514 | 20.6 ms |
| before, run 2 | 68.39 s | 24 | 330 | 526 | 21.9 ms |
| after, run 2 | 68.14 s | 25 | 338 | 517 | 20.7 ms |

With the main thread saturated, total CPU stays the same (it draws more
frames instead), so the measure is the time per frame: presenting
takes about 6% less, and the frame rate rises from 24 to 25. Smaller than
the profile suggested: on this project nearly all of each changed box
really changes, so most of the copy is still needed.

### 2026-12-21, frames in the X visual's pixel order (7b99c5b)

The renderer keeps red and blue exchanged on the Tezro's XBGR visual, so
presenting copies rows instead of converting them. On the Tezro the window
(`xwd`) matches the frame in all 1,126,400 pixels. Against 18701aa,
alternated, Tezro:

| Build | user + sys | frames/s | tracker | present (ms per s) | present per frame |
| --- | --- | --- | --- | --- | --- |
| stress, before, run 1 | 68.20 s | 24 | 338 | 513 | 21.4 ms |
| stress, after, run 1 | 66.70 s | 28 | 371 | 448 | 16.0 ms |
| stress, before, run 2 | 68.09 s | 25 | 340 | 510 | 20.4 ms |
| stress, after, run 2 | 66.65 s | 28 | 373 | 450 | 16.1 ms |
| Tele, before | 19.89 s | 20 | 96 | 82 | 4.1 ms |
| Tele, after | 18.65 s | 20 | 98 | 63 | 3.2 ms |

Presenting takes about 22% less per frame. The stress project's frame
rate rises from 24 to 28 (still saturated, so it draws more frames
rather than using less CPU). Tele, which is not saturated, uses 6% less
CPU (19.9 to 18.7 s).

### 2026-12-21, the key panel per control (844e0b0), Tezro

The stress project lights 16 pads per draw (8 tracks, one off and one
on each); the panel used to redraw the box around all of them, nearly
the whole pad grid. With a box per control, on the Tezro (under
`ssrun -fpcsampx`, so a little slower than a plain run):

| Build | frames/s | tracker | panel | present (ms per s) | panel per frame | idle |
| --- | --- | --- | --- | --- | --- | --- |
| before (panel from 1720637) | 24–28 | 371 | 128 | 448 | 5.3 ms | none |
| 844e0b0 (after) | 48 | 364 | 56 | 378 | 1.2 ms | 205 ms per s |

The panel figure before is from the run at 1720637 (24 frames/s); the
others are from 7b99c5b's A/B. The main thread is no longer saturated: it sleeps about a fifth of the
time, and the frame rate rises from 28 to 48.

In that profile `fillSpan` is 13.4% of the CPU, 11% on one line: the
opaque fill loop `p[i] = c`, which MIPSpro already unrolls into four
`sw` per pass. Every fill on this project is opaque (about 590 pixels per
span; 281,000 pixels per frame, 221,000 distinct), so the loop is bound
by memory, not by instructions: the frame (4.5 MB), the last-sent frame
and the shared-memory image together are three times the R16000's 4 MB
second-level cache.

### 2026-12-21, comparing with the window's image (a71df26), Tezro

Where the image holds the frame's pixels, it is the record of what the
window shows, so the separate 4.5 MB copy of the last frame sent is
gone. Against bbe575e, alternated, stress project:

| Build | user + sys | frames/s | tracker | present (ms per s) | present per frame | idle (ms per s) |
| --- | --- | --- | --- | --- | --- | --- |
| before, run 1 | 55.80 s | 51.1 | 365 | 366 | 7.16 ms | 222 |
| after, run 1 | 49.24 s | 57.4 | 348 | 270 | 4.71 ms | 331 |
| before, run 2 | 56.04 s | 50.0 | 367 | 369 | 7.38 ms | 217 |
| after, run 2 | 49.51 s | 57.1 | 349 | 270 | 4.72 ms | 330 |

Presenting takes about 35% less per frame, and the whole run 12% less
CPU while drawing 14% more frames. Drawing gains too: tracker time per frame
falls from about 7.2 to 6.1 ms (15%), with one 4.5 MB buffer fewer
competing for the cache.

### 2026-12-21, profile of a71df26 on the Tezro

Stress project: 57 frames/s, tracker 356, panel 55, present 275 ms per
second, idle 316 ms per second. Tele: 20 frames/s, tracker 95, panel 1,
present 42 ms per second, idle 853 ms per second.

Stress project, `ssrun -fpcsampx` (exclusive) with callers from
`ssrun -usertime`:

| Where | Share |
| --- | --- |
| Text: `lumRowPlain` (L4 glyph rows), `drawBitmap`, `glyph` | 15.0 + 8.2 + 0.9% (glyph inclusive 17.6%) |
| `memcpy`, nearly all in `X11Window::draw` copying changed spans into the image | 14.4% |
| `fillSpan`, 8.4 of 10.7 points (usertime) from the pattern's full background rectangle (`cTracker::backgroundDivider`, tracker.cpp 389) | 13.8% |
| `X11Window::draw` itself: the comparison | 7.9% |
| Rounded corners and lines: `segmentDistance`, `plotCoverage`, `drawLine` | 4.3 + 1.7 + 1.0% |
| `plot`, `gradient`, `drawRect`, `clipBox` | 4.3 + 4.1 + 3.6 + 1.4% |
| Audio (reverb, saturation, filters, RMS) | under 5% |

Presenting is now about 22% (copy and comparison), drawing about 60%.
On Tele the main thread is idle 85% of the time.

### 2026-12-21, drawing straight into the shared image (5da8b2b), Tezro

The same build both ways: `YIPHOP_NO_SHARED_FRAME=1` for the old path.
Xsgi's own CPU time (from `ps`, whole seconds) was 0 to 3 s per run
either way.

| Project, path | user + sys | frames/s | tracker | present (ms per s) | present per frame | tracker per frame |
| --- | --- | --- | --- | --- | --- | --- |
| stress, old, run 1 | 49.56 s | 57.5 | 349 | 269 | 4.69 ms | 6.07 ms |
| stress, new, run 1 | 46.23 s | 54.8 | 416 | 155 | 2.84 ms | 7.59 ms |
| stress, old, run 2 | 49.08 s | 57.5 | 347 | 265 | 4.60 ms | 6.03 ms |
| stress, new, run 2 | 46.34 s | 54.4 | 414 | 155 | 2.84 ms | 7.61 ms |
| Tele, old, run 1 | 17.18 s | 20.1 | 95 | 42 | 2.11 ms | 4.73 ms |
| Tele, new, run 1 | 16.51 s | 20.3 | 104 | 22 | 1.10 ms | 5.12 ms |
| Tele, old, run 2 | 17.23 s | 20.1 | 93 | 42 | 2.10 ms | 4.63 ms |
| Tele, new, run 2 | 16.53 s | 20.2 | 106 | 22 | 1.09 ms | 5.25 ms |

Presenting takes 40 to 48% less per frame, but drawing takes 10 to 25%
more: the renderer now writes into memory the X server reads after each
frame (on another CPU), which likely costs cache traffic, and the
shared segment may use smaller pages than the heap. On balance the
whole run uses 6% less CPU on the stress project and 4% less on Tele,
so the change stays; the drawing slowdown is worth a look.
