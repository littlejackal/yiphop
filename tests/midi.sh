#!/bin/sh
# MIDI on the host (milestone M6): MIDI in from input scripts, and what
# yiphop sends in the MIDI log (--midi-log). Checks that MIDI start and
# stop drive the sequencer and go out again, that the clock goes out at 24
# ticks a beat, that the MIDI settings switch these off, that the parser
# splits MIDI in into the right messages, and that the MIDI thread carries
# messages out and back in (--midi loopback), that the MIDI test project
# sends the right notes and controllers, on macOS CoreMIDI, the UMP
# conversion, a Network MIDI 2.0 session between two yiphops, and changing the
# MIDI device in the Config menu while playing.
#
#   tests/midi.sh
#
# Plain sh and the yiphop binary: runs on the Mac and on IRIX. Needs no
# test data. Working files go in build/scratch/midi-test/.

set -eu

dir=`dirname "$0"`
root=`cd "$dir/.." && pwd`
case `uname -s` in
    IRIX*) default_target=irix-n32 ;;
    *) default_target=macos-`uname -m` ;;
esac
target=${TARGET:-$default_target}
bin="$root/build/$target/yiphop"
work="$root/build/scratch/midi-test"

[ -x "$bin" ] || { echo "no $bin: build it first (make $target; gmake on IRIX)"; exit 2; }

rm -rf "$work"
mkdir -p "$work"
failed=0

run() { # NAME SETTINGS...: a headless run of tests/midi/NAME.script with
        # those settings lines; the MIDI log is $work/NAME.midi. $backend
        # and $port, if set, are passed as --midi and --midi-port. Virtual
        # time, unless $clock is "real".
    name=$1
    shift
    rm -rf "$work/data"
    mkdir -p "$work/data"
    for line in "$@"; do
        echo "$line" >> "$work/data/.config.set"
    done
    if [ "${clock:-virtual}" = real ]; then virtual=; else virtual=--virtual-time; fi
    "$bin" --headless --audio none $virtual --data-dir "$work/data" \
        ${backend:+--midi "$backend"} ${port:+--midi-port "$port"} \
        --input-script "$dir/midi/$name.script" --midi-log "$work/$name.midi" \
        > "$work/$name.log" 2>&1
}

check() { # NAME WHAT EXPECTED ACTUAL
    if [ "$3" = "$4" ]; then
        :
    else
        echo "FAIL $1: $2"
        echo "  expected: $3"
        echo "  got:      $4"
        failed=`expr $failed + 1`
    fi
}

# Messages other than the clock, in order, as "in FA out FA ...".
messages() {
    awk '$3 != "F8" { printf "%s%s", sep, $2; for (i = 3; i <= NF; i++) printf " %s", $i; sep = " | " }' "$1"
}

# Clock ticks out between the first two times given.
ticks() { # FILE FROM TO
    awk -v from="$2" -v to="$3" '$2 == "out" && $3 == "F8" && $1 >= from && $1 < to { n++ } END { print n + 0 }' "$1"
}

# MIDI start and stop in drive the sequencer and go out; so does Play.
run transport midi.clkIn=0 midi.clkOut=1 midi.transportIn=1 midi.transportOut=1
check transport "start and stop, in and out" \
    "in FA | out FA | in FC | out FC | out FA | out FC" \
    "`messages "$work/transport.midi"`"
# A new project plays at 130 BPM: 52 ticks a second.
n=`ticks "$work/transport.midi" 2100 3100`
if [ "$n" -lt 50 ] || [ "$n" -gt 54 ]; then
    check transport "clock ticks in one second at 130 BPM" "50-54" "$n"
fi
# And they are evenly spaced (19.23 ms), wherever in an audio block they fall.
uneven=`awk '$3 == "FC" { last = 0 }
    $2 == "out" && $3 == "F8" {
        if (last > 0 && ($1 - last < 19.1 || $1 - last > 19.4)) n++
        last = $1
    }
    END { print n + 0 }' "$work/transport.midi"`
