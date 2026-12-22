#!/bin/sh
# Checks that the sources made by tools are current (OemData.cpp, the swap
# tables), and the small functions level_check tests. Part of make check and
# make test, which build what it runs.
#
# The swap tables need python3 and clang++ (the Mac); without them they are
# skipped with a note.

set -eu

dir=`dirname "$0"`
cd "$dir/.."
case `uname -s` in
    IRIX*) default_target=irix-n32 ;;
    *) default_target=macos-`uname -m` ;;
esac
target=${TARGET:-$default_target}

for f in build/host/generate_oem_data "build/$target/level_check"; do
    [ -x "$f" ] || { echo "no $f: run make check or make test"; exit 2; }
done

failed=0
if command -v python3 >/dev/null 2>&1 && command -v clang++ >/dev/null 2>&1; then
    tools/genswap.py --check || failed=1
else
    echo "swap tables skipped: needs python3 and clang++"
fi
build/host/generate_oem_data --check || failed=1
"build/$target/level_check" || failed=1
exit $failed
