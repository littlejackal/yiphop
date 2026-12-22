#!/bin/sh
# Project files: what is saved, opened again and imported.
#
#   tests/files.sh            check (default): compare with tests/files.cksum
#   tests/files.sh render     rewrite that manifest (from known-good code)
#
#   save      the generated test project saved under another name: patterns and
#             samples byte for byte, the sound of the tracks without random
#             effects; saved again from there: the same files
#   edit      changes saved, or left in the workspace when yiphop quits and
#             found there on the next start: the same project both ways
#   export-it .it export; import-it that file imported again
#   mod, it   modules made by test_files, imported
#   old-N     the project as version N of the project file would have been
#             saved, with patterns and instruments of the same age; the sound
#             of some
#
# Every saved file's checksum is compared too, so the files are the same on
# every system. Working files: build/scratch/files-test/.

set -eu

mode=${1:-check}
case "$mode" in
    render|check) ;;
    *) echo "usage: $0 [render|check]" >&2; exit 2 ;;
esac

dir=`dirname "$0"`
root=`cd "$dir/.." && pwd`
case `uname -s` in
    IRIX*) default_target=irix-n32; default_make=gmake ;;
    *) default_target=macos-`uname -m`; default_make=make ;;
esac
target=${TARGET:-$default_target}
bin="$root/build/$target/yiphop"
tool="$root/build/$target/test_files"
work="$root/build/scratch/files-test"
manifest="$root/tests/files.cksum"
scripts="$root/tests/files"
project="Generated Test"

(cd "$root" && ${MAKE:-$default_make} ${JOBS--j8} "$target") >/dev/null || { echo "build failed" >&2; exit 1; }

rm -rf "$work"
mkdir -p "$work/home" "$work/out"
failed=0
fail() {
    echo "FAIL $*"
    failed=1
}

newdata() { # CASE: an empty data folder
    mkdir -p "$work/$1/Projects"
    cp -R "$root/oem-data/System" "$work/$1/"
}

