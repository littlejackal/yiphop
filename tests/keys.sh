#!/bin/sh
# Keyboard map: type keys with input scripts ("key
# alt+m") and check by screenshot that they reach the control the map
# gives them, with the default map and with a .config.kbd that changes it.
# Working files go in build/scratch/keys-test/.

set -eu

dir=`dirname "$0"`
root=`cd "$dir/.." && pwd`
case `uname -s` in
    IRIX*) default_target=irix-n32 ;;
    *) default_target=macos-`uname -m` ;;
esac
target=${TARGET:-$default_target}
bin="$root/build/$target/yiphop"
work="$root/build/scratch/keys-test"

[ -x "$bin" ] || { echo "no $bin: build it first (make $target; gmake on IRIX)"; exit 2; }
rm -rf "$work"
mkdir -p "$work"

shot() { # NAME KEYSFILE SCRIPT-LINE...: a screenshot after the script's input
    name=$1 keys=$2
    shift 2
    printf '%s\n' ${1+"$@"} "5000 quit" > "$work/$name.script"
    "$bin" --headless --audio none --virtual-time --data-dir "$work/data" --keys "$keys" \
        --input-script "$work/$name.script" --screenshot "$work/$name.png" > "$work/$name.log" 2>&1
}

failed=0
check() { # WHAT A B: screenshots A and B are (=) or are not (!=) the same
    what=$1 a=$2 op=$3 b=$4
    if cmp -s "$work/$a.png" "$work/$b.png"; then same=1; else same=0; fi
    if { [ "$op" = "=" ] && [ $same = 1 ]; } || { [ "$op" = "!=" ] && [ $same = 0 ]; }; then
        echo "ok   $what"
    else
        echo "FAIL $what ($a $op $b)"
        failed=`expr $failed + 1`
    fi
}

defaults="$work/default-keys"
custom="$work/custom-keys"
printf '%s\n' "button.master = alt+x" "button.config = m" > "$custom"

# References: the start screen, and Master and Config by their buttons.
shot start "$defaults"
[ -f "$defaults" ] || { echo "FAIL the default map was not written"; exit 1; }
shot master "$defaults" "3000 tap button 12"
shot config "$defaults" "3000 tap button 11"
check "Master and Config look different" master "!=" config

# The defaults, now read back from the file written above.
shot default-alt-m "$defaults" "3000 key alt+m"
check "default map: Alt+M is Master" default-alt-m "=" master
shot default-alt-c "$defaults" "3000 key alt+c"
check "default map: Alt+C is Config" default-alt-c "=" config

# Changed: Master on Alt+X; plain M (a pad by default) is Config.
shot custom-alt-x "$custom" "3000 key alt+x"
check "custom map: Alt+X is Master" custom-alt-x "=" master
printf '%s\n' "button.master = option+x" > "$work/option-keys"
shot option-x "$work/option-keys" "3000 key alt+x"
check "custom map: option+x is Alt+X" option-x "=" master
shot custom-alt-m "$custom" "3000 key alt+m"
check "custom map: Alt+M does nothing" custom-alt-m "=" start
shot custom-m "$custom" "3000 key m"
check "custom map: M is Config" custom-m "=" config
shot custom-alt-c "$custom" "3000 key alt+c"
check "custom map: Alt+C is no longer Config (its line replaces its keys)" custom-alt-c "=" start
shot custom-alt-s "$custom" "3000 key alt+s"
shot song "$defaults" "3000 tap button 17"
check "custom map: Alt+S still Song (not in the file: default)" custom-alt-s "=" song
grep -q "keys: .*custom-keys: 2 controls set" "$work/custom-m.log" || {
    echo "FAIL custom map not reported as loaded"
    failed=`expr $failed + 1`
}

if [ $failed -eq 0 ]; then
    echo "all keyboard map cases pass"
else
    echo "$failed keyboard map cases failed"
    exit 1
fi