check transport "clock ticks not 19.1-19.4 ms apart" 0 "$uneven"

# With the settings off nothing goes out, and MIDI start does not play.
run transport midi.clkIn=0 midi.clkOut=0 midi.transportIn=0 midi.transportOut=0
check transport-off "nothing out" "in FA | in FC" "`messages "$work/transport.midi"`"
check transport-off "no clock" "0" "`ticks "$work/transport.midi" 0 99999`"

# The parser: running status, velocity 0, real time inside a message,
# SysEx skipped, system common ending running status.
run parse midi.notesInMode=1
check parse "messages in" \
    "in 90 3C 64 | in 80 3C 00 | in 90 3E 64 | in 3E 00 | in 40 64 | in 90 43 64 | in 43 00 | in F2 10 02 | in B1 07 64 | in C1 05" \
    "`messages "$work/parse.midi"`"
check parse "clock byte inside a message" "1" "`grep -c ' in F8$' "$work/parse.midi"`"

# The MIDI thread: with the loopback backend, what goes out comes back in
# (the Tracker ignores it: transport and clock in are off). Virtual time waits
# for the thread, so a busy machine changes nothing.
backend=loopback run loopback midi.clkIn=0 midi.clkOut=1 midi.transportIn=0 midi.transportOut=1
backend=
check loopback "start and stop out, then back in" \
    "out FA | in FA | out FC | in FC" \
    "`messages "$work/loopback.midi"`"
out=`grep -c ' out F8$' "$work/loopback.midi" || true`
back=`grep -c ' in F8$' "$work/loopback.midi" || true`
if [ "$out" -lt 20 ] || [ "$back" -ne "$out" ]; then
    check loopback "every clock tick back in" "$out ticks out and in" "$out out, $back in"
fi

# The settings file chooses the backend (midiHost.backend), and --midi
# overrides it.
run loopback midiHost.backend=loopback midi.clkIn=0 midi.clkOut=1 midi.transportIn=0 midi.transportOut=1
check settings "midiHost.backend = loopback" \
    "out FA | in FA | out FC | in FC" \
    "`messages "$work/loopback.midi"`"
backend=none run loopback midiHost.backend=loopback midi.clkIn=0 midi.clkOut=1 midi.transportIn=0 midi.transportOut=1
backend=
check settings "--midi none overrides it" "out FA | out FC" \
    "`messages "$work/loopback.midi"`"

# CoreMIDI (macOS builds): yiphop's own source, connected back to its input
# with --midi-port yiphop, carries the same messages through the MIDI server. In
# real time: the server is another process, which virtual time cannot wait for.
if "$bin" --version | grep '^midi:.*coremidi' > /dev/null; then
    clock=real backend=coremidi port=yiphop run loopback midi.clkIn=0 midi.clkOut=1 midi.transportIn=0 midi.transportOut=1
    clock=
    backend=
    port=
    check coremidi "start and stop out, then back in through CoreMIDI" \
        "out FA | in FA | out FC | in FC" \
        "`messages "$work/loopback.midi"`"
fi

# Notes and controllers out: the MIDI test project (--make-midi-project;
# docs/MIDI.md), its song played once from the Song screen, with the loopback
# backend, so everything also has to come back in.
rm -rf "$work/data"
mkdir -p "$work/data"
printf 'midi.notesOutMode = 1\nmidi.clkOut = 0\nmidi.transportIn = 0\nmidi.transportOut = 1\nmidi.notesInMode = 0\n' \
    > "$work/data/.config.set"
"$bin" --data-dir "$work/data" --make-midi-project "MIDI Test" > "$work/project-make.log" 2>&1 ||
    check project "--make-midi-project" "written" "failed (project-make.log)"
"$bin" --headless --audio none --virtual-time --data-dir "$work/data" --midi loopback \
    --project "MIDI Test" --input-script "$dir/midi/project.script" \
    --midi-log "$work/project.midi" > "$work/project.log" 2>&1
