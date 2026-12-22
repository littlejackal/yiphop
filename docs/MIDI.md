# MIDI

yiphop stands in for the Tracker's DIN MIDI ports: notes, controllers,
program changes, clock, start, stop and song position go out and come in
as they do on the hardware, under the same settings (Config › MIDI). What
carries them on the computer is a **MIDI backend**:

| Backend | Where | What it reaches |
|---|---|---|
| `none` | all | nothing: the default |
| `coremidi` | macOS | a "yiphop" source and destination other apps can use, and ports by name: USB interfaces, the IAC bus, the Mac's own network sessions |
| `libmd` | IRIX | serial MIDI interfaces linked with `startmidi`, and internal interfaces |
| `net` | macOS, IRIX | Network MIDI 2.0 over UDP: another yiphop, the Mac's Network MIDI 2 sessions, other Network MIDI 2.0 devices |
| `loopback` | all | what goes out comes back in (for tests) |

`yiphop --version` lists the backends a build has.

## Choosing the backend

In **Config › MIDI**, while yiphop runs:

- **MIDI device**: Off, CoreMIDI (on the Mac) or IRIX MIDI (`libmd`), or
  Network (`net`).
- **Port**: the ports found, by name. The first row is no port in
  particular: "Other apps" for CoreMIDI, the default interface for
  `libmd`. Choose the device again to look for new ports. Network has
  no list: its ports and addresses are in the settings file.

Changing either stops playback, takes effect at once and is saved. One
backend is open at a time. "Not available" as the port means the device
could not be opened (yiphop's log says why) and yiphop is running without
MIDI; choose it again to try again.

The settings file (`.config.set` in the data folder) has the same choice,
read when yiphop starts:

```
midiHost.backend = net
midiHost.port = UM-ONE
midiHost.net = 5673,192.168.1.6:5673
```

`midiHost.port` is the port for `coremidi` and `libmd`, `midiHost.net` the
port setting of `net`. The command line wins over both for that run, and
there a backend that cannot be opened is an error:

```bash
yiphop --midi net --midi-port 5673,192.168.1.6:5673
```

What the port setting means depends on the backend; see each below. The
Tracker's own MIDI settings (clock and transport in and out, notes in,
channels) are the `midi.*` lines and Config › MIDI, as on the hardware.

## CoreMIDI (macOS)

`--midi coremidi` makes yiphop a MIDI source and destination called
**yiphop**: other apps (a DAW, a synth) pick it as their output or input,
with nothing else to set up.

`--midi-port NAME` also connects yiphop to the ports whose names contain
NAME, case ignored: a USB interface (`--midi-port "UM-ONE"`), the IAC bus,
or a network session made in Audio MIDI Setup.

The **IAC bus** passes MIDI between apps on one Mac. In Audio MIDI Setup,
choose Window › Show MIDI Studio, double-click **IAC Driver**, tick
**Device is online** and Apply. Then `--midi-port IAC` connects yiphop to
"IAC Driver Bus 1".

## libmd (IRIX)

A serial port reaches IRIX's MIDI library once `startmidi` links it to
the MIDI driver. With a MIDI interface on serial port N (`/dev/ttydN`;
on a Tezro the IOC4 ports are 3 to 6):

```sh
startmidi -n tracker -d /dev/ttyd3             # RS-422 interfaces (the default)
startmidi -n tracker -d /dev/ttyd3 -p rs232    # RS-232 interfaces
startmidi                                      # lists the interfaces
```

Then `yiphop --midi libmd --midi-port tracker`. Without `--midi-port`,
yiphop opens libmd's default interface. `stopmidi -n tracker` removes the
interface again. See startmidi(1) and serial(7) for cables and speeds.
Serial MIDI has not yet been tried with a real interface: so far only
internal interfaces.

An internal interface passes MIDI between programs on one machine:
`startmidi -n test -d internal`. It does not echo a program's own output
back to it.

## Network MIDI 2.0

