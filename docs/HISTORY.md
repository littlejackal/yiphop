# Milestone history

Finished items from [MILESTONES.md](MILESTONES.md), under the milestone
they belonged to, kept as a record of what was done and why. Open items
stay in MILESTONES.md; an open item's finished sub-items are listed here
under its first line.

## M0: remove out-of-scope code and branding (done)

## M1: reference renders (done)
- [x] Offline render mode (`--render song|stems --project NAME`)
- [x] `tests/references.sh` and `tests/references.sha256` (4 projects, 48
      files)
- [x] `SampleAddress32`: `strInstrument` stays 372 bytes on 64-bit builds
- Checking whether full-scale peaks clip against a real Tracker export
  moved to M5's "Match the Tracker's exports"

## M2: convert the code to C++98 (done, merged into `main`)
- [x] clang `-std=c++98 -pedantic-errors -Werror=vla -funsigned-char`
      builds and links; `STD=c++98 tests/references.sh check` passes
- [x] No forced includes in the C++98 build; files include what they use
- [x] MIPSpro compiles every core file (`build/scratch/sgi/compile.sh`,
      217 of 217 in pass 5)
- [x] MIPSpro warnings fixed or reviewed (docs/IRIX-TOOLCHAIN.md); the
      remaining clamps against 0 constants in MasterEnhancer are codec-only
- [x] Enumerators shadowed after removing enum qualifiers (992bff8): found
      by rebuilding with the qualifiers restored and comparing objects;
      fixed in 38ad4bd
- [x] Review the branch and merge it into `main`

## M3: desktop UI, written in C++98 (merged into `main`; open items carry on)
- [x] FT812 software renderer: display lists and RAM_G into an 800x480
      frame buffer (src/platforms/common), testable headless via
      `--screenshot FILE.png`
- [x] Renderer compiles with MIPSpro and draws the same frame on IRIX:
      `tools/frametest` replaying a Mac `--record-frames` recording gives a
      byte-identical PNG (pattern editor)
- [x] Renderer speed on IRIX: pattern editor frame 726 ms
      (-O0) -> 200 ms (-O2) -> 23 ms (blend without divide, no-op stencil
      skipped, text and clear fast paths, rect span fills); pixel-identical
      on six recordings. `frametest REC OUT.png N` times it
- [x] Renderer: busy screens took up to ~30 ms on the Tezro; replaced by
      M4 (draw directly) and M5's drawing and presenting work
- [x] Home folder in the card's root = $HOME (HostFileSystem), listed only
      to the browsers (not to whole-tree walks); the mount itself refuses
      rename/remove
- [x] Sound in the SDL build (`HostAudio`, `SdlAudio.cpp`): the main loop
      renders blocks and queues them with `SDL_QueueAudio`, as many as keep
      40 ms queued (`--audio-latency MS`, `--no-audio`). No audio thread:
      blocks run between main-loop steps, as the Tracker's interrupt runs
      them, so the firmware's critical sections need nothing new
- [x] Audio input for the Sample Recorder (SDL capture queue): open only
      while the recorder listens (`Sgtl5000::setInputActive`, a no-op hook
      added to the codec interface), 128-frame blocks fed before each
      output block, the output latency buffered, excess dropped on drift
- [x] Mic input reaches the recorder on the Mac (Terminal.app; a terminal
      built into another app may get silence: no microphone permission)
- [x] Recorded take plays back and exports (mono 44.1 kHz 16-bit WAV, opens in
      macOS)
- [x] Config > System > Audio latency (10–200 ms), followed live by both
      sound backends and saved in the config (`general.audioLatency`, past
      the padding byte older configs saved); `--audio-latency` overrides
- [x] One binary per platform: `--video` and `--audio` choose the backends
      at run time (`build/<target>/backends.cpp`, tools/backends.sh);
      `X11=0` on desktops, `SDL=1` on IRIX; the -x11/-headless/-sdl targets
      are gone
- [x] IRIX sound: `src/platforms/dmedia/DmediaAudio.cpp`, linked into
      `irix-n32` with `-laudio`; plays on the Tezro, headless and with the
      X11 window, on its own thread since M5 (BENCHMARKS.md)
- [x] Sound: underruns are counted (M5 "Dropouts, measured and shown");
      master volume works where the output has a system level
- [x] Window interface; SDL2 backend in C++98 (Mac default via sdl2 or
      sdl2-compat; `make WINDOW=sdl|none`)