# What went out, by pattern (4 s each, from the start message).
awk -v w="$work/project" '
    $2 != "out" { next }
    $3 == "FA" { start = $1; next }
    $3 == "FC" { exit }
    { p = int(($1 - start + 60) / 4000) + 1
      line = $3; for (i = 4; i <= NF; i++) line = line " " $i
      print line > (w "." p) }' "$work/project.midi"
# Patterns 1, 2 and 4: exactly the messages expected, in order.
for p in 1 2 4; do
    if cmp -s "$dir/midi/project.$p.expected" "$work/project.$p"; then
        :
    else
        check project "messages of pattern $p" "tests/midi/project.$p.expected" "$work/project.$p"
    fi
done
# Pattern 1 plays on the beat: its notes start 125 ms or 250 ms apart.
uneven=`awk '$2 != "out" { next }
    $3 == "FA" { start = $1 }
    $3 ~ /^9/ && $1 < start + 3900 {
        d = $1 - last
        if (last > 0 && (d < 121 || d > 129) && (d < 246 || d > 254)) n++
        last = $1
    }
    END { print n + 0 }' "$work/project.midi"`
check project "notes of pattern 1 off the beat" 0 "$uneven"
# Pattern 3, the load: 31 steps of 8 chords of 3 notes with a controller
# (on channel 4 it is set to aftertouch), on all 16 channels, each note off
# again.
load=`awk '$1 ~ /^9/ { on++; k = substr($1, 2) " " $2; held[k]++; ch[substr($1, 2)] = 1 }
    $1 ~ /^8/ { off++; k = substr($1, 2) " " $2; held[k]-- }
    $1 ~ /^B/ { cc++ }
    $1 ~ /^D/ { at++ }
    END { for (c in ch) n++; for (h in held) if (held[h] > 0) left++
          print on + 0, off + 0, cc + 0, at + 0, n + 0, left + 0 }' "$work/project.3"`
check project "load: notes on, off, controllers, aftertouch, channels, notes left on" \
    "744 744 232 16 16 0" "$load"
# And all of it came back in through the MIDI thread, in the same order.
for way in out in; do
    awk -v way=$way '$2 == way { $1 = ""; $2 = ""; print }' "$work/project.midi" > "$work/project.$way"
done
if cmp -s "$work/project.out" "$work/project.in"; then same=yes; else same=no; fi
check project "every message back in through the loopback" yes "$same"

# UMP conversion (src/tools/ump_check.cpp).
if ! "$root/build/$target/ump_check" > "$work/ump.log" 2>&1; then
    check ump "UMP conversion" "all UMP cases pass" "`grep FAIL "$work/ump.log" | tr '\n' ' '`"
fi

# Network MIDI 2.0: yiphop B invites yiphop A on this machine; A plays and
# stops, and B receives the transport and every clock tick, and follows them
# (its own clock out, a tick for each, says so). In real time
# (the session has timers of its own), on UDP ports 15673 and 15674.
rm -rf "$work/net-a" "$work/net-b"
mkdir -p "$work/net-a" "$work/net-b"
printf 'midi.clkIn = 0\nmidi.clkOut = 1\nmidi.transportIn = 0\nmidi.transportOut = 1\n' \
    > "$work/net-a/.config.set"
printf 'midi.clkIn = 1\nmidi.clkOut = 1\nmidi.transportIn = 1\nmidi.transportOut = 0\n' \
    > "$work/net-b/.config.set"
"$bin" --headless --audio none --data-dir "$work/net-b" --midi net \
    --midi-port 15674,127.0.0.1:15673 --midi-log "$work/net-b.midi" --seconds 8 \
    > "$work/net-b.log" 2>&1 &
netb=$!
sleep 1
"$bin" --headless --audio none --data-dir "$work/net-a" --midi net --midi-port 15673 \
    --input-script "$dir/midi/net.script" --midi-log "$work/net-a.midi" \
    > "$work/net-a.log" 2>&1
