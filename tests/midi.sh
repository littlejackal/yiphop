#!/bin/sh
# MIDI on the host (milestone M6): MIDI in from input scripts, and what
# yiphop sends in the MIDI log (--midi-log). Checks that MIDI start and
# stop drive the sequencer and go out again, that the clock goes out at 24
# ticks a beat, that the MIDI settings switch these off, that the parser
# splits MIDI in into the right messages, and that the MIDI thread carries
# messages out and back in (--midi loopback), on macOS CoreMIDI, the UMP
# conversion, and a Network MIDI 2.0 session between two yiphops.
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
        # and $port, if set, are passed as --midi and --midi-port.
    name=$1
    shift
    rm -rf "$work/data"
    mkdir -p "$work/data"
    for line in "$@"; do
        echo "$line" >> "$work/data/.config.set"
    done
    "$bin" --headless --audio none --virtual-time --data-dir "$work/data" \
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
# (the Tracker ignores it: transport and clock in are off).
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
# with --midi-port yiphop, carries the same messages through the MIDI server.
if "$bin" --version | grep '^midi:.*coremidi' > /dev/null; then
    backend=coremidi port=yiphop run loopback midi.clkIn=0 midi.clkOut=1 midi.transportIn=0 midi.transportOut=1
    backend=
    port=
    check coremidi "start and stop out, then back in through CoreMIDI" \
        "out FA | in FA | out FC | in FC" \
        "`messages "$work/loopback.midi"`"
fi

# UMP conversion (src/tools/ump_check.cpp).
if ! "$root/build/$target/ump_check" > "$work/ump.log" 2>&1; then
    check ump "UMP conversion" "all UMP cases pass" "`grep FAIL "$work/ump.log" | tr '\n' ' '`"
fi

# Network MIDI 2.0: yiphop B invites yiphop A on this machine; A plays and
# stops, and B receives the transport and every clock tick. In real time
# (the session has timers of its own), on UDP ports 15673 and 15674.
rm -rf "$work/net-a" "$work/net-b"
mkdir -p "$work/net-a" "$work/net-b"
for d in net-a net-b; do
    printf 'midi.clkIn = 0\nmidi.clkOut = 1\nmidi.transportIn = 0\nmidi.transportOut = 1\n' \
        > "$work/$d/.config.set"
done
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
if grep 'ended the session (reason 1)' "$work/net-b.log" > /dev/null; then
    ended=yes
else
    ended=no
fi
check net "A ended the session when it quit" yes "$ended"

if [ $failed -eq 0 ]; then
    echo "all MIDI cases pass"
else
    echo "$failed MIDI checks failed"
    exit 1
fi
