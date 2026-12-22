# Milestones and TODO log

This file is the project's plan and its TODO log. When an issue comes up
that a later milestone has to deal with, add it under that milestone here
straight away, so nothing is lost. When an item is done, tick it off
(`[x]`) and move it to [HISTORY.md](HISTORY.md), under the same
milestone, so this file holds only what is still to do.

Bugs and wishes are [GitHub issues](https://github.com/littlejackal/yiphop/issues);
a milestone that is to fix one lists it as "Fix #n". Older text here
names bugs B1, B2, ... from the former `docs/BUGS.md` (in git history).

## M0: remove out-of-scope code and branding (done)

Radio, USB, firmware update, power, plugins and the Polyend branding
removed from the CE tree ([UPSTREAM.md](UPSTREAM.md) lists them).

## M1: reference renders (done)

Offline rendering (`--render`) and the reference checks that keep the
sound bit-exact (`tests/references.sh`).

## M2: convert the code to C++98 (done, merged into `main`)

Goal: `make STD=c++98` builds, and both builds match the references bit for
bit.

## M3: desktop UI, written in C++98 (merged into `main`; open items carry on)

- [ ] Renderer accuracy: line/rect/point geometry is a guess at the chip's
      rules (width = radius, vertices at pixel centres); compare with a
      photo or CMD_SNAPSHOT from a real Tracker. BILINEAR filtering is drawn
      as NEAREST
- [ ] Test recording with an interface's line in
- [ ] (Deferred) Recorder sources from the host: list SDL capture devices
      (short names) instead of the Tracker's six; a channel column
      (L/R/Mono/Stereo) for 2+ channel devices; projects keep storing the
      Tracker's source number, the device goes in yiphop's config; "No
      input" when there is none or macOS denies the microphone (AVFoundation
      check, macOS only); IRIX AL lists inputs by type (mic/line/digital);
      Gain as a software gain (the codec calls do nothing on the host)
