#!/bin/sh
# Every test suite, for make test, which builds first:
#
#   make test                    all of them
#   make test SUITES="midi keys" only these
#   make test SERIAL=1           one at a time (a machine with one CPU)
#
# The suites that run in virtual time give the same result however busy the
# machine is, so they run at the same time. midi has parts in real time (two
# yiphops talking to each other) and runs alone, after them.
#
# Prints a line for each suite, with the end of its output if it failed; the
# whole output is in build/scratch/test/SUITE.log. Exits 1 if any failed.

set -u

dir=`dirname "$0"`
root=`cd "$dir/.." && pwd`
logs="$root/build/scratch/test"
MAKE=true # already built: the suites that build must not, all at once
export MAKE

suites=${SUITES:-"generated references screenshots files config keys recorder midi"}
for s in $suites; do
    [ -f "$root/tests/$s.sh" ] || { echo "no test suite \"$s\" (tests/$s.sh)" >&2; exit 2; }
done

rm -rf "$logs"
mkdir -p "$logs"

suite() { # NAME: run it and say how it went
    if "$root/tests/$1.sh" >"$logs/$1.log" 2>&1 </dev/null; then
        echo "ok    $1"
        : >"$logs/$1.ok"
    else
        code=$?
        # In one write, so that suites failing together stay apart.
        { echo "FAIL  $1 (exit code $code)"
          tail -40 "$logs/$1.log" | sed 's/^/      /'
          # The scripts stop (set -e) where yiphop itself fails.
          [ -s "$logs/$1.log" ] ||
              echo "      no output: see yiphop's logs in build/scratch/$1-test"
        } >"$logs/$1.failed"
        cat "$logs/$1.failed"
    fi
    grep 'skipped' "$logs/$1.log" | sed 's/^/      /'
}

pids=
trap 'kill $pids 2>/dev/null; echo "interrupted"; exit 130' 1 2 15

last=
for s in $suites; do
    if [ "$s" = midi ]; then
        last=midi
    elif [ "${SERIAL:-0}" = 1 ]; then
        suite "$s"
    else
        suite "$s" &
        pids="$pids $!"
    fi
done
wait
pids=
[ -z "$last" ] || suite "$last"

# A suite counts only if it said ok, so one that was killed is a failure too.
bad=
for s in $suites; do
    [ -f "$logs/$s.ok" ] || bad="$bad $s"
done
if [ -n "$bad" ]; then
    echo "FAILED:$bad (output in build/scratch/test)"
    exit 1
fi
echo "all test suites pass"
