"""Hosted comparison of the same response workload against two SDK libraries."""

import json
from pathlib import Path
import statistics
import subprocess
import sys

PAIRS = 16
SCENARIOS = {"tiny-only": 32, "small-only": 32, "large-only": 1, "mixed": 37}


def emit(value):
    print(json.dumps(value, sort_keys=True), flush=True)


def run(executable, scenario):
    result = subprocess.run([str(executable), scenario, "4096"], check=True,
                            capture_output=True, text=True, timeout=60)
    rows = [dict(field.split("=", 1) for field in line.split())
            for line in result.stdout.splitlines() if line.startswith("phase=")]
    if not rows or rows[-1]["phase"] != scenario + "-after-curl-cleanup":
        raise RuntimeError("Missing final response observation")
    row = rows[-1]
    calls = SCENARIOS[scenario]
    if (row["mode"] != "native" or row["timing_status"] != "available" or
            int(row["sdk_calls_timed"]) != calls or int(row["transfers"]) != calls or
            int(row["sdk_call_ns_total"]) <= 0):
        raise RuntimeError("Unexpected response timing workload")
    # These durations surround SDK calls only; preparation, checking and RSS
    # observations occur outside them. Profile runs are separate below in CI.
    return {"sdk_call_ns_total": int(row["sdk_call_ns_total"]), "calls": calls,
            "delivered_bytes": int(row["payload_bytes_total"])}


def spread(values):
    ordered = sorted(values)
    last = len(ordered) - 1
    return {"p25": ordered[last // 4], "p50": statistics.median(ordered),
            "p75": ordered[3 * last // 4]}


def main():
    if len(sys.argv) != 3:
        raise SystemExit("Usage: compare_response_parsing.py BASELINE_EXECUTABLE CANDIDATE_EXECUTABLE")
    binaries = dict(zip(("baseline", "candidate"), (Path(p).resolve() for p in sys.argv[1:])))
    pairs = {scenario: [] for scenario in SCENARIOS}
    scenarios = list(SCENARIOS)
    for block in range(PAIRS):
        order = ("baseline", "candidate") if block % 2 == 0 else ("candidate", "baseline")
        for scenario in scenarios[block % len(scenarios):] + scenarios[:block % len(scenarios)]:
            pair = {arm: run(binaries[arm], scenario) for arm in order}
            if pair["baseline"]["delivered_bytes"] != pair["candidate"]["delivered_bytes"]:
                raise RuntimeError("Response workload differed between arms")
            emit({"scenario": scenario, "pair": block, "order": order, **pair})
            pairs[scenario].append(pair)
    for scenario, observations in pairs.items():
        baseline = [p["baseline"]["sdk_call_ns_total"] for p in observations]
        candidate = [p["candidate"]["sdk_call_ns_total"] for p in observations]
        emit({"summary": "paired_sdk_wall_ns", "scenario": scenario, "pairs": len(observations),
              "calls_per_process": SCENARIOS[scenario], "baseline": spread(baseline),
              "candidate": spread(candidate),
              "candidate_over_baseline": spread([c / b for b, c in zip(baseline, candidate)]),
              "pairs_favoring_candidate": sum(c < b for b, c in zip(baseline, candidate))})
    emit({"comparison_complete": True, "scope": "synthetic transport; no automatic performance verdict"})


if __name__ == "__main__":
    main()