- [x] Xlib/MIT-SHM backend (`make WINDOW=x11`), C++98; tested under
      XQuartz with and without SHM (identical pixels)
- [x] X11 backend on IRIX: builds with MIPSpro, 24-bit TrueColor (XBGR)
      with MIT-SHM on the Tezro; since M5 frames are drawn in the window's
      pixel order straight into the shared image (no conversion)
- [x] On the SGI: `smake -J 4 irix-n32` builds and links yiphop (5.8 MB)
      and frametest with IRIX's own smake. Needed: `cc -c99`
      for the C files, `-no_auto_include` (implicit inclusion defined
      mixer.cpp in every user of mixer.h), no `lrint` (C99), `<inttypes.h>`
      not `<stdint.h>`, and no value-initialised arrays of class type in
      constructor initialiser lists (MIPSpro calls `__vec_new_eh_zero`,
      which its libC lacks). `--headless --seconds 2` runs: start screen
      matches the Mac's
- [x] X11 window on IRIX, local display (Tezro, 24-bit TrueColor, MIT-SHM):
      responsive after sending only the changed rectangle, redrawing only
      changed panel keys and skipping screen renders for panel-only
      changes. `YIPHOP_TIMING=1` prints where the loop's time goes
- [x] Window loop (SDL) and keyboard/mouse input for pads, buttons and the
      encoder (docs/DESKTOP-KEYS.md)
- [x] Key panel around the screen, laid out like the Tracker's front, with
      each control's key; lights while held, clickable (`--no-panel` hides it)
- [x] --input-script FILE: timed button/pad/encoder presses for tests
- [x] Every mode screen opens without crashing (scripted tour)
- [x] Keys for the last two pads (Home, End): all 48 pads are note keys;
      the zxcv row just has no keys for them
- [x] Save on quit: the Tracker autosaves the project to Workspace/ every
      10 s and the config 5 s after a change; quitting now finishes any file
      operation and flushes both (`saveOnQuit` in HostMain), so the last
      edits survive. Checked by editing a note and quitting at 3.5 s

## M4: draw directly instead of through the FT812 (merged into `main`; open items carry on)
- [x] Inventory: only the 35 `NewDisplay` files call the chip
      (~1500 `API_` calls; none in the screen modules). tracker,
      horizontalTracker, arrangement and songPlayer hold ~40%. Mostly
      rects, lines (round-capped), text (RobotoMono L4), bitmaps,
      gradients, scissor, blend; controls cache their display lists in
      RAM_G and frames splice them in (`CMD_MEMCPY`/`CMD_APPEND`): the one
      structural part. `CMD_LOADIMAGE`/snapshots are not implemented yet
- [x] Screenshot references (`tests/screenshots.sh`, in `make check`): 15
      screens of Jungle Book drawn headless on virtual time
      (`--virtual-time`, `--project`), PNG hashes in
      `tests/screenshots.sha256`; every port is checked against them.
      The same 15 screens of Tele Completed Proj too (30
      in all, PROJECT/SCREEN.png; identical to bb4cd4c), and the bench
      runs each session on Legowelt and Tele
- Timing a busy frame split into decode and rasterise is no longer
  needed: the ported controls draw directly and dirty rectangles are done
- [x] A drawing interface over the rasteriser, and a composition model.
      `Canvas` (core/include/Canvas.h: rect, line, glyph,
      bitmap, gradient, clip, blend, colour, alpha, line width; FT812 state
      model so ported code draws the same pixels) with `drawText` and
      `drawNumber` (canvasText.h, the layout shared with DisplayList.cpp).
      `Screen` adds what the compositor needs; `Ft812Renderer` implements
      both, drawing straight into the frame. cDisplay keeps the frame
      between frames: it measures the box each rebuilt, shown, hidden or
      destroyed control covers, merges the old and new boxes (at most 8),
      clears them and redraws only the controls that overlap them, each
      from the reset state; unported controls still run their cached list
      through the rasteriser. A rebuilt list equal to the stored one is not
      redrawn. The host presents only the changed boxes. `--draw lists`
      keeps the old path (and `--record-frames` implies it); `--redraw-all`
      redraws everything every frame. Partial and full redraws give
      identical pixels on all 15 screens. Jungle Book playing, SDL: drawing
      ~46 ms per second against ~83 ms for whole frames
