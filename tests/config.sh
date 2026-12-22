#!/bin/sh
# The settings file: change settings through the UI with the
# input scripts in tests/config/, and check that the text settings file
# changes exactly as tests/config/NAME.expect says and keeps its values
# across a restart.
#
#   tests/config.sh            all cases
#   tests/config.sh NAME ...   only these cases
#
# Plain sh and the yiphop binary: runs on the Mac and on IRIX. Working
# files go in build/scratch/config-test/.

set -eu

dir=`dirname "$0"`
root=`cd "$dir/.." && pwd`
case `uname -s` in
    IRIX*) default_target=irix-n32 ;;
    *) default_target=macos-`uname -m` ;;
esac
target=${TARGET:-$default_target}
bin="$root/build/$target/yiphop"
work="$root/build/scratch/config-test"

[ -x "$bin" ] || { echo "no $bin: build it first (make $target; gmake on IRIX)"; exit 2; }

run() { # CONFIG [SCRIPT]: a short headless run with that settings file
    if [ $# -gt 1 ]; then
        "$bin" --headless --audio none --virtual-time --data-dir "$work/data" --config "$1" \
            --input-script "$2" > "$1.log" 2>&1
    else
        "$bin" --headless --audio none --virtual-time --seconds 1 --data-dir "$work/data" \
            --config "$1" > "$1.log" 2>&1
    fi
}

rm -rf "$work"
mkdir -p "$work"

# The base: the settings a new data folder starts with.
run "$work/base.txt"
[ -f "$work/base.txt" ] || { echo "FAIL: no settings file written"; exit 1; }
[ ! -f "$work/base" ] || { echo "FAIL: a binary settings file was written"; exit 1; }

if [ $# -gt 0 ]; then
    cases="$*"
else
    cases=`cd "$root/tests/config" && ls *.script | sed 's/\.script$//'`
fi

failed=0
for name in $cases; do
    cfg="$work/$name"
    problems=""
    cp "$work/base.txt" "$cfg.txt"
    run "$cfg.txt" "$root/tests/config/$name.script"

    # Exactly the expected lines changed.
    diff "$work/base.txt" "$cfg.txt" | sed -n 's/^> //p' > "$cfg.changed" || true
    if ! cmp -s "$cfg.changed" "$root/tests/config/$name.expect"; then
        problems="$problems changes"
        diff "$root/tests/config/$name.expect" "$cfg.changed" | sed 's/^/    /' || true
    fi
    # On the next start yiphop reads the text back, and nothing moves.
    cp "$cfg.txt" "$cfg.before-restart.txt"
    run "$cfg.txt"
    grep -q 'not understood' "$cfg.txt.log" && problems="$problems restart-read"
    cmp -s "$cfg.txt" "$cfg.before-restart.txt" || problems="$problems restart-kept"

    if [ -z "$problems" ]; then
        echo "ok   $name (`wc -l < "$cfg.changed" | tr -d ' '` settings changed)"
    else
        echo "FAIL $name:$problems"
        failed=`expr $failed + 1`
    fi
done

if [ $failed -eq 0 ]; then
    echo "all settings cases pass"
else
    echo "$failed settings cases failed"
    exit 1
fi