- [ ] IRIX sound: recorder input from the default input. First try
      (2026-12-22) froze on a nearly silent input: fixed, see
      [#15](https://github.com/littlejackal/yiphop/issues/15); still to
      do: record something and play it back
- [x] Fix [#16](https://github.com/littlejackal/yiphop/issues/16): the
      recorder redraws the waveform every 40 ms while recording. The Tracker
      starts at 100 ms and slows down by 50 ms with every redraw
- [ ] Sound: input gain and EQ (codec calls) still do nothing on the host
- [ ] Keys on an SGI keyboard: not checked key by key
- [ ] Clang warnings from upstream headers (each counted once per file that
      includes them; still there): -Wreorder-ctor in mtSequencer.h:379 and
      modulesBase.h,
      -Wliteral-conversion and an int-to-float constant in synth_waveform.h,
      -Wmissing-braces in interfacePopups.h, sprintf in mtStructs.cpp.
      MIPSpro does not report them; check each for a real bug before fixing
- [ ] (Deferred, not needed while working at the SGI) X11 window from the
      SGI to XQuartz over the network (no SHM)
- [ ] Fix [#1](https://github.com/littlejackal/yiphop/issues/1) (IT import reads uninitialized bytes)
- [ ] Changing flags in GNUmakefile (OPT, ...) does not rebuild
      existing objects; `make clean` is needed. Consider a per-target flags
      stamp file the objects depend on
- [ ] Stand-in for FT812 ROM font 29 (simpleTextControl), same widths
- [ ] CMD_LOADIMAGE (JPEG/PNG decoded by the chip) and CMD_SNAPSHOT2
- [ ] Check the input against a real Tracker: hold time and repeat
      (500 ms, then every 100 ms, a guess), encoder step per wheel notch
- [ ] Exercise what the M2 conversions touched beyond the four reference
      renders (lambdas, designated initializers, ...): UI, MIDI, file
      import/export
- [ ] Static initialization order: since M2, global objects get their
      member defaults from constructors (dynamic initialization). Audit
      globals that other files' static initializers use (the
      `elapsedMillis` registries already had to become construct-on-first-use)
- [ ] VoiceStreamManager: fallback when fast seek is unavailable

## M4: draw directly instead of through the FT812 (merged into `main`; open items carry on)

The firmware builds FT812 display lists (`src/core/libs/NewDisplay`,
`FT812`) and the host executes them in a software FT812
(`Ft812Renderer`). That keeps the firmware untouched but costs speed and
accuracy (the chip's exact rasterisation is guessed). Replace it with
direct drawing into the window's framebuffer (SDL/X11), at the level of the
display controls, not the chip. Moved ahead of the IRIX milestones.

- [ ] Controls that draw directly are drawn from their state at composition
      time: a control that changes what it shows without being refreshed
      would show it in part. Check each when porting
- [ ] Port the controls one at a time, comparing screenshots: the small
      ones first, then the four big grids
      - [ ] NewList, ImgGrid and cArrangement stay on display lists for now:
            nothing shows them (the first two were CE's synth screens, the
            last is never created), so a port can't be checked. Commented
            in their headers; port them if a synth engine or the view
            comes back
      - [ ] Not seen on any screen yet: notesKeyboard (the sample
            playback/pattern mini keyboard), gridEditor (Config's grid
            editor), simpleText (no-SD message, never shown on the host),
            simpleBox (title bar's perform box, created but never shown)
- [ ] Drop `FT812.cpp`, `DisplayList.cpp` and the renderer's display-list
      decoder once nothing needs them (NewList, ImgGrid and cArrangement
      still do) (the Teensy path is not a goal: the
      scope is the original Tracker's features on IRIX)

## M5: use the SGI's CPUs well (open items carry on)

Make yiphop use a multi-CPU SGI well and keep the sound steady. Audio now
runs on its own thread and drawing and presenting are much cheaper;
what is left is below.

The performance work is merged into `main` (`45fdbe2`):
drawing into the shared X image, frames in the window's pixel order, a
dirty box per panel control, and the settings as text (with a
validation stage) and the keyboard map. The items below are still open.

- [ ] **Audio thread follow-ups**, left open by a review of the thread
      (the rest of it was done in `5374765`):
  - [ ] Decide: let the file manager run as an allowed section, as on the
        hardware, where its own guards protect the critical parts. Today
        the main thread holds the audio lock through each
        `newFileManager.update()` step: 33-37 ms on the Mac when a project
        opens, perhaps ~0.4 s on the SGI, so audio can stall while a
        project or sample loads. Some risk; the maintainer's call
  - [ ] Check that IRIX supports `PTHREAD_PRIO_INHERIT` for the audio lock
        (macOS does)
  - [ ] On the Tezro: does the audio thread's `usleep(1000)` poll sleep a
        whole clock tick (~10 ms)? If so, sleep according to `room()` or
        wait for the device, so short latencies do not run dry
  - [ ] Confirm for each backend that `audio->write()`, sized by `room()`,
        never blocks (`stop()` would wait for it)
  - [ ] A short threaded smoke test (`make check` runs single-threaded);
        it needs a sound device
- [ ] **Compose speed**, on one thread first
  - [ ] Speed up compose's own inner loops (text glyphs, the background
        rect, corners); look at why drawing got slower with the shared
        frame; re-bench on both
  - [ ] Only if the Octane still needs it: compose in bands on several
        CPUs
- [ ] **Dropouts, measured and shown** (maintainer's wish)
  - [ ] A running total and the time of the last dropout, readable from
        any thread; where a backend can tell an underrun itself, use it
        (dmedia: a gap in the output's frame count)
  - [ ] Show them in our own panel (`HostPanel`): an indicator that lights
        for a second after a dropout, and the total
  - [ ] Later, maybe on the Tracker's screen (an icon in the header bar);
        that touches CE screens
- [ ] **A binary for select users** (maintainer), at the end of
      M5, with what we need to get data back from them:
  - [ ] Dropouts counted and shown (see above), and in the log (in the
        log: done; on screen: not yet)
- [ ] Run `tests/bench.sh` on the Octane
- [ ] **Match the Tracker's exports** (maintainer; exports
      from a real Tracker, compared with `compare_wav`;
      docs/TRACKER-REFERENCES.md). Jungle Book's song is already
      bit-identical, and so are most tracks of the others.
  - [ ] Check whether full-scale peaks clip, as on the Tracker (from M1)
  - [ ] Fix [#4](https://github.com/littlejackal/yiphop/issues/4) (boc triangle track 1)
  - [ ] Fix [#5](https://github.com/littlejackal/yiphop/issues/5) (Tele track 3)
  - [ ] Fix [#6](https://github.com/littlejackal/yiphop/issues/6) (reverb)
  - [ ] Fix [#7](https://github.com/littlejackal/yiphop/issues/7) (chopbrk length)
  - [ ] Fix [#8](https://github.com/littlejackal/yiphop/issues/8) (rounding-level differences)
  - [ ] Check [#9](https://github.com/littlejackal/yiphop/issues/9) in yiphop

## M6: MIDI (backends work; open items carry on)

The firmware speaks MIDI 1.0 through `UartMidi` (`src/core/include/Platform.h`,
used by `mtMidi.cpp`): it sends notes, CC, program change, aftertouch,
pitch bend and real-time messages (clock, start, stop, continue), and
receives notes, CC, program change, clock, transport and song position
(`MidiReceiveActions`). Clock out is timed through
`Timer::scheduleMidiClockUs`. On the host, `HostUartMidi` (`HostMidi.h`)
carries these to and from a MIDI backend; `HostTimer`
schedules the clock through it. The Tracker's USB MIDI stays out
of scope; its DIN MIDI is what we stand in for.

Backends, behind one host interface and chosen at run time like video and
audio (`--midi NAME`; ports and addresses in yiphop's own settings, not in
`strMtConfig`):

| Backend | Where | What it reaches |
|---|---|---|
| `none` | all | nothing (the default when no MIDI is set up) |
| `loopback` | all | what goes out comes back in, through the MIDI thread (for tests) |
| `coremidi` | macOS | a virtual "yiphop" source and destination, and named ports: USB interfaces, the IAC bus, and the Mac's own network sessions (RTP and Network MIDI 2.0, set up in Audio MIDI Setup) |
| `libmd` | IRIX | serial MIDI through the MIDI daemon (`startmidi` links a serial port; `mdInit`, `mdOpenInPort`/`mdOpenOutPort`, `mdReceive` polled through `mdGetFd` and `select`, `mdSend`). IRIX documents no serial MIDI on the O2 |
| `net` | all | Network MIDI 2.0 over UDP, our own code on BSD sockets, the same on the Mac and IRIX |

SDL has no MIDI.

Network MIDI 2.0 (M2-124-UM v1.0, MIDI Association and AMEI, November 2024;
maintainer's choice): a UDP session carrying Universal MIDI
Packets. The Tracker's messages are MIDI 1.0, so yiphop sends them as UMP
MIDI 1.0 channel voice (type 2) and system (type 1) messages, receives
those, and turns MIDI 2.0 channel voice messages (type 4) into MIDI 1.0
ones. Discovery is mDNS/DNS-SD (`_midi2._udp`): on the Mac through
Bonjour (`dns_sd.h`); IRIX has no mDNS, so there the peer is given as
address and port, and peers reach yiphop by address. RTP-MIDI (Apple's
older network MIDI) is a wish of its own
([#14](https://github.com/littlejackal/yiphop/issues/14)): most network
boxes with DIN ports speak it, and macOS bridges it to CoreMIDI already.

- [x] Host MIDI layer (2026-12-21, `HostMidi.h`): a backend interface
      carrying MIDI 1.0 bytes in and out; a parser (running status,
      real-time bytes inside other messages, SysEx skipped) feeding
      `MidiReceiveActions` on the main thread, as the Tracker's `read()`
      does; bytes in go through a queue, so a backend can receive on a
      thread of its own later. Sends come from the sequencer (audio
      thread) and the main loop, both under the audio lock, so they need
      no lock of their own; a backend's `send` must not block.
      `--midi NAME` picks the backend (`--version` lists them),
      `--midi-port NAME` the ports it connects to
- [x] A MIDI thread (2026-12-21, `HostMidiThread.h`) for the backends
      that need one (`net`, `libmd`): sends are queued and wake the
      thread through a pipe, so they never wait on the backend; the
      thread waits with `select` on the pipe, the backend's descriptors
      and its next timer, and queues what comes in for the main loop.
      `--midi loopback` sends everything back in through it, for tests.
      CoreMIDI needs none (it calls back on its own thread)
- [x] Clock out and in (2026-12-22). Audio blocks are rendered in bursts;
      `HostUartMidi::beginBlock()` works out when each will be heard,
      smoothed. Out: `HostMidiScheduler` sends every message made in a
      block when the block is heard, clock ticks at their place inside it,
      so MIDI is in time with yiphop's sound. In: bytes are stamped as
      they arrive, and a block takes them a fixed time later (the audio
      latency). Measured on the Mac at 130 BPM with sound (12 s, standard
      deviation of the tick interval): out 0.15 ms, was 6 ms; following
      another yiphop 1.4 ms, was 5.5 ms (the sequencer moves once per
      block, 2.9 ms, as on the Tracker)
- [x] Clock on IRIX (2026-12-22, Tezro, same measurement): out 0.2 ms,
      following 1.9 ms. Timed waits are rounded to 10 ms there (out was
      3 ms), so the scheduler covers the last 20 ms with short sleeps,
      which are rounded to about 1 ms
- [ ] Unexplained on the Tezro: twice, within minutes of booting, the
      sound of two yiphops stopped for 0.4 and 0.7 s at the same moment
      (one dropout each; both runs used `net`). Not seen in the 20 copies
      run after that, with and without `net`. Watch for it
- [x] MIDI in from a real keyboard (2026-12-22): through a generic USB
      adapter and `coremidi` on the Mac, 76 notes on and off, chords and
      velocities all arrived; in a second test 1706 messages, ten
      controllers over their full range and pitch bend (which the firmware
      ignores). Recording notes into a pattern gives the same result from
      MIDI as from the pads, stopped and playing (scripted). Not yet: a
      pedal, program change
- [ ] Clock against real gear and a real Tracker, both ways, with
      `slaveClockComp`; the output's own delay after yiphop's queue is not
      known, so MIDI may lead the sound by a few ms
- [x] Testing without a backend (2026-12-21): input scripts send MIDI in
      (`midi 90 3c 64`), `--midi-log FILE` writes every message in and
      out with its time, and `tests/midi.sh` checks transport in and out,
      the clock rate, the settings that turn them off, and the parser.
      Seen by hand: notes in recorded into a pattern in Rec mode
- [x] Notes and CC out (2026-12-22): `--make-midi-project NAME` writes a
      project that plays MIDI instruments only (docs/MIDI.md), and
      `tests/midi.sh` plays it and checks every message. Firmware quirk
      left as it is: poly aftertouch on a step without a note goes out
      for note 127. To compare with a real Tracker: the same project there
- [x] Clock out in virtual time (2026-12-22): ticks are logged at their
      own times, evenly spaced; `tests/midi.sh` checks it
- [x] `coremidi` (Mac, 2026-12-21): yiphop is always a virtual
      "yiphop" source and destination; `--midi-port NAME` also connects
      to the sources and destinations whose names contain NAME. Uses the
      MIDIPacketList calls (deprecated since macOS 11, still working);
      the UMP calls can follow with the `net` backend's UMP code.
      `tests/midi.sh` loops yiphop's own source back in; checked by hand
      with another program sending to the "yiphop" destination, and
      out and back in through the IAC bus. Not yet tried: a USB interface
- [ ] `libmd` (IRIX): written (2026-12-21, `src/platforms/libmd/`) from
      the header and man pages; builds with MIPSpro and sends (2026-12-22:
      start, stop and every clock tick out to the Software Synth
      interface, no errors; `--midi-port` picks an interface by name and
      reports a wrong one). MIDI in too: through an internal interface
      (`startmidi -n yiphoptest -d internal`, removed afterwards with
      `stopmidi -n yiphoptest`) one yiphop received start, stop and every
      clock tick from another. An internal interface does not echo a
      program's output to its own input.
      Every libmd call on the MIDI thread (libmd is not thread-safe),
      `mdSend`/`mdReceive` only once `select` says the port is ready,
      MD_NOSTAMP, received SysEx dropped. Still to do: a serial interface
      on the Tezro and the Octane
- [x] `net` (2026-12-21, `HostNetMidi.h`, `HostUmp.h`): Host on a UDP
      port (5673 by default) accepting every invitation, and Client of
      the hosts given as ADDRESS:PORT (`--midi-port 5674,HOST:5673`),
      inviting again whenever a session ends; ping, timeout, bye; UMP
      Data with sequence numbers, two FEC repeats, Zero Length commands
      when idle, answers to Retransmit Requests; in order on receiving,
      with a Retransmit Request after a gap and going on without it
      after 300 ms. MIDI 1.0 out as UMP types 1 and 2; types 1, 2 and 4
      in (`ump_check` tests the conversion). `tests/midi.sh` runs a
      session between two yiphops. Not done: discovery, authentication,
      a lossy-network test (needs a test-only option to drop packets)
- [ ] `net` discovery: mDNS `_midi2._udp` on the Mac (Bonjour's
      `dns_sd`), so Audio MIDI Setup lists yiphop; on IRIX by address
- [x] `net` between yiphop on the Mac and on the Tezro (2026-12-22):
      clock, start and stop both ways, every message in order, no
      dropouts; clock jitter on arrival 3.0-3.6 ms (0.15-0.18 when sent),
      about 1 message in 100 10 ms or more late, 43 ms at worst. Pings
      varied from 2 to 27 ms at the time. The MIDI test project too:
      all 2676 messages in order each way; 99% within 6 ms of the fastest
      to the Tezro and 37 ms from it. The late ones point to the Mac's
      Wi-Fi, not yiphop: between two yiphops on one machine none was more
      than 2.6 ms late (Mac and Tezro), the Mac's pings to its own router
      took up to 33 ms, the Tezro's (wired) under 0.4 ms. To confirm with
      the Mac on a cable
- [ ] `net` interop with other programs. Done with macOS (2026-12-21, a
      Network MIDI 2 session in Audio MIDI Setup, MIDI 2.0 protocol, port
      5004): yiphop invited it and showed as a connected peer; transport and every clock tick went both ways
      (through the session's CoreMIDI endpoint to a second yiphop), and
      notes and a controller sent into the session arrived intact.
      From the Tezro as well (2026-12-22): the MIDI test project through
      the Mac's session into FluidSynth, every message in order, and it
      sounded right.
      Not tried: macOS inviting yiphop (Add in MIDI Network Setup)
- [ ] Faithful to the Tracker: what it sends for a project (notes, CC,
      clock, transport) and how it answers input, checked against a real
      Tracker with a MIDI interface
- [x] Choosing ports (2026-12-22): `midiHost.backend` and `midiHost.port`
      in the settings file, overridden by `--midi` and `--midi-port`;
      `tests/midi.sh` checks both
- [x] `docs/MIDI.md` (2026-12-22): setting up each backend (startmidi on
      IRIX, Audio MIDI Setup on the Mac, the network); SECURITY.md says
      what listening for network MIDI exposes
- [x] Fix [#19](https://github.com/littlejackal/yiphop/issues/19): choose the
      MIDI device and port in Config, while running

## M7 onward: IRIX builds and hardware (Octane/Tezro first, O2 later)

- [ ] **Byte order.** IRIX on MIPS is big-endian; the Tracker's files are
      little-endian.
  - [x] Open a project on the SGI and save it: the files are byte for byte
        those the Mac saves (`tests/files.sh`)
  - [x] Older file versions on big-endian: project files from version 1 to
        17, patterns 1-5 and instruments 1-8 give the same project and
        sound as on the Mac (`tests/files.sh`)
  - [x] MOD/IT import and IT export: the same files as on the Mac
        (`tests/files.sh`)
  - [x] The config (`strMtConfig`) is no longer a file: the settings are
        text, which moves between machines
  - [ ] Stream reads through `readSectorsAsync` (the Teensy's DMA path)
        are not swapped; the host has no async reads, so this does not run
  - [ ] Audit other code that reinterprets bytes as words (`memcpy` of
        several samples, unions, casts of buffers); `YIPHOP_LITTLE_ENDIAN`
        (src/core/include/cpp98.h) is the switch. Done so far: `load2()` in
        `play_memory_read.h`
  - [ ] Pointer size is 4 bytes on n32: `SampleAddress32` holds the pointer
        itself there; check it
- [ ] IRIX platform layer: images through IFL, not started (serial MIDI
      through libmd is M6)
- [ ] SDL2 on IRIX from https://github.com/techomancer/SDL (user's choice):
      build it on the Tezro, then `make irix-n32 SDL=1` adds the
      SDL window and sound beside X11 and dmedia; X11 stays the fallback
      that needs nothing installed. SDL2 API only, never SDL3: the window
      uses 2.0.0 calls, the sound the audio queue (SDL_QueueAudio 2.0.4,
      SDL_DequeueAudio 2.0.5), so the SGI's SDL must be 2.0.5 or later. The
      Mac builds against Homebrew's sdl2-compat (the SDL2 API over SDL3),
      so a behaviour difference of real SDL2 would show only on the SGI
- [ ] O2 support

## M8: releases (not started)

Ready-made downloads on GitHub Releases, with CI and packaging:

- [x] One command that runs every test, for CI: `make test`
- [ ] Fix [#17](https://github.com/littlejackal/yiphop/issues/17): macOS
- [ ] Fix [#18](https://github.com/littlejackal/yiphop/issues/18): IRIX
  - [x] `tools/release-irix.sh` makes a `.tar.gz` and an `inst` package
        with a desktop icon (`.tardist`) from one binary
  - [x] Installing the `.tardist` with `inst` and removing it again, which
        leaves nothing behind (Tezro, 6.5.30)
  - [x] The icon in the Icon Catalog, after logging in again
- [ ] Fix [#22](https://github.com/littlejackal/yiphop/issues/22): started
      from its icon, yiphop also opens a window with its output

## Notes

- The remote shell on the SGI is csh: `rsh host 'setenv PATH ...; cmd'`,
  not `PATH=... cmd`.
- Once, `rcp`/`grcp` failed with "rcmd: socket: Operation not permitted"
  shortly after the SGI booted while `rsh` worked; it worked again later.
  `rsh host 'cat > file' < file` works as a fallback.
