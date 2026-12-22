#!/bin/sh
# Display benchmark: runs the scripted sessions in tests/bench/*.script with
# YIPHOP_BENCH=1 and prints, for each, what the display did under each
# configuration: counts (frames, controls, pixels written, FT812 calls) and
# times (median and range over RUNS runs).
#
#   tests/bench.sh [CONFIG...]
#
# A CONFIG is a git revision ("." is the working tree, built as it is),
# optionally followed by ":lists" to draw through display lists (--draw
# lists), the way every control was drawn before M4. The default is
# ". .:lists" that is, this build drawing directly against the same build
# drawing through display lists. Another revision is built in
# build/scratch/bench/REV (a git worktree); it needs YIPHOP_BENCH, so it
# must be the commit that added it or later.
#
# Environment:
#   RUNS=5         runs of each session and configuration
#   PROJECTS=a|b   the projects in tests/projects to run each session on,
#                  separated by "|" (default: Bogdan Raczynski - bbopp and
#                  Pete Cannon - Tracker Hardcore, from the Tracker AE
#                  projects); PROJECT=name runs just one
#   SCENARIOS=...  session names (default: every tests/bench/*.script)
#   TARGET=...     the build to use (default: this machine's)
#   VIDEO=none     a window backend (sdl, x11) to include presenting
#
# The counts are exact: the same on every run and every machine, for one
# configuration. They show whether a change does less work. The times
# depend on the machine; on the SGI they are the numbers that matter.
# Sessions run on virtual time, so every run draws the same frames.
# Raw results go to build/scratch/bench/results.tsv.

set -eu

dir=`dirname "$0"`
root=`cd "$dir/.." && pwd`
runs=${RUNS:-5}
bench_projects=${PROJECTS:-${PROJECT:-Bogdan Raczynski - bbopp|Pete Cannon - Tracker Hardcore}}
video=${VIDEO:-none}
case `uname -s` in
    IRIX*) default_target=irix-n32; make_cmd="gmake -j4" ;;
    *) default_target=macos-`uname -m`; make_cmd="make -j8" ;;
esac
target=${TARGET:-$default_target}
work="$root/build/scratch/bench"
results="$work/results.tsv"

if [ $# -eq 0 ]; then
    set -- . .:lists
fi
if [ -z "${SCENARIOS:-}" ]; then
    SCENARIOS=`cd "$root/tests/bench" && ls *.script | sed 's/\.script$//'`
fi
# One project per line from here on.
bench_projects=`echo "$bench_projects" | tr '|' '\n'`
for_projects_ok=`echo "$bench_projects" | while read -r project; do
    [ -d "$root/tests/projects/$project" ] || echo "$project"
done`
if [ -n "$for_projects_ok" ]; then
    echo "bench: no project tests/projects/$for_projects_ok" >&2
    exit 2
fi

mkdir -p "$work/home"

# The binary for a revision: "." builds the working tree.
binary_for() {
    rev=$1
    if [ "$rev" = "." ]; then
        (cd "$root" && $make_cmd "$target" >"$work/build-working.log" 2>&1) || {
            echo "bench: build failed, see $work/build-working.log" >&2
            exit 1
        }
        echo "$root/build/$target/yiphop"
        return
    fi
    # Resolved here: inside the worktree, HEAD would be the worktree's own.
    commit=`git -C "$root" rev-parse --verify --quiet "$rev^{commit}"` || {
        echo "bench: no such revision $rev" >&2
        exit 1
    }
    dir="$work/rev-$rev"
    if [ ! -d "$dir" ]; then
        git -C "$root" worktree add --detach "$dir" "$commit" >/dev/null 2>&1 || {
            echo "bench: cannot check out $rev" >&2
            exit 1
        }
    else
        git -C "$dir" checkout -q --detach "$commit"
    fi
    (cd "$dir" && $make_cmd "$target" >"$work/build-$rev.log" 2>&1) || {
        echo "bench: build of $rev failed, see $work/build-$rev.log" >&2
        exit 1
    }
    echo "$dir/build/$target/yiphop"
}

printf 'scenario\tconfig\trun\tline\n' >"$results"

for config in "$@"; do
    rev=${config%%:*}
    mode=
    case "$config" in
        *:lists) mode=--draw\ lists ;;
    esac
    bin=`binary_for "$rev"`
    echo "$bench_projects" | while read -r project; do
    for scenario in $SCENARIOS; do
        script="$root/tests/bench/$scenario.script"
        # A table per session and project.
        label="$scenario ($project)"
        run=1
        while [ $run -le "$runs" ]; do
            data="$work/data"
            rm -rf "$data"
            mkdir -p "$data/Projects"
            cp -R "$root/oem-data/System" "$data/"
            cp -R "$root/tests/projects/$project" "$data/Projects/"
            # shellcheck disable=SC2086
            line=`HOME="$work/home" YIPHOP_BENCH=1 "$bin" --video "$video" --audio none \
                --virtual-time --data-dir "$data" --project "$project" \
                --input-script "$script" $mode 2>&1 >/dev/null </dev/null | grep '^bench ' || true`
            if [ -z "$line" ]; then
                echo "bench: $config $scenario gave no bench line (YIPHOP_BENCH missing?)" >&2
                exit 1
            fi
            printf '%s\t%s\t%s\t%s\n' "$label" "$config" "$run" "$line" >>"$results"
            run=`expr $run + 1`
        done
    done
    done
done

# One table per scenario: a row per measure, a column per configuration.
# Counts show the median (they do not vary); times show the median and
# the range.
awk -F '\t' -v configs="$*" '
NR == 1 { next }
{
    s = $1; c = $2
    if (!(s in seen)) { seen[s] = 1; order[++ns] = s }
    n = split($4, kv, " ")
    for (i = 2; i <= n; i++) {
        split(kv[i], p, "=")
        key = s SUBSEP c SUBSEP p[1]
        cnt[key]++
        val[key, cnt[key]] = p[2] + 0
        if (!((s, p[1]) in known)) { known[s, p[1]] = 1; keys[s, ++nk[s]] = p[1] }
    }
}
function median(key,    m, i, j, t, a) {
    m = cnt[key]
    for (i = 1; i <= m; i++) a[i] = val[key, i]
    for (i = 2; i <= m; i++) { t = a[i]; for (j = i - 1; j >= 1 && a[j] > t; j--) a[j + 1] = a[j]; a[j + 1] = t }
    lo = a[1]; hi = a[m]
    if (m % 2) return a[(m + 1) / 2]
    return (a[m / 2] + a[m / 2 + 1]) / 2
}
function show(v, k) {
    if (k ~ /_us$/) return sprintf("%.1f", v / 1000)
    return sprintf("%.0f", v)
}
END {
    nc = split(configs, cs, " ")
    for (o = 1; o <= ns; o++) {
        s = order[o]
        printf "\n%s\n", s
        printf "  %-18s", "measure"
        for (c = 1; c <= nc; c++) printf " %22s", cs[c]
        printf "\n"
        for (k = 1; k <= nk[s]; k++) {
            name = keys[s, k]
            label = name; sub(/_us$/, "_ms", label)
            printf "  %-18s", label
            for (c = 1; c <= nc; c++) {
                key = s SUBSEP cs[c] SUBSEP name
                if (!(key in cnt)) { printf " %22s", "-"; continue }
                m = median(key)
                if (name ~ /_us$/)
                    printf " %22s", show(m, name) " (" show(lo, name) "-" show(hi, name) ")"
                else
                    printf " %22s", show(m, name)
            }
            printf "\n"
        }
    }
}' "$results"
echo
echo "raw results: $results ($runs runs each)"