- [x] References after the switch to drawing straight.
      Screenshots: song, pattern and pattern-instrument-column changed by
      at most 5 levels on the bottom bar's rounded edge (BgLabel draws its
      background without setting LINE_WIDTH and inherited 1.5 px from the
      tracker grid; each control now starts from the reset state);
      pattern-playing shows the grid one step on (the frame is shown when
      composed, not a pass later). Audio: only `boc triangle` changed, from
      the clock fix below: same length and loudness envelope (correlation
      0.999), samples differ from 0.375 s as random values are drawn at a
      different virtual time
- [x] The display no longer moves virtual time: cDisplay holds
      the clock (`Timer::holdTime`, a no-op on a real clock) in update(),
      showScreen() and processDisplayUpdateImmediate(), so its reads, and
      those of the controls it draws, do not shift offline renders. All
      test projects (song and stems) now render identically with `--draw
      lists` and the default
- [x] On IRIX: Canvas/Screen and the composition under MIPSpro, and X11
      present of several boxes per frame, in every M5 bench and profile on
      the Tezro
- [x] Fix B9 (host crash opening Sample Editor while playing)
- [ ] Port the controls one at a time, comparing screenshots: the small
      ones first, then the four big grids
      - [x] Ported to `draw(Canvas&)`: simpleText,
            progressCursor (and lineIndicator), simpleBox, wtProgress, slice,
            frame, bgLabel, notesKeyboard, notePopout, gridEditor,
            textPopup. On the list path (`--draw lists`) cDisplay runs
            draw() on a `DisplayListCanvas`, so each control has one copy
            of its drawing. Compared with the build before porting
            (bb4cd4c) on the 15 screens plus sample playback in slice,
            beat slice, wavetable and granular modes with slices, the note
            popup and the save-changes popup: identical pixels, on both
            paths. bgLabel and notesKeyboard now set the 1 px line width
            for their background that they used to inherit
      - [x] keyboard and edit. The keyboard decodes Shift
            (a value past the keys) into locals instead of changing value,
            since draw() can run more than once per change. Identical to
            bb4cd4c on File > Save As > Save Here: empty, Auto Name, typed
            keys, Caps Lock and the key outline. With a pad held at quit,
            `--draw lists` shows a frame a few passes older (the list path
            uploads over several passes, now with fewer words), so one
            letter fewer; identical once the input settles
      - [x] Canvas has points (setPointSize, point); bitmaps were already
            there. img and boxMenu ported. img's ANSI ring
            path (File Manager > View on an .ans file, scrolled) is
            identical to bb4cd4c on both paths. img no longer supports
            controlStyleTransformImg (a horizontal squeeze; no screen sets
            it). The JPEG path (project cover, image viewer) waits for
            CMD_LOADIMAGE on the host. boxMenu is created by no screen,
            so it and point() are untested
      - [x] label and bar. Canvas has glyph270() for
            vertical text (drawVerticalText() in canvasText). Identical to
            bb4cd4c on the 15 screens, the song screen's vertical track
            names, instrument and master pages, sample editor and
            performance. The renderer's bitmap() now works out line
            strides as CMD_SETBITMAP does (8 bits for RGB332, ARGB2,
            paletted; it gave them 16)
      - [x] tracker, the pattern grid: its five list stages
            are one draw(). Identical to bb4cd4c on pattern screens (play,
            scroll, block selection, fx and instrument columns, 8 columns)
            in five projects, on both paths. No measurable speed change
            on the Mac (the screen path already rasterised its list); the
            gain to come is redrawing only part of the grid. The list
            canvas now writes glyphs as VERTEX2II (one word) where it can:
            at seven words a glyph the grid overflowed the 2048-word
            fragment and drew nothing on `--draw lists`
      - [x] songPlayer, the song grid. Its list scrolls in
            steps, one per refresh: that now happens in advance(), which
            cDisplay calls once per refresh where update() ran, so draw()
            stays free of side effects. drawNumber() takes a base (hex
            numbering) instead of the CMD_SETBASE state; advance() still
            sets that state, for unported controls built after it.
            Identical to bb4cd4c in three projects (still, playing, list
            scrolling including frames mid-scroll, selection), on both
            paths. The list canvas shares one SAVE/RESTORE per run of
            rotated glyphs, or the song grid overflowed its list
      - [x] spectrum, the sample waveform. Only update() ran
            (it is built with one stage), so update2/update3 went too.
            Identical to bb4cd4c on Sample Playback (zoomed out and fully
            in, both waveform types) and the Sample Editor, in three
            projects, on both paths. FT812 calls over the bench tour:
            5,613 to 2,579
      - [x] startScreen. Identical to bb4cd4c through the
            start-up, progress bar included, on both paths, apart from the
            version text, which names each build's commit. Over the bench
            tour: lists built 102 to 52, FT812 calls 2,579 to 1,429, area
            composed 25.8 to 20.0 M pixels, drawing 38.0 to 36.0 ms
      - [x] horizontalBar, the progress popups' bar. Identical
            to bb4cd4c on the project-loading popup and the Sample
            Editor's "Applying..." popup (with its background) at several
            stages, on both paths: the list path matches bb4cd4c's own,
            whose bar fill can end a few pixels apart from its screen
            path's because the progress has moved on. Bench tour: lists
            built 52 to 29, FT812 calls 1,429 to 1,173
      - [x] list. Like songPlayer, its scroll animation, the
            marquee of a long selected name and its refresh flags move to
            advance(). Identical to bb4cd4c on the Sample Loader (both
            lists, scrolling caught mid-animation, the marquee over 16 s
            including its wrap-around), the instrument popup, the File
            Manager and Config, on the screen path. On the list path it
            matches bb4cd4c's own list path, except one row of the label
            bar under the instrument popup, where bb4cd4c's list path alone
            was 5 levels lighter; it now matches both screen paths there.
            Bench tour: lists built 29 to 17, FT812 calls 1,173 to 621
      - [x] points, the start, end and loop markers.
            Identical to bb4cd4c on Sample Playback (one-shot, forward and
            ping-pong loops, points selected and moved, zoomed) and the
            Sample Editor, on both paths. Bench tour: FT812 calls 621 to
            528
      - [x] multiLabel, the Performance screen's value columns. Identical to
            bb4cd4c with rows selected by pads
            and values changed while a pad is held, in two projects, on
            both paths. Bench tour: lists built 14 to 2, FT812 calls 528
            to 153
      - [x] paramValueList, the Config settings list. Its
            scroll animation moves to advance(), as in list. Identical to
            bb4cd4c on every Config page, moving through settings, with a
            value in edit and changed, on both paths. Config sets the
            position directly and no page has more than its 14 lines, so
            the animation and the scrollbar never show and are untested.
            Bench tour: no control is drawn from a display list any more;
            FT812 calls 153 to 71
      - [x] textBox, wrapped text. Identical to bb4cd4c on
            Config's Info page and the pattern editor's FX popup
            description, on both paths. The bench tour builds no display
            list any more; its 70 FT812 calls are display set-up
      - [x] The display set-up off FT812 calls on the screen path:
            Screen::setFont() binds the fonts' bitmap handles
            in place of the BITMAP_* words of a blank frame, and the
            start-up frame and clear() draw straight into the frame. The
            list path keeps its words, for the chip. Identical to bb4cd4c
            at start-up (apart from the version text) and after switching
            to the new display font. The bench tour makes no FT812 calls
            at all on the screen path now
      - [x] horizontalTracker, the Horizontal pattern arrangement. Its five
            stages are one draw(). Identical to
            bb4cd4c in two projects: the 4- and 8-track views with one and
            two parameters, effect views, moving, scrolling tracks and
            steps, Shift selections, playback, and the effect and
            instrument popups; the list path matches the commit before. On
            20 s of horizontal playback the FT812 calls go from 184,537 to
            0 and building from 0.9 ms to 0.02 ms, but drawing stays at
            164 ms: almost all of it is pixels (157,000 a frame), the same
            on both paths. Partial redraw of the grid is what would help
      - [x] Redraw only the parts of the tracker grid that changed, for any
            control covering a sixth of the screen or
            more: a fingerprint per 32 x 16 tile from the same hashing pass,
            and only changed tiles are composed. Pattern-play draws in
            148.7 ms instead of 178.2, song-play in 19.0 instead of 128.7
            ([BENCHMARKS.md](BENCHMARKS.md)). Identical to bb4cd4c in 30
            scenarios (playback mid-frame, editing, selections, popups over
            the grid, the horizontal view)
      - [x] Present a frame's boxes together: with tiles a frame
            has up to eight boxes, and the SDL window uploaded the whole
            frame and called SDL_RenderPresent (which waits for a vertical
            refresh) for each, so a frame took up to 70 ms and the audio
            ran short (choppy). HostWindow::presentRects: SDL presents once,
            X11 puts every box and syncs once
      - [x] Check X11 presentRects on IRIX: done on the Tezro's own
            display (M5); over remote X still untried (deferred, M3). On the
            Mac's XQuartz (DISPLAY=:0, no MIT-SHM; set XAUTHORITY when HOME
            is overridden) windowed playback keeps 344-346 audio blocks a
            second (337-341 before) and the longest loop fell from 43-68
            to 23-45 ms
      - [x] Skip composing a frame that would look the same as the last: a
            direct control's Canvas calls are hashed when it
            is rebuilt, and an identical picture is not drawn again (hidden
            controls are not drawn at build time: their data may be stale).
            Song-play composes 385 frames instead of 470; drawing time is
            41-45% lower in three of the four bench sessions
            ([BENCHMARKS.md](BENCHMARKS.md))
      - [x] `tests/bench.sh`: scripted sessions on virtual
            time, counts and stage times from `YIPHOP_BENCH=1`, medians
            over several runs, one configuration against another. Direct
            drawing takes 28-58% less drawing time than display lists on
            the Mac ([BENCHMARKS.md](BENCHMARKS.md))
      - [x] Run `tests/bench.sh` on the Tezro: direct
            drawing takes 48-93% less drawing time than display lists;
            pattern-play about 8-9.5 ms a frame, now nearly all compose
            ([BENCHMARKS.md](BENCHMARKS.md)). On IRIX the script runs
            under ksh and builds with smake
      - Octane bench, compose speed and the Tele system CPU moved to M5
      - `YIPHOP_FT812=1` counts every API_* call, by the control whose
        list was being built, and prints the table at exit. On the
        default (screen) path the controls listed are the ones not yet
        ported; the count should fall to "no control" alone
        (48,881 calls over a short session before tracker, 14,051
        after). It also reports display lists that overflowed
      - `YIPHOP_COVER=1` prints `direct ID` for each control drawn through
        Canvas (ids: `enControlId` in displayStructs.h), to see which
        ported controls a scripted screen exercises