wait $netb
check net "start and stop out of A" "out FA | out FC" "`messages "$work/net-a.midi"`"
check net "start and stop into B" "in FA | in FC" "`messages "$work/net-b.midi"`"
out=`grep -c ' out F8$' "$work/net-a.midi" || true`
back=`grep -c ' in F8$' "$work/net-b.midi" || true`
if [ "$out" -lt 20 ] || [ "$back" -ne "$out" ]; then
    check net "every clock tick into B" "$out ticks out and in" "$out out, $back in"
fi
follows=`grep -c ' out F8$' "$work/net-b.midi" || true`
if [ "$follows" -lt `expr $out - 4` ] || [ "$follows" -gt "$out" ]; then
    check net "B follows A's clock" "about $out ticks" "$follows"
fi
if grep 'ended the session (reason 1)' "$work/net-b.log" > /dev/null; then
    ended=yes
else
    ended=no
fi
check net "A ended the session when it quit" yes "$ended"

# Config > MIDI > MIDI device, while running: C starts without MIDI, opens
# Network in the menu, plays the MIDI test project's slow notes to D, and
# chooses Off in the middle of a note. D gets that note's note off before the
# session ends, and C saves the choice but keeps the network's ports.
rm -rf "$work/net-d"
mkdir -p "$work/net-d"
printf 'midiHost.backend = none\nmidiHost.port =\nmidiHost.net = 15673\nmidi.notesOutMode = 1\nmidi.clkOut = 0\nmidi.transportOut = 0\n' \
    > "$work/data/.config.set"
"$bin" --headless --audio none --data-dir "$work/data" --project "MIDI Test" \
    --input-script "$dir/midi/menu.script" --midi-log "$work/net-c.midi" \
    > "$work/net-c.log" 2>&1 &
netc=$!
# D invites C for 10 s, then pauses for 5: start it so that C opens the
# network (at 9 s) in the middle of the 10, and D is there before the notes.
sleep 3
"$bin" --headless --audio none --data-dir "$work/net-d" --midi net \
    --midi-port 0,127.0.0.1:15673 --midi-log "$work/net-d.midi" --seconds 19 \
    > "$work/net-d.log" 2>&1
wait $netc || check menu "C's exit status" 0 "not 0"
sent=`grep -c ' out 9' "$work/net-c.midi" || true`
on=`grep -c ' in 9' "$work/net-d.midi" || true`
off=`grep -c ' in 8' "$work/net-d.midi" || true`
if [ "$on" -lt 1 ] || [ "$on" -ne "$off" ] || [ "$on" -ne "$sent" ]; then
    check menu "every note into D, each with its note off" "$sent on, $sent off" "$on on, $off off"
fi
if grep 'ended the session (reason 1)' "$work/net-d.log" > /dev/null; then
    ended=yes
else
    ended=no
fi
check menu "choosing Off ended the session" yes "$ended"
check menu "settings saved" "midiHost.backend = none | midiHost.net = 15673" \
    "`grep '^midiHost.[bn]' "$work/data/.config.set" | tr '\n' '|' | sed 's/|$//; s/|/ | /'`"

# A backend from the settings file that cannot be opened leaves yiphop
# running without MIDI; one from --midi is an error.
for name in nosuch net; do
    mkdir -p "$work/bad-$name"
    printf 'midiHost.backend = %s\nmidiHost.net = nonsense\n' $name > "$work/bad-$name/.config.set"
    if "$bin" --headless --audio none --virtual-time --seconds 1 --data-dir "$work/bad-$name" \
        > "$work/bad-$name.log" 2>&1; then got=runs; else got=stops; fi
    check unavailable "midiHost.backend = $name" runs "$got"
    if "$bin" --headless --audio none --virtual-time --seconds 1 --data-dir "$work/bad-$name" \
        --midi $name > "$work/bad-$name.log" 2>&1; then got=runs; else got=stops; fi
    check unavailable "--midi $name" stops "$got"
done

if [ $failed -eq 0 ]; then
    echo "all MIDI cases pass"
else
    echo "$failed MIDI checks failed"
    exit 1
fi
