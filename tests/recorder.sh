#!/bin/sh
# The Sample Recorder: play a known WAV into it (--audio-in), record it with
# the input script below, save it, and check that the saved file holds the
# same samples.
#
# Plain sh, yiphop and compare_wav: runs on the Mac and on IRIX. Working
# files go in build/scratch/recorder-test/.

set -eu

dir=`dirname "$0"`
root=`cd "$dir/.." && pwd`
case `uname -s` in
    IRIX*) default_target=irix-n32 ;;
    *) default_target=macos-`uname -m` ;;
esac
target=${TARGET:-$default_target}
bin="$root/build/$target/yiphop"
compare="$root/build/$target/compare_wav"
work="$root/build/scratch/recorder-test"

for f in "$bin" "$compare"; do
    [ -x "$f" ] || { echo "no $f: build it first (make $target; gmake on IRIX)"; exit 2; }
done

rm -rf "$work"
mkdir -p "$work/data"

# The stress project's first sample is the sound to record.
"$bin" --data-dir "$work/data" --make-stress-project Source > "$work/source.log" 2>&1
source="$work/data/Projects/Source/samples/instr01.wav"

# Open the recorder, record 5.5 s, save it as "t".
cat > "$work/script" <<END
4000 key alt+r
4500 key f8
10000 key f8
11000 key f8
12000 key t
12500 key f8
15000 quit
END
"$bin" --headless --audio none --virtual-time --data-dir "$work/data" --audio-in "$source" \
    --input-script "$work/script" > "$work/record.log" 2>&1

saved="$work/data/Recordings/t.wav"
[ -f "$saved" ] || { echo "FAIL: nothing was saved (see $work/record.log)"; exit 1; }
"$compare" "$source" "$saved" > "$work/compare.txt"
if grep 'difference identical' "$work/compare.txt" > /dev/null; then
    echo "ok: the recording is identical to what was played"
else
    echo "FAIL: the recording differs from what was played:"
    cat "$work/compare.txt"
    exit 1
fi
