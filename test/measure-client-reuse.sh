#!/usr/bin/env bash
set -euo pipefail
executable=$(realpath -- "${1:?supply the profile executable}")
parent=$(realpath -- "${2:?supply an output directory}")
output=$(mktemp -d -- "$parent/client-reuse.XXXXXX")
echo "Serial client reuse profiles: $output"
export DEBUGINFOD_URLS=
valgrind --version

for callers in 1 8; do
    for repetitions in 1 64; do
        for policy in isolated reused; do
            cell="$policy-$callers-$repetitions"
            mkdir "$output/$cell"
            cd "$output/$cell"
            echo "profile=$cell"
            valgrind --tool=massif --time-unit=B --peak-inaccuracy=0.5 \
                --massif-out-file=process.massif --xtree-memory=full --xtree-memory-file=exit.kcg \
                "$executable" profile "$policy" "$callers" "$repetitions" | tee profiled.log
            sed -n 's/^phase=\([^ ]*\) .*/\1/p' profiled.log > actual.phases
            printf '%s\n' baseline global-ready ready drained outlier-drained small-after-outlier \
                malformed-drained empty-drained failed-drained recovered clients-destroyed global-cleanup > expected.phases
            diff -u expected.phases actual.phases
            while IFS= read -r phase; do
                awk -v cell="$cell" -v phase="$phase" '
                    /^events:/ {
                        for (i = 2; i <= NF; i++) { labels[i] = $i; present[$i] = 1 }
                        columns = NF
                    }
                    /^totals:/ {
                        if (NF != columns || !present["curB"] || !present["curBk"] ||
                            !present["totB"] || !present["totBk"] || !present["totFdB"] || !present["totFdBk"]) exit 1
                        printf "profile=%s phase=%s", cell, phase
                        for (i = 2; i <= NF; i++) printf " %s=%s", labels[i], $i
                        print ""
                        found = 1
                    }
                    END { if (!found) exit 1 }
                ' "$phase.kcg"
                case "$phase" in
                    drained|small-after-outlier|clients-destroyed|global-cleanup)
                        callgrind_annotate --inclusive=yes --auto=no --show=curB,curBk --sort=curB "$phase.kcg" |
                            sed -n '1,30p'
                        ;;
                esac
            done < expected.phases
            awk -F= -v cell="$cell" '
                /^snapshot=/ { at_peak = 0 }
                /^mem_heap_B=/ { heap = $2 }
                /^mem_heap_extra_B=/ { extra = $2 }
                /^heap_tree=peak$/ {
                    printf "profile=%s massif_peak_heap_bytes=%s massif_peak_extra_bytes=%s\n", cell, heap, extra
                    at_peak = 1; found = 1; next
                }
                at_peak && /^[[:space:]]*n[0-9]+:/ && printed++ < 15 { print }
                END { if (!found) exit 1 }
            ' process.massif
        done
    done
done
