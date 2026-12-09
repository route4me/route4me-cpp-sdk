"""Hosted-only paired comparison using the existing offline request workload."""

import json
from pathlib import Path
import statistics
import subprocess
import sys


CASES = {
    "sort_empty_0", "sort_small_1", "sort_large_64", "null", "page_wrong_type",
    "invalid_first_of_64", "invalid_last_of_64", "invalid_sort_and_page",
    "invalid_field_before_sort", "sparse_sort_with_hole", "sort_wrapped_size_0",
}
KEYS = {(phase, case) for phase in ("validation_quiet", "validation_verbose") for case in CASES}
PAIRS = 16


def emit(value):
    print(json.dumps(value, sort_keys=True), flush=True)


def run(directory, variant, mode, block):
    suffix = "Baseline" if variant == "baseline" else ""
    result = subprocess.run(
        [str(directory / ("RequestSetup" + mode + suffix)), "--validation-only"],
        check=True, text=True, capture_output=True, timeout=60,
    )
    rows = {}
    for line in result.stdout.splitlines():
        row = json.loads(line)
        key = row["phase"], row["workload"]
        if key in rows or key not in KEYS or row["samples"] != 31:
            raise RuntimeError("Unexpected validation measurement row")
        if row["mode"] != ("thread_cpu" if mode == "Timing" else "counts_total"):
            raise RuntimeError("Unexpected measurement mode")
        rows[key] = row
        emit(dict(row, variant=variant, block=block))
    if set(rows) != KEYS:
        raise RuntimeError("Incomplete validation measurements")
    return rows


def quartiles(values):
    ordered = sorted(values)
    last = len(ordered) - 1
    return {"p25": ordered[last // 4], "p50": statistics.median(ordered),
            "p75": ordered[3 * last // 4]}


def main():
    if len(sys.argv) == 5 and sys.argv[1] == "--prepare-baseline":
        current, pinned = (Path(name).read_text(encoding="utf-8") for name in sys.argv[2:4])
        start = "int CRoute4Me::get_vehicles_paginated_v5(const Json::Value& options)"
        end = "int CRoute4Me::get_vehicle_profile_by_license_plate("
        def bounds(source):
            if source.count(start) != 1 or source.count(end) != 1:
                raise RuntimeError("Vehicle pagination source boundary changed")
            first, last = source.index(start), source.index(end)
            if first >= last:
                raise RuntimeError("Vehicle pagination source order changed")
            return first, last
        first, last = bounds(current)
        old_first, old_last = bounds(pinned)
        # Every byte outside this one method comes from the candidate source.
        Path(sys.argv[4]).write_text(current[:first] + pinned[old_first:old_last] + current[last:], encoding="utf-8")
        emit({"baseline_scope": "pinned original vehicle pagination method; all other source and headers current"})
        return
    if len(sys.argv) != 2:
        raise SystemExit("Usage: compare_vehicle_validation.py BUILD_TEST_DIRECTORY | --prepare-baseline CURRENT PINNED OUTPUT")
    directory = Path(sys.argv[1]).resolve()
    emit({"comparison": "vehicle_sort_validation", "pairs": PAIRS,
          "samples_per_case_per_process": 31, "order": "alternating AB/BA",
          "scope": "thread CPU with simulated transport; separate direct-call counts"})
    paired = []
    for block in range(PAIRS):
        order = ("baseline", "candidate") if block % 2 == 0 else ("candidate", "baseline")
        pair = {variant: run(directory, variant, "Timing", block) for variant in order}
        paired.append(pair)
    for key in sorted(KEYS):
        scope = "mock_end_to_end_cpu" if key[1].startswith("sort_") else "pre_transfer_rejection_cpu"
        metric = scope + "_ns_p50"
        baseline = [pair["baseline"][key][metric] for pair in paired]
        candidate = [pair["candidate"][key][metric] for pair in paired]
        if min(baseline + candidate) <= 0:
            raise RuntimeError("Nonpositive timing sample")
        emit({"summary": "paired_process_medians", "phase": key[0], "workload": key[1],
              "metric": metric, "baseline_ns": quartiles(baseline), "candidate_ns": quartiles(candidate),
              "candidate_over_baseline": quartiles([c / b for b, c in zip(baseline, candidate)]),
              "candidate_minus_baseline_ns": quartiles([c - b for b, c in zip(baseline, candidate)])})
    # Allocation instrumentation is excluded from the timing binaries.
    for variant in ("baseline", "candidate"):
        counts = run(directory, variant, "Counts", 0)
        for (_, case), row in counts.items():
            if row["transfers"] != (31 if case.startswith("sort_") else 0):
                raise RuntimeError("Unexpected measured transfer count")
    emit({"comparison_complete": True, "performance_verdict": "review accepted and rejected cases separately"})


if __name__ == "__main__":
    main()