`--midi net` speaks Network MIDI 2.0 over UDP (the MIDI Association's
specification M2-124-UM). yiphop is always a **host** that others can
connect to, and can also invite hosts itself. The port setting is a
comma-separated list:

- a number: the UDP port yiphop listens on (5673 if none is given; 0: do
  not listen);
- `ADDRESS:PORT`: a host to invite. yiphop keeps inviting until it
  answers, and again whenever the session ends.

Examples:

```bash
yiphop --midi net                                # listen on 5673
yiphop --midi net --midi-port 5674               # listen on 5674
yiphop --midi net --midi-port 0,10.0.0.5:5673    # only invite 10.0.0.5
```

Two yiphops (say a Mac and a Tezro): run one with `--midi net`, and the
other with `--midi net --midi-port 0,ADDRESS:5673` naming the first.

**With the Mac's own Network MIDI 2.0:** in Audio MIDI Setup, choose
Window › Show MIDI Studio and double-click **Network**. Under My
Sessions, Create New Session › **Network MIDI 2**; its details show its
port (5004 by default). Then:

- yiphop joins it: `yiphop --midi net --midi-port 0,127.0.0.1:5004` (or
  the Mac's address from another machine). yiphop appears under the
  session's Connected Peers, and apps reach it through the session's
  CoreMIDI port ("UMP Network ...").
- or the Mac joins yiphop: run `yiphop --midi net`, click **Add** in
  MIDI Network Setup, and give yiphop's address and port 5673 (not yet
  tried).

Older RTP MIDI sessions (the other choice there) are a different protocol
and do not connect to yiphop.

Not yet: yiphop does not announce itself on the network (mDNS), so other
devices need its address and port; and it does not do the protocol's
optional authentication. **Read [SECURITY.md](../SECURITY.md) before
listening on a network you do not trust.**

## Timing

yiphop renders sound a little ahead of when you hear it (Config › System ›
Audio latency). MIDI out waits the same time, so notes and clock go out
together with yiphop's own sound; MIDI in takes effect after the same
time. A lower audio latency makes both quicker.

## Testing and troubleshooting

- `--midi-log FILE` (or `-` for the terminal) writes every message in
  and out with the time in milliseconds, when it arrived or was
  sent: `3002.417 out FA` is a start sent 3 seconds in.
- Input scripts can send MIDI in: `5000 midi 90 3c 64`
  ([INPUT-SCRIPTS.md](INPUT-SCRIPTS.md)).
- yiphop's log (`Logs/yiphop.log` in the data folder) says which ports a
  backend opened and when network sessions start and end.
- `tests/midi.sh` checks MIDI on this machine without any hardware
  ([TESTING.md](TESTING.md)).

### The MIDI test project

The Tracker's MIDI instruments (49-64, one per channel) send notes and
controllers. yiphop can write a project that plays only those:

```bash
yiphop --data-dir DIR --make-midi-project "yiphop MIDI"
yiphop --data-dir DIR --project "yiphop MIDI" --midi coremidi --midi-port "UM-ONE"
```

It has no samples, so yiphop itself stays silent. Turn on MIDI out in
Config › MIDI (`midi.notesOutMode = 1`), or nothing is sent. Four patterns
of 4 s at 120 BPM; the Song screen plays them in turn, the Pattern screen
loops one:

| Pattern | Sends |
|---|---|
| 1 | a C major scale upwards, three notes on each of channels 1 to 8 in turn: a wrong or missing note is easy to hear |
| 2 | velocities (channel 1), chords (2), controllers 1, 5, 7, 11, 64 and program change (3), channel and poly aftertouch (4), cut and fade note offs (5), gate length and a late step (6), roll (7), arpeggio (8) |
| 3 | load: chords and controllers on every step, all 16 channels, about 430 messages a second; still within what a MIDI cable carries |
| 4 | slow single notes on channel 1, C2 to C5, for trying a synth or sampler |

Pattern 2 changes the program and volume of whatever listens on channel 3.
`tests/midi.sh` plays the song and compares what goes out with
`tests/midi/project.*.expected`.
