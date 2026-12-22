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

Either in the settings file (`.config.set` in the data folder), which
yiphop writes with a comment above each line:

```
midiHost.backend = net
midiHost.port = 5673,192.168.1.6:5673
```

or on the command line, which wins over the settings file for that run:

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

## Testing and troubleshooting

- `--midi-log FILE` (or `-` for the terminal) writes every message in
  and out with the time in milliseconds: `3002 out FA` is a start sent 3
  seconds in.
- Input scripts can send MIDI in: `5000 midi 90 3c 64`
  ([INPUT-SCRIPTS.md](INPUT-SCRIPTS.md)).
- yiphop's log (`Logs/yiphop.log` in the data folder) says which ports a
  backend opened and when network sessions start and end.
- `tests/midi.sh` checks MIDI on this machine without any hardware
  ([TESTING.md](TESTING.md)).
