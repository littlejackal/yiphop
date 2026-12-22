#!/bin/sh
# Reference renders: export a few projects from tests/projects to WAV (song
# master and stems) with the desktop build, and compare against the checksums
# in tests/references.cksum.
#
#   tests/references.sh render   render into build/scratch/references/ and rewrite
#                                the manifest (run once, from known-good code)
#   tests/references.sh check    render into build/scratch/references-check/ and
#                                compare with the manifest (default)
#
# The WAVs are not committed (they come from tests/projects, which is not
# part of the source); the manifest of their checksums is.

set -eu

mode=${1:-check}
dir=`dirname "$0"`
root=`cd "$dir/.." && pwd`
# TARGET: the build to test (default: this Mac's; --render needs no window).
# MAKE, JOBS: the make to build it with and its parallel flag (make, -j8;
# gmake on IRIX).
case `uname -s` in
    IRIX*) default_target=irix-n32; default_make=gmake ;;
    *) default_target=macos-`uname -m`; default_make=make ;;
esac
target=${TARGET:-$default_target}
bin="$root/build/$target/yiphop"
projects="$root/tests/projects"
manifest="$root/tests/references.cksum"

# From Polyend's free Tracker AE projects (docs/TESTING.md). Between them:
# single shot, ping-pong, wavetable and granular instruments (bbopp), beat
# slices (Roller Workout), full scale with clipping
# (Roller Workout), a quiet song (RATACID), and the older project format
# the AE shipped with (the two Legowelt projects).
refs="Bogdan Raczynski - bbopp
Pete Cannon - Roller Workout
TECHNOOTJE - LEGOWELT
RATACID - LEGOWELT"

case "$mode" in
    render) out="$root/build/scratch/references" ;;
    check) out="$root/build/scratch/references-check" ;;
    *)
        echo "usage: $0 [render|check]" >&2
        exit 2
        ;;
esac

# Always build first, so a failed build cannot leave an old binary to test.
# MAKE and JOBS: the GNU make to build with (gmake on IRIX) and its jobs.
(cd "$root" && ${MAKE:-$default_make} ${JOBS--j8} "$target") >/dev/null || { echo "build failed" >&2; exit 1; }
# Without the test projects (docs/TESTING.md) a check is skipped, so that
# make check works on a fresh clone; REQUIRE_PROJECTS=1 makes it fail
# instead. Some but not all of them is always an error, as is render.
present=`echo "$refs" | while read -r p; do if [ -f "$projects/$p/project.mt" ]; then echo "$p"; fi; done`
missing=`echo "$refs" | while read -r p; do if [ ! -f "$projects/$p/project.mt" ]; then echo "$p"; fi; done`
if [ -n "$missing" ]; then
    if [ -z "$present" ] && [ "$mode" = check ] && [ "${REQUIRE_PROJECTS:-0}" != 1 ]; then
        echo "reference renders skipped: no test projects in tests/projects (see docs/TESTING.md)"
        exit 0
    fi
    echo "missing test projects in tests/projects (see docs/TESTING.md):" >&2
    echo "$missing" | sed 's/^/  /' >&2
    exit 1
fi

data="$root/build/scratch/render-data"
rm -rf "$data" "$out"
mkdir -p "$data/Projects" "$out"
cp -R "$root/oem-data/System" "$data/"

failed=0
echo "$refs" | while read -r name; do
    dir="$projects/$name"
    if [ ! -f "$dir/project.mt" ]; then
        echo "FAILED: $name (no project.mt in tests/projects)" >&2
        touch "$data/failed"
        continue
    fi
    cp -R "$dir" "$data/Projects/$name"
    for kind in song stems; do
        rm -rf "$data/Export" "$data/Workspace"
        if ! "$bin" --data-dir "$data" --render "$kind" --project "$name" >"$data/log.txt" 2>&1; then
            echo "FAILED: $name ($kind)" >&2
            cat "$data/log.txt" >&2
            touch "$data/failed"
            continue
        fi
        mkdir -p "$out/$name/$kind"
        find "$data/Export" -name '*.wav' -exec cp {} "$out/$name/$kind/" \;
    done
    rm -rf "$data/Projects/$name"
    echo "rendered: $name"
done

# The loop runs in a subshell (it reads from a pipe), so it reports
# failures through a file.
[ -e "$data/failed" ] && failed=1

# Each file's POSIX cksum (CRC-32 and length): built into IRIX and macOS,
# light on old CPUs, and enough to see that a file changed. Printed as
# "CRC LENGTH  NAME" here, so every system writes the same line.
cksums() {
    find . -name "$1" | sed 's|^\./||' | LC_ALL=C sort | while read -r f; do
        set -- `cksum <"$f"`
        echo "$1 $2  $f"
    done
}
(cd "$out" && cksums '*.wav') >"$out/checksums"

if [ "$mode" = render ]; then
    mdir=`dirname "$manifest"`
    mkdir -p "$mdir"
    cp "$out/checksums" "$manifest"
    echo "wrote `wc -l <"$manifest" | tr -d ' '` checksums to tests/references.cksum"
    exit $failed
fi

if diff "$manifest" "$out/checksums" >"$out/diff.txt"; then
    echo "all `wc -l <"$manifest" | tr -d ' '` files match the references"
    exit $failed
fi
echo "MISMATCH (< reference, > this build):" >&2
cat "$out/diff.txt" >&2
exit 1