- [x] Redraw only what changed (dirty rectangles) rather than whole frames:
      changed boxes and grid tiles (above), and in M5 a box per changed
      panel control

## M5: use the SGI's CPUs well (open items carry on)
- [x] **Audio on its own thread**
  - [x] An audio thread (`HostAudioThread`) renders blocks (sequencer
        tick, engine) as the output has room, instead of the main loop; a
        slow frame can no longer starve audio, and on a multi-CPU SGI audio
        gets a CPU. `YIPHOP_AUDIO_THREAD=0` turns it off
  - [x] One audio lock stands for the Tracker's masked interrupt: the audio
        thread holds it while rendering; the main thread holds it except
        where it lets the audio run (`allowAudioBegin`/`allowAudioEnd` in
        `interruptsControl.h`): composing the screen, rendering, presenting
        and sleeping. So audio never runs in the middle of the Tracker's own
        logic (safer than the Tracker's interrupt, and correct on the Mac's
        weakly ordered ARM), but alongside nearly all of the drawing.
        `disableAudioInterrupt` and friends take the lock only inside an
        allowed section
  - [x] Audit what the allowed sections read: controls draw from values
        copied in (`setControlValue`) or structs the interface owns and
        fills on the main thread under the lock (`setControlData`; e.g. the
        recorder's waveform is computed into `strTrackerSpectrum` arrays,
        not read from the recording buffer). No control found that draws
        from memory the audio thread writes
  - [x] pthreads (IRIX libpthread, the Mac); the audio thread asks for
        SCHED_RR at middle priority and keeps its priority if refused
        (`YIPHOP_AUDIO_DEBUG=1` says which)
  - [x] `--render`, `--virtual-time` and the bench stay single-threaded:
        `make check` matches, the bench is unchanged
  - [x] Verify on the Mac: `YIPHOP_TIMING=1` now also counts passes that
        found the output queue empty ("dry", a dropout);
        `YIPHOP_STALL_MS=N` makes every frame N ms slower, as a slow
        machine's drawing. With 40 ms frames (SDL, pattern-play): thread
        0 dry a second, without it 11-16 dry and 297-314 of ~345 blocks.
        Every bench session ran threaded with sound without a fault
  - [x] Verify on the Tezro with dmedia (headless: 0 dropouts
        with a 40 ms stall, 10-15 a second without the thread; BENCHMARKS.md)
  - [x] The same with the X11 window (X11 and dmedia on
        the Tezro's display: 1-2 dropouts a run, at start-up; BENCHMARKS.md)
- [ ] **Compose speed**, on one thread first
  - [x] Profile on the Tezro (SpeedShop; BENCHMARKS.md):
        text, `fillSpan` (mostly the tracker's background rect), the copy
        to the window, the compare and rounded corners lead
  - [x] Present less: frames in the window's pixel order, compared with
        and drawn straight into the X shared image, a box per panel
        control (present per frame down 40-48%, CPU down 4-12%)
- [ ] **Dropouts, measured and shown** (maintainer's wish)
  - [x] Count them: each audio pass checks whether the output queue ran
        empty since the last ("dry"); `YIPHOP_TIMING=1` prints them each
        second. Headless runs play sound with `--audio NAME`, so scripts can
        count dropouts on any machine (e.g. dmedia on the SGI)
- [x] Find the ~15.8 s of system CPU in the Tele playback bench sessions:
      denormal floats trap to the kernel on the R10000 family. IRIX now
      flushes them to zero (HostFloat.h); the Tele render on the Tezro went
      from 12.8 s (8.7 s system) to 1.5 s (0.2 s system)
- [ ] **A binary for select users** (maintainer), at the end of
      M5, with what we need to get data back from them:
  - [x] Crashes leave something to debug: a core file (raise the core
        limit at start-up where allowed, say where it went), and a short
        crash report (signal, address, version, recent log) written to the
        data folder
  - [x] A log file in the data folder (version, machine, backends, audio
        settings, dropouts with times, warnings), on by default and small
  - [x] Symbols kept, so a core from a user's binary can be read here:
        plain `-O2` keeps line numbers and frames (dbx showed the crash
        line); `-g3` changed the code, so not that
  - [x] `--version` (date, builder, compiler, target, backends) and a way
        to bundle the log and crash report (README: tar yiphop-logs/)
  - [x] A short README for testers: what to try, where the files are,
        what to send (`tools/release/README.txt`; the package is made by
        `tools/release-irix.sh`; first one d0cf29c)

## M7 onward: IRIX builds and hardware (Octane/Tezro first, O2 later)
- [ ] **Byte order.** IRIX on MIPS is big-endian; the Tracker's files are
      little-endian.
  - [x] Project, pattern and instrument files: `ByteSwap.h` swaps every
        multi-byte field on load and before save; the field lists in
        `ByteSwapTables.cpp` come from `tools/genswap.py` (clang's layout
        dump; `make rules` regenerates, `make check` checks), which also
        asserts the struct sizes so a different MIPSpro layout fails to
        build. Patterns metadata, PTFX presets, the font pack header too
  - [x] Samples are in host order in memory: PCM is swapped as it is read
        (`readSamples16`, WAV conversion reads little-endian explicitly) and
        a swapped copy is written (`writeSamples16`, `writeHeader`): import,
        workspace load/save, streaming, WAV preview, export, stems,
        recording, waveform, wavetables
  - [x] Render the references on the SGI and compare
        (`MAKE=smake JOBS="-J 4" TARGET=irix-n32 tests/references.sh
        check`). Found and fixed B10 and B11;
        30 of 48 files now match exactly, the rest differ only in the
        reverb by at most 70 of 32767 (60-68 dB SNR on the masters)
  - [x] Find the reverb's remaining difference on the SGI and chopbrk's
        song ending 3328 frames sooner there: clang's fused multiply-add
        (one rounding; MIPSpro rounds twice). GCC and Clang now build with
        `-ffp-contract=off` and all 48 renders match on both
  - [x] Pre-existing, seen in passing: `copySampleToInstrumentFile` (removed:
        never called, and its output buffers were never set); the wavetable
        loader's 24-bit case kept only one byte (now the top 16 bits)
- [x] Build on IRIX with the Makefile and `smake -J 4 irix-n32` (since M3)
- [x] Link with MIPSpro, C99 math shims included (since M3)
- [x] IRIX platform layer: window (X11/MIT-SHM), audio (dmedia), timer,
      file system (data folder as on the Mac)
- [x] Renders on IRIX: all 48 match the references (see Byte order)
