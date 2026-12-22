#!/bin/sh
# Screenshot references: open each test project below headless on virtual
# time, visit the main screens with input scripts, and compare the PNGs' checksums
# with tests/screenshots.cksum. Virtual time (--virtual-time) makes each run
# draw the same pixels; M4 checks every change to drawing against these.
#
#   tests/screenshots.sh render   draw into build/scratch/screenshots/ and
#                                 rewrite the manifest (from known-good code)
#   tests/screenshots.sh check    draw into build/scratch/screenshots-check/
#                                 and compare with the manifest (default)
#
# Like the audio references, only the checksums are committed: the screens show
# tests/projects, which is not part of the source. After a mismatch, the
# PNGs of both runs are in build/scratch (render from the old code to get the
# reference images back).
set -eu

mode=${1:-check}
dir=`dirname "$0"`
root=`cd "$dir/.." && pwd`
# TARGET: the build to test (default: this Mac's).
case `uname -s` in
    IRIX*) default_target=irix-n32; default_make=gmake ;;
    *) default_target=macos-`uname -m`; default_make=make ;;
esac
target=${TARGET:-$default_target}
bin="$root/build/$target/yiphop"
projects="$root/tests/projects"
manifest="$root/tests/screenshots.cksum"
# From Polyend's free Tracker AE projects (docs/TESTING.md): one with many
# instruments and slices (Tracker Hardcore), one with wavetable and
# granular instruments (bbopp). The PNGs are PROJECT/SCREEN.png.
shot_projects="Pete Cannon - Tracker Hardcore
Bogdan Raczynski - bbopp"

case "$mode" in
    render) out="$root/build/scratch/screenshots" ;;
    check) out="$root/build/scratch/screenshots-check" ;;
    *)
        echo "usage: $0 [render|check]" >&2
        exit 2
        ;;
esac

# MAKE and JOBS: the GNU make to build with (gmake on IRIX) and its jobs.
(cd "$root" && ${MAKE:-$default_make} ${JOBS--j8} "$target") >/dev/null || { echo "build failed" >&2; exit 1; }
# Without the test projects (docs/TESTING.md) a check is skipped, so that
# make check works on a fresh clone; REQUIRE_PROJECTS=1 makes it fail
# instead. Some but not all of them is always an error, as is render.
present=`echo "$shot_projects" | while read -r p; do if [ -f "$projects/$p/project.mt" ]; then echo "$p"; fi; done`
missing=`echo "$shot_projects" | while read -r p; do if [ ! -f "$projects/$p/project.mt" ]; then echo "$p"; fi; done`
if [ -n "$missing" ]; then
    if [ -z "$present" ] && [ "$mode" = check ] && [ "${REQUIRE_PROJECTS:-0}" != 1 ]; then
        echo "screenshots skipped: no test projects in tests/projects (see docs/TESTING.md)"
        exit 0
    fi
    echo "missing test projects in tests/projects (see docs/TESTING.md):" >&2
    echo "$missing" | sed 's/^/  /' >&2
    exit 1
fi

work="$root/build/scratch/screenshot-run"
rm -rf "$out" "$work"
mkdir -p "$out" "$work/home/Music"
# A fixed home folder: the browsers list it as Home.
echo "x" >"$work/home/notes.txt"

# name|script. The project opens about 6 s in (virtual time); each script
# acts from 8 s and quits, the screenshot being the screen at quit. Buttons
# are listed in docs/INPUT-SCRIPTS.md.
screens="pattern|8000 tap button 22;9000 quit
pattern-playing|8000 tap button 22;8500 tap button 23;11000 quit
song|8000 tap button 17;9000 quit
instrument|8000 tap button 8;9000 quit
pattern-instrument-column|8000 tap button 19;9000 quit
performance|8000 tap button 9;9000 quit
file|8000 tap button 10;9000 quit
file-manager|8000 tap button 10;8500 tap button 7;10000 quit
open-project|8000 tap button 10;8500 tap button 1;10000 quit
config|8000 tap button 11;9000 quit
master|8000 tap button 12;9000 quit
sample-loader|8000 tap button 13;10000 quit
sample-playback|8000 tap button 14;9000 quit
sample-editor|8000 tap button 15;9000 quit
sample-recorder|8000 tap button 16;9000 quit"

echo "$shot_projects" | while read -r project; do
    mkdir -p "$out/$project"
    echo "$screens" | while IFS='|' read -r name actions; do
        data="$work/data"
        rm -rf "$data"
        mkdir -p "$data/Projects"
        cp -R "$root/oem-data/System" "$data/"
        cp -R "$projects/$project" "$data/Projects/"
        echo "$actions" | tr ';' '\n' >"$work/script"
        if ! HOME="$work/home" "$bin" --headless --virtual-time --data-dir "$data" \
            --project "$project" --input-script "$work/script" \
            --screenshot "$out/$project/$name.png" >"$work/log.txt" 2>&1; then
            echo "FAILED: $project/$name" >&2
            cat "$work/log.txt" >&2
            touch "$work/failed"
        fi
    done
done

failed=0
[ -e "$work/failed" ] && failed=1

# Each file's POSIX cksum (CRC-32 and length): built into IRIX and macOS,
# light on old CPUs, and enough to see that a file changed. Printed as
# "CRC LENGTH  NAME" here, so every system writes the same line.
cksums() {
    find . -name "$1" | sed 's|^\./||' | LC_ALL=C sort | while read -r f; do
        set -- `cksum <"$f"`
        echo "$1 $2  $f"
    done
}
(cd "$out" && cksums '*.png') >"$out/checksums"

if [ "$mode" = render ]; then
    cp "$out/checksums" "$manifest"
    echo "wrote `wc -l <"$manifest" | tr -d ' '` screenshot checksums to tests/screenshots.cksum"
    exit $failed
fi

if diff "$manifest" "$out/checksums" >"$out/diff.txt"; then
    echo "all `wc -l <"$manifest" | tr -d ' '` screenshots match the references"
    exit $failed
fi
echo "SCREENSHOT MISMATCH (< reference, > this build; PNGs in build/scratch/screenshots-check):" >&2
cat "$out/diff.txt" >&2
exit 1
