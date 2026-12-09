#!/usr/bin/env bash
set -euo pipefail
executable=$(realpath -- "${1:?supply the measurement executable}")
parent=$(realpath -- "${2:?supply an output directory}")
output=$(mktemp -d -- "$parent/response-memory.XXXXXX")
echo "Response memory profiles: $output"
export DEBUGINFOD_URLS=
valgrind --version

for scenario in tiny-only small-only large-only mixed; do
    mkdir "$output/$scenario"
    cd "$output/$scenario"
    "$executable" "$scenario" 4096 | tee native.log
    valgrind --tool=massif --time-unit=B --peak-inaccuracy=0.5 \
        --massif-out-file=process.massif --xtree-memory=full --xtree-memory-file=exit.kcg \
        "$executable" "$scenario" 4096 | tee profiled.log

    for mode in native profiled; do
        sed -n 's/^phase=\([^ ]*\) .*/\1/p' "$mode.log" > "$mode.phases"
    done
    test -s native.phases
    diff -u native.phases profiled.phases
    while IFS= read -r phase; do
        awk -v phase="$phase" '
            /^events:/ {
                for (i = 2; i <= NF; i++) { labels[i] = $i; present[$i] = 1 }
                columns = NF
            }
            /^totals:/ {
                if (NF != columns || !present["curB"] || !present["curBk"] ||
                    !present["totB"] || !present["totBk"] || !present["totFdB"] || !present["totFdBk"]) exit 1
                printf "phase=%s", phase
                for (i = 2; i <= NF; i++) printf " %s=%s", labels[i], $i
                print ""
                found = 1
            }
            END { if (!found) exit 1 }
        ' "$phase.kcg"
        case "$phase" in
            *-large|*-interrupted|*-after-client-destruction)
                callgrind_annotate --inclusive=yes --auto=no --show=curB,curBk --sort=curB "$phase.kcg" |
                    sed -n '1,30p'
                ;;
        esac
    done < native.phases

    # Include the selected peak and its largest allocation stacks in the CI log.
    awk -F= -v scenario="$scenario" '
        /^snapshot=/ { at_peak = 0 }
        /^mem_heap_B=/ { heap = $2 }
        /^mem_heap_extra_B=/ { extra = $2 }
        /^heap_tree=peak$/ {
            printf "scenario=%s massif_peak_heap_bytes=%s massif_peak_extra_bytes=%s\n", scenario, heap, extra
            at_peak = 1; found = 1; next
        }
        at_peak && /^[[:space:]]*n[0-9]+:/ && printed++ < 25 { print }
        END { if (!found) exit 1 }
    ' process.massif
done
