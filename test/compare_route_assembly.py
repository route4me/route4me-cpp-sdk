"""Hosted comparison of actual run_optimization calls, using the same fixture."""
import json
from pathlib import Path
import statistics
import subprocess
import sys

PAIRS = 32
CASES = {f"{density}_{size}" for density in ("sparse", "dense") for size in (0, 1, 16, 256)}


def run(path):
    result = subprocess.run([str(path), "route-address"], check=True, capture_output=True, text=True, timeout=60)
    rows = [json.loads(line) for line in result.stdout.splitlines() if line.startswith("{")]
    sizes = {row["route_workload"]: row["payload_bytes"] for row in rows if "route_workload" in row}
    calls = {row["workload"]: row for row in rows if row.get("phase") == "optimization_public"}
    if set(sizes) != CASES or set(calls) != CASES:
        raise RuntimeError("Incomplete optimization workload")
    output = {}
    for name, row in calls.items():
        if row["samples"] != 32 or row["mode"] != "thread_cpu":
            raise RuntimeError("Unexpected optimization timing mode")
        output[name] = {metric: row[f"sdk_{metric}_ns_total"] for metric in ("cpu", "elapsed")}
        if any(value <= 0 for value in output[name].values()):
            raise RuntimeError("Nonpositive optimization interval")
        output[name]["payload_bytes"] = sizes[name]
    return output


def spread(values):
    ordered = sorted(values)
    last = len(ordered) - 1
    return {"p25": ordered[last // 4], "p50": statistics.median(ordered), "p75": ordered[3 * last // 4]}


def emit(value):
    print(json.dumps(value, sort_keys=True), flush=True)


def main():
    if len(sys.argv) != 3:
        raise SystemExit("Usage: compare_route_assembly.py BASELINE_EXECUTABLE CANDIDATE_EXECUTABLE")
    paths = dict(zip(("baseline", "candidate"), (Path(p).resolve() for p in sys.argv[1:])))
    observations = {name: [] for name in CASES}
    for index in range(PAIRS):
        order = ("baseline", "candidate") if index % 2 == 0 else ("candidate", "baseline")
        pair = {arm: run(paths[arm]) for arm in order}
        for name in sorted(CASES):
            current = {arm: pair[arm][name] for arm in order}
            if current["baseline"]["payload_bytes"] != current["candidate"]["payload_bytes"]:
                raise RuntimeError("Request bytes differ between arms")
            emit({"case": name, "pair": index, "order": order, **current})
            observations[name].append(current)
    for name, pairs in sorted(observations.items()):
        for metric in ("cpu", "elapsed"):
            baseline = [pair["baseline"][metric] for pair in pairs]
            candidate = [pair["candidate"][metric] for pair in pairs]
            emit({"summary": "actual_public_optimization", "case": name, "metric": metric,
                  "pairs": len(pairs), "calls_per_arm_per_pair": 32,
                  "baseline_ns": spread(baseline), "candidate_ns": spread(candidate),
                  "candidate_over_baseline": spread([c / b for b, c in zip(baseline, candidate)]),
                  "pairs_favoring_candidate": sum(c < b for b, c in zip(baseline, candidate))})
    emit({"comparison_complete": True, "scope": "offline mock; no automatic performance verdict"})


if __name__ == "__main__":
    main()
