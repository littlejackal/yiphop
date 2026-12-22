# Security

yiphop is a hobby project, written largely with AI coding assistants
([VIBECODED-APPLICATION.md](VIBECODED-APPLICATION.md)). There are no
planned security updates and no supported versions: fixes, when there are
any, go into `main`.

## What to keep in mind

- **IRIX itself gets no security updates** and has not for a long time.
  yiphop is not expected to add much to the concerns you should already
  have about an IRIX machine on a network.
- **Network MIDI is the only network code, and it is off unless you turn
  it on** (`--midi net`, Config › MIDI › MIDI device › Network, or
  `midiHost.backend = net` in the settings file;
  [docs/MIDI.md](docs/MIDI.md)). Then yiphop listens on a UDP port (5673
  unless you choose another) on every network interface and accepts a
  session from anyone who asks: Network MIDI 2.0 has optional
  authentication, which yiphop does not do, and nothing it sends is
  encrypted. Anyone who can reach that port can play notes and start or
  stop playback. Use it on a network you trust, behind a firewall, or
  with `--midi-port 0,HOST:PORT` so that yiphop only invites and does not
  listen. The parsing of what arrives is yiphop's own code, written for
  this and checked against the specification, but not hardened against
  packets made to break it. yiphop talks to no servers.
- **Files you open are trusted.** The project, instrument, sample and
  import parsers come from the Tracker's firmware, which reads files from
  its own SD card. They are not hardened against files made to break
  them (see [#1](https://github.com/littlejackal/yiphop/issues/1) for one known read past the data).
  Open projects only from people you trust, and back them up first.
- **The data folder** (`~/.yiphop` by default, or `--data-dir`) is read
  and written with your own permissions. yiphop needs no special
  privileges; don't run it as root.

## Reporting a problem

Open an issue. If you'd rather not describe it in public, use GitHub's
private vulnerability reporting on the repository, where it is enabled.
Reports are looked at as time allows; there is no promised response time.