run() { # CASE SCRIPT [PROJECT]
    c=$1 script=$2
    shift 2
    [ $# -eq 0 ] || set -- --project "$1"
    mkdir -p "$work/shots/$c"
    if ! (cd "$work/shots/$c" && HOME="$work/home" "$bin" --headless --virtual-time \
        --data-dir "$work/$c" --input-script "$script" ${1+"$@"}) >"$work/$c.log" 2>&1; then
        fail "$c: yiphop failed"
        cat "$work/$c.log"
    fi
}

plain() { # FROM TO: a project's files without what changes between systems
    (cd "$1" && find . -type f) | sed 's|^\./||' | while read -r f; do
        d=`dirname "$f"`
        mkdir -p "$2/$d"
        "$tool" plain "$1/$f" >"$2/$f"
    done
}

keep() { # CASE [PROJECT]: the saved project is part of the manifest
    [ -f "$work/$1/Projects/${2:-6}/project.mt" ] || { fail "$1: nothing saved"; return; }
    plain "$work/$1/Projects/${2:-6}" "$work/out/$1"
}

stems() { # CASE PROJECT
    rm -rf "$work/$1/Export" "$work/$1/Workspace"
    HOME="$work/home" "$bin" --data-dir "$work/$1" --render stems --project "$2" \
        >"$work/$1.log" 2>&1 || fail "$1: render of $2"
    mkdir -p "$work/$1/stems-$2"
    find "$work/$1/Export" -name '*.wav' -exec cp {} "$work/$1/stems-$2/" \;
}

# save
newdata save
HOME="$work/home" "$bin" --data-dir "$work/save" --make-test-project "$project" >"$work/make.log" 2>&1 ||
    { cat "$work/make.log"; echo "FAIL --make-test-project"; exit 1; }
cp -R "$work/save/Projects/$project" "$work/original"
run save "$scripts/save-as.script" "$project"
keep save
new="$work/save/Projects/6"
for f in "$work"/original/patterns/*; do
    cmp -s "$f" "$new/patterns/`basename "$f"`" || fail "save: `basename "$f"` changed"
done
# Behind a 44-byte WAV header, and behind the instrument. (18 is stereo, which
# a project of the old kind never has: only its left channel is loaded.)
for n in 01 05 07 17; do
    i=`echo $n | sed 's/^0//'`
    dd if="$work/original/samples/instr$n.wav" bs=44 skip=1 2>/dev/null | cksum >"$work/sample1"
    cat "$new/instruments/$i "*.pti 2>/dev/null | dd bs=392 skip=1 2>/dev/null | cksum >"$work/sample2"
    cmp -s "$work/sample1" "$work/sample2" || fail "save: sample $n changed"
done
run save "$scripts/save-as-7.script" 6
plain "$work/save/Projects/7" "$work/again"
rm -f "$work/again/project.mt" # holds the name
for f in "$work"/again/*/*; do
    g=`echo "$f" | sed "s|^$work/again/||"`
    cmp -s "$f" "$work/out/save/$g" || fail "save: $g changed when saved again"
done
stems save "$project"
stems save 6
for t in track1 track3 track7 track8 delay reverb; do
    cmp -s "$work/save/stems-$project/$t.wav" "$work/save/stems-6/$t.wav" || fail "save: $t sounds different"
done

# edit
for c in edit-save edit-quit; do
    newdata $c
    cp -R "$work/original" "$work/$c/Projects/$project"
    cp "$work/original/samples/instr18.wav" "$work/$c/stereo.wav"
done
{ cat "$scripts/edit.script"; echo "+500 tap button 10"; echo "+300 tap button 3"; echo "+15000 quit"; } >"$work/edit-save.script"
{ cat "$scripts/edit.script"; echo "+500 quit"; } >"$work/edit-quit.script"
run edit-save "$work/edit-save.script" "$project"
run edit-save "$scripts/save-as.script" "$project"
run edit-quit "$work/edit-quit.script" "$project"
run edit-quit "$scripts/save-as.script"
keep edit-save
# Its left channel comes first, and is all that was loaded of the same WAV in
# the old project (18).
for i in 1 18; do # 65536 bytes behind the instrument
    cat "$work"/edit-save/Projects/6/instruments/$i\ *.pti >"$work/sample" 2>/dev/null || true
    dd if="$work/sample" bs=8 skip=49 count=8192 2>/dev/null | cksum >"$work/sample$i"
done
[ `wc -c <"$work/edit-save/Projects/6/instruments/1 stereo.pti"` -eq 131464 ] || fail "edit: the stereo sample is not whole"
cmp -s "$work/sample1" "$work/sample18" || fail "edit: the stereo sample changed"
plain "$work/edit-quit/Projects/6" "$work/edit-quit-plain"
diff -r "$work/out/edit-save" "$work/edit-quit-plain" >"$work/edit.diff" ||
    { fail "edit: saving and quitting without saving differ"; cat "$work/edit.diff"; }

# export and import
newdata export-it
cp -R "$work/original" "$work/export-it/Projects/$project"
run export-it "$scripts/export-it.script" "$project"
mkdir -p "$work/out/export-it"
cp "$work/export-it/Mod/$project.it" "$work/out/export-it/" || fail "export-it: no file"
for c in import-it mod it; do
    newdata $c
    mkdir -p "$work/$c/Mod"
    case $c in
        import-it) cp "$work/out/export-it/$project.it" "$work/$c/Mod/" ;;
        *) "$tool" $c "$work/$c/Mod/test.$c" ;;
    esac
    run $c "$scripts/import.script"
    keep $c
    cp "$work/shots/$c"/*.png "$work/out/$c/"
done

# older files
n=1
while [ $n -le 17 ]; do
    c=old-$n
    newdata $c
    cp -R "$work/original" "$work/$c/Projects/$project"
    # Which versions belong together is known for 2 (1 and 3), 11 (2 and 8)
    # and 12 (2 and 9); in between, every version of each has its turn.
    pattern=`expr \( $n + 2 \) / 3`
    [ $pattern -le 5 ] || pattern=5
    instrument=$n
    [ $instrument -le 8 ] || instrument=8
    "$tool" old $n "$work/$c/Projects/$project/project.mt"
    for f in "$work/$c/Projects/$project"/patterns/*.mtp; do "$tool" old $pattern "$f"; done
    for f in "$work/$c/Projects/$project"/instruments/*.mti; do "$tool" old $instrument "$f"; done
    run $c "$scripts/save-as.script" "$project"
    keep $c
    # Old patterns and instruments are saved as they are, and converted when
    # they are loaded: hear them, once for each pattern version.
    case $n in 1|4|7|10|13)
        stems $c "$project"
        mkdir -p "$work/out/$c/stems"
        cp "$work/$c/stems-$project"/*.wav "$work/out/$c/stems/" ;;
    esac
    n=`expr $n + 1`
done

# "CRC LENGTH  NAME", the same line on every system.
(cd "$work/out" && find . -type f | sed 's|^\./||' | LC_ALL=C sort | while read -r f; do
    set -- `cksum <"$f"`
    echo "$1 $2  $f"
done) >"$work/checksums"
count=`wc -l <"$work/checksums" | tr -d ' '`

if [ "$mode" = render ]; then
    cp "$work/checksums" "$manifest"
    echo "wrote $count checksums to tests/files.cksum"
elif diff "$manifest" "$work/checksums" >"$work/diff.txt"; then
    echo "all $count saved files match the references"
else
    fail "saved files differ (< reference, > this build):"
    sed -n '1,40p' "$work/diff.txt"
fi
[ $failed -eq 0 ] && echo "all file cases pass"
exit $failed
