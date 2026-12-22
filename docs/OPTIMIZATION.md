# Optimization for the SGI

Ideas for making yiphop run well on slower SGI hardware: Octane
(R10000/R12000, 250–400 MHz) first, then Tezro (R16000, ~700 MHz). They
started as a review of the code before any profiling; since then the
Tezro has been profiled with SpeedShop and perfex
([BENCHMARKS.md](BENCHMARKS.md)), and the ideas below are marked
**Done** (with the commit) or still open. Profile before picking the next
one, and record the result in BENCHMARKS.md.

The ideas are ordered from quick wins to large rewrites. Every change must
still pass `tests/references.sh check` (audio, bit-exact) and `make check`
(screenshots).

## Where things stand

The first profiles of playback on the Tezro found the clock (11.5% of
CPU), converting frames for X11 (17–23%), text (12.5%) and clears (8%)
on top. All four are done: the cycle-counter clock (`65bc0b9`), frames
drawn in the window's pixel order straight into the shared image
(`7b99c5b`, `5da8b2b`), cached text blends (`30b6c51`) and lazy clears
(`98cb9f9`). Denormal floats trapping to the kernel were the Tele
project's system CPU (`9e3a92e`). Audio runs on its own thread
(`72246be`). The latest profile is led by text, `fillSpan` (mostly the
tracker's background rectangle), copying to the window, comparing frames
and rounded corners. Audio DSP is a small share: leave it alone for now.

## What made it slow (before the work above)

- **One thread.** `HostMain.cpp` runs the events, then `tracker->update()`,
  then audio (`room()` blocks of 128 samples), then rendering and
  presenting. A frame that takes longer than the audio latency causes an
  underrun.
- **The rasterizer works per pixel.** `Ft812Renderer.cpp`:
  - `drawLine` computes float `segmentDistance` for every pixel of the
    line's bounding box.
  - Glyphs (all the text) call `plot()` per pixel, and `plot()` re-checks
    the alpha, stencil and blend state each time.
  - `gradient` draws up to three full-width bitmap passes with general
    blending.
  - Rounded corners and points use `sqrtf` per pixel. `sqrt.s` on the
    R10K is slow and not pipelined.
- **Large redraws.** About 55% of the screen is redrawn per frame while
  editing a pattern, and the big grids redraw whole when one row scrolls.
- **Presenting.** `X11Window::convert` converts each box from ARGB, then
  every frame calls `XShmPutImage` and `XSync`. A comment in the code says
  a full 1280×880 frame took ~95 ms on IRIX.

## Tier 1: quick wins (small effort, low risk)

1. *Open.* **Compiler flags** (`OPT` for irix-n32, which is `-O2` today). Try
   `-O3 -r12000 -OPT:Olimit=0`, then add `-LNO:prefetch=2`, then add `-IPA`
   (at both compile and link; build time rises). `-r12000` scheduling
   still runs on the R10K and R16K. Give the display and the audio
   separate flags in GNUmakefile, because:
   - Float-reordering options (`-OPT:roundoff=2/3`, `IEEE_arithmetic=3`,
     `-Ofast=ip30`, which implies `roundoff=3`) can change audio samples.
     Keep the audio files at `-OPT:roundoff=0:IEEE_arithmetic=1`. The
     renderer can use the more aggressive options if the screenshots
     still match.
   - Check `-TARG:madd` against the references as well.
2. *Open.* **Stop the per-frame `XSync`.** Use two SHM images, alternate between
   them, and wait for an `XShmCompletionEvent` (`send_event=True`) before
   reusing one. That replaces a full round trip each frame. Over remote X
   (no SHM), `XFlush` is enough.
3. *Superseded* by the audio thread (item 14). **Pump audio during long frames** (the middle ground before
   threading). Call a `pumpAudio()` that fills `audio->room()` between
   boxes in present and between controls in compose. Long frames then
   stop starving the buffer. This doesn't change the audio itself: the
   same blocks are rendered in the same order.
4. *Partly done:* a frame's boxes are merged by least growth beyond 8
   screen boxes and 16 panel boxes. **Merge present boxes by cost.** Each `XShmPutImage` has a fixed
   server cost. When boxes are close together, send their union instead.
5. *Open.* **Check that the helpers inline.** The DSP helpers in `dspinst.h` are
   already `static inline`, and n32 has native 64-bit `dmult`, so leave
   the int64 maths alone. Without `-IPA`, check in `dis` output that
   `mul8`, `plot` and `blendChannel` inline into the loops.

## Tier 2: medium (one control or primitive at a time)

6. **Done** for text and rectangles (`59603ec`, `34f1201`, `3f8c72d`,
   `30b6c51`). **Hoist the state checks out of `plot()`.** Check `plainState()` once
   per glyph, span or line. Then run straight loops on row pointers
   (`a==0` skip, `a==255` store, else the existing blend rounding). For
   L4 glyphs, decode two pixels per source byte. Blend R and B together
   with the `0x00FF00FF` mask trick only if the rounding stays identical.
7. *Open.* **Lines: scan only near the line.** Horizontal and vertical lines
   (most of the UI) become `fillSpan` or column fills. Diagonals walk the
   major axis and cover ±(r+1) pixels. The same `segmentDistance` gives
   the same pixels, since pixels outside already get zero coverage.
8. *Open*, and now a visible share of the profile. **Corners and points from a table.** Use float maths only in the four
   corner squares. Cache the coverage masks per radius or point size,
   computed with the same expression.
9. **Done** (`4ebf584`, one pass). **Draw gradients directly.** Most are vertical: one colour per row,
   then `fillSpan`. Keep the bitmap passes as a fallback where the
   pixels would differ.
10. **Done** in M4 as changed tiles and skipped identical frames. **Redraw only the rows that changed in the grids** (already in
    [MILESTONES.md](MILESTONES.md), M4). Tracker and song grids report
    changed rows, or keep a cached copy that scrolls with `memmove`, and
    only the new rows and the old and new playhead rows are redrawn.
    Together with "skip composing an identical frame" (also M4), this is
    the largest display saving.
11. *Open* (denormals done, `9e3a92e`). **Hot audio paths.** Check that `powf` and `sinf` run only for
    tables and at note rate, never per sample. Keep float-to-int
    conversions out of the inner loops where the order of operations
    allows it. Make no arithmetic changes: the references must stay
    bit-exact.
12. *Open.* **Cache layout.** The 1.5 MB framebuffer is about the size of the L2
    cache. Align the frame and SHM to 128 bytes, and keep per-voice state
    compact.

## Tier 3: large rewrites

13. **Done** (`7b99c5b`, `5da8b2b`): the renderer draws straight into the
    shared image in the visual's order. **Write the framebuffer in the visual's format.** If the visual's
    masks match (check `red_mask` and the others on Impact and VPro;
    SGI visuals are often XBGR), put the compositor's frame in the SHM
    segment and remove `convert` entirely. Tests would convert back to
    ARGB for the hashes.
14. **Done** (`72246be`), with one lock standing for the Tracker's masked
    interrupt rather than a command ring. **A separate audio thread** (`sproc` or pthreads). The engine and
    sequencer tick in the audio thread, the UI sends commands through an
    SPSC ring (with `__synchronize()` barriers), and the playhead and
    meters are double-buffered back to the UI. Give the thread a
    non-degrading priority (`schedctl NDPRI`, needs privilege) and pin
    it with `runon` on multi-CPU machines. A single-CPU Octane gains
    isolation but no throughput. `--render` stays single-threaded, so
    the references are unaffected. This is the biggest structural
    change: the UI and the engine share state today.
15. *Open.* **A presenter thread** on multi-CPU machines. Converting and
    presenting overlap with composing the next frame. Keep all Xlib calls
    on that one thread.
16. *Open* (three controls still use display lists). **Finish M4 and drop the display-list path.** Then remove the general
    blend, stencil and alpha-test code from the hot paths, and add a glyph
    atlas per (glyph, colour) for the grid text.
17. *Not needed so far.* **Restructure the DSP.** Only if profiling shows audio taking a large
    share of a CPU. Limit it to mechanical changes (unrolling, hoisting)
    that keep the same operations in the same order.

## Tools and methods on IRIX

A rundown of what IRIX 6.5 and MIPSpro 7.4.4 offer for finding and
fixing slow code, drafted with GitHub Copilot on 2026-12-21 from memory
of the SGI documentation. The SpeedShop parts were then checked against
the `ssrun(1)` and `prof(1)` man pages on the Tezro (2026-12-21). Items
still marked *(verify)* have not been checked.

**Installed on the Tezro:** SpeedShop 1.4.6 (`ssrun`, `prof`, `ssaggregate`,
`sscompare`, `ssdump`, `libss`, `libssrt`), `perfex` and `libperfex`,
ProMP 2.9.3, Performance Co-Pilot (execution only: `pmval`), `par`,
`osview`, `gr_osview`, `sar`, `timex`, `dplace`, `dlook`, `topology`,
`cord`, `fbdump`, `npri`, `runon`. **Not installed:** `cvperf` (WorkShop),
`rtmond`/IRIXview, `x11perf`, `pmlogger`.

So far we have used `ssrun -pcsamp` with `prof`, the `YIPHOP_TIMING`
counters, whole-process user and system CPU, and compiler flag
experiments.

### Profiling with SpeedShop (`ssrun`, `prof`)

- `-pcsamp` / `-fpcsamp`: flat PC sampling (10 ms / 1 ms), no call stacks.
- `-usertime`: call-stack sampling, so `prof -butterfly` gives callers,
  callees and inclusive time. Inlining from `-O3`/`-IPA` can confuse the
  stacks.
- `-totaltime`: like `-usertime`, but also counts time spent blocked
  (the audio lock, AL writes, `XSync`).
- `-bbcounts` (once called `ideal`): instruments the binary to count
  each basic block exactly and estimates the best time, as if the caches
  were perfect. The gap between `-bbcounts` and `-pcsamp` is stall time.
  `prof -archinfo` and `-basicblocks` work only with it.
- Hardware counter experiments (R10000 to R16000): `-cy_hwc` (cycles),
  `-gi_hwc` (graduated instructions), `-dc_hwc` / `-dsc_hwc` (L1 / L2
  data cache misses), `-ic_hwc` / `-isc_hwc` (instruction cache),
  `-tlb_hwc`, `-gfp_hwc`, and `-prof_hwc` for any one counter
  (`_SPEEDSHOP_HWC_COUNTER_NUMBER`). An `f` prefix samples about five
  times as often, `s` much less. The `*_hwctime` variants (`cy_hwctime`,
  `dc_hwctime`, ...) record call stacks, so `-butterfly` works. They
  show which lines take the misses.
- `-fpe`: counts floating-point exceptions. Use it to look for denormal
  traps in the filter and reverb tails, which cost hundreds of cycles
  each on the R1xK. Whether IRIX flushes denormals to zero by default
  is unknown *(verify)*; setting the FS bit would change the audio.
- `-io` traces read, write, open and the like; `-heap` traces malloc
  and free.
- `prof` options: `-heavy` (hottest lines), `-lines` (the same, grouped
  by function), `-butterfly`, `-q N` (only the top N), `-inclusive`,
  `-S` (disassembly annotated with the samples), `-pthreads ID,...`
  (one thread's data, for the call-stack experiments), `-usage`. There
  is no `-gprof`. `ssaggregate` merges runs, `sscompare` compares two,
  `ssdump` dumps the raw data. `cvperf`, the GUI, is not installed.
- Experiment files are named `yiphop.EXP.mPID` (or `pPID`, `fPID` for
  processes from `sproc` or `fork`). Our pthreads share one file;
  `prof -pthreads` separates them.
- Caliper points: `ssrt_caliper_point(flags, label)` from
  `<SpeedShop/api.h>` (link `-lssrt`) marks a moment, for example the
  start of playback once the project has loaded, and `prof -calipers
  1,2` reports only between two marks. That keeps start-up out of the
  profile.
- Plain `-O2` already keeps line tables and frames. `-g3` changed the
  code on 2026-12-21 (`.text` 9.6% larger), so profile the release
  build as it is.

### Hardware counters (`perfex`, `libperfex`)

- `perfex -a -y -mp ./yiphop ...` counts all 32 events (multiplexed,
  scaled, so repeat runs) and estimates what each kind of stall costs.
  Without `-mp` the audio thread may be missed. `perfex -e N -e M` counts
  two events exactly, one from 0–15 and one from 16–31.
- `libperfex` (`start_counters`, `read_counters`) can wrap just compose,
  just presenting, or one audio block.
- Counters cannot be used by `perfex` and the `*_hwc` experiments at the
  same time.
- Useful events and ratios (R10K to R16K share the set): cycles (0/16),
  graduated instructions (15/17), graduated loads and stores (18, 19),
  graduated FP (21), TLB misses (23), mispredicted branches (24, against
  decoded branches 6), L1 and L2 data cache misses (25, 26), L1 and L2
  instruction cache misses (9, 10). Instructions per cycle = 17/16
  (peak 4). L1 lines are 32 bytes, L2 lines 128 bytes.
- This answers the first question for compose: memory-bound or
  compute-bound.

### Compiler (MIPSpro 7.4.4)

- Flags to try are in Tier 1, item 1. Pin `-OPT:roundoff` and
  `-OPT:IEEE_arithmetic` explicitly for the audio files rather than
  relying on the defaults of each `-O` level.
- Not bit-exact, so never for the audio files: `-Ofast`,
  `-OPT:recip`, `-OPT:div_split`, the `fast_*` options, `-lfastm`, and
  `-LNO:vintr`. Never `-apo` or `-mp`.
- `-TARG:madd`: Copilot calls turning it off essential for bit-exact
  float. As far as we know `madd` rounds the product on the R10K family
  (only the R8000 fuses), so it may make no difference. The references
  decide.
- `-r16000` and `-r14000` are accepted (checked on the Tezro); `-r12000`
  is the safe choice for a binary that also runs on R10000 Octanes.
- See what the compiler did: `-LIST:all_options=ON` (the options in
  effect), `-LIST:transformations` (loop changes), `-CLIST:=ON` (C code
  after the loop optimizer), `-keep`, and `dis` on the object (better
  than `-S` with `-IPA`).
- Feedback-directed optimization: build with `-fb_create`, run a bench
  session, rebuild with `-fb_opt` *(verify)*. SpeedShop's way is
  `prof -feedback` on a `bbcounts` run, which writes `yiphop.cfb` for
  `CC -fb` (the run must use an `-O0` build). `prof -cordfb` writes a
  feedback file for `cord`, which reorders functions for the
  instruction cache; worth it only if `-ic_hwc` shows misses.
- Pragmas: `unroll`, `prefetch_ref`, `ivdep`, `no side effects`,
  `inline` / `noinline`, `mips_frequency_hint`. `__restrict` (and
  `-OPT:alias=restrict`) for the rasterizer's row pointers.

### Watching the system

- `par`: traces system calls and signals per thread. Shows stray
  syscalls or page faults in the audio thread and unaligned-access
  fixups (what took us long to find in the Tele system CPU).
- `rtmond` with IRIXview: a timeline of kernel events (context switches,
  interrupts, syscalls), the tool for "why was the audio thread late".
  Not installed on the Tezro (it comes with REACT).
- `osview` / `gr_osview`, `sar -u -q -w -c`, `top` / `gr_top` (including
  the X server's CPU while we present), `timex -s`, `gmemusage`.
- Performance Co-Pilot: `pmval -t 1 kernel.all.pswitch`,
  `kernel.all.syscall`, `kernel.percpu.cpu.*`. (`pmlogger` is not
  installed.)
- Kernel profiling (`prfld`, `prfstat`, `prfpr`) only if system time is
  high.
- `hinv -v`, `gfxinfo -v`, `topology` for the machine itself.

### Real time and the audio thread

- pthreads on IRIX are M:N by default: ask for `PTHREAD_SCOPE_SYSTEM`,
  `PTHREAD_EXPLICIT_SCHED` and `SCHED_FIFO`, and check the return codes,
  because without privilege (`CAP_SCHED_MGT`) they fail quietly.
- `sysmp(MP_MUSTRUN)` or `runon` pins a thread to a CPU; keep audio off
  CPU 0, which takes the clock and most interrupts. `MP_RESTRICT`,
  `MP_ISOLATE` and `mpadmin` keep other work off a CPU (privileged). On a
  two-CPU Octane isolating one leaves one for everything else.
- `schedctl(NDPRI)` / `npri` for a non-degrading priority.
- No page faults in the audio thread: `mlockall` (privileged), touch the
  buffers and stack at start-up, no `malloc` in the loop.
- dmedia AL: `alSetFillPoint` with `alGetFD` and `select` lets the
  thread sleep until there is room instead of polling; `alGetFrameTime`
  and UST measure jitter.
- Sleeps are rounded to the clock tick (10 ms) unless `fasthz` is
  raised *(verify)*.
- `clock_gettime(CLOCK_SGI_CYCLE)` reads a free-running counter without
  a syscall: cheaper for `YIPHOP_TIMING`.
- The frame scheduler (REACT/Pro) is not needed: the audio port paces
  the thread.

### Memory, cache and TLB

- The R1xK TLB maps 64 pairs of pages. Larger pages
  (`setenv PAGESIZE_DATA 64`, or `dplace -data_pagesize 64k`) only if
  `-tlb_hwc` or event 23 shows misses.
- Align hot buffers to 128 bytes (Tier 2, item 12).
- `dplace`, `dprof` and `dlook` matter only where there are several
  memory nodes; check the Tezro with `topology`.
- `-lmalloc` is faster but not thread-safe; better to allocate nothing
  in the hot paths.

### Presenting

- Already in Tier 1 item 2 and Tier 3 item 13: double SHM images with
  `ShmCompletion`, and the frame in the visual's own format (often ABGR
  on SGI; read the masks).
- An experiment, not a plan: `glDrawPixels` with `GL_ABGR_EXT` or a
  texture upload on Impact/VPro, against `XShmPutImage`. `x11perf` may
  show raw `PutImage` speed, but it is not installed on the Tezro.

### What we are most likely missing

1. ~~`perfex -a -y -mp` on a bench session: memory- or compute-bound.~~
   Done (BENCHMARKS.md).
2. ~~`ssrun -usertime` / `-totaltime`, with `prof -butterfly`.~~ Done;
   per thread with `-pthreads` and caliper points still to try.
3. ~~`ssrun -fpe`: denormal traps in the audio.~~ Found and fixed
   (`9e3a92e`).
4. `-bbcounts` against `-pcsamp`: instructions or stalls.
5. `par` on the audio thread: no syscalls, faults or fixups in the loop.
6. The audio thread's scheduling: system scope, `SCHED_FIFO` that took
   effect, pinned off CPU 0, memory locked.
7. `par` with time stamps *(verify)* when a dropout can't be explained
   (`rtmond`/IRIXview is not installed).
8. `-LIST:transformations` and `dis` on the hot loops.
9. Feedback-directed optimization and `cord`, if the counters point
   that way.
