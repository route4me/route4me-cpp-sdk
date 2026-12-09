"""Run each startup or pagination scenario in a fresh process on the Linux CI host."""

from collections import defaultdict
import json
import statistics
import subprocess
import sys
import time


def main(executable):
    scenarios = [("oneshot",), ("cycles",)]
    scenarios += [("pages", str(page), str(chunk)) for page in (100, 25) for chunk in (256, 16384)]
    observations = defaultdict(lambda: defaultdict(list))
    for repeat in range(21):
        for scenario in scenarios[repeat % len(scenarios):] + scenarios[:repeat % len(scenarios)]:
            command = [executable, *scenario]
            started = time.clock_gettime_ns(time.CLOCK_MONOTONIC)
            output = subprocess.check_output(command)
            ended = time.clock_gettime_ns(time.CLOCK_MONOTONIC)
            for line in output.decode().splitlines():
                phase, *fields = line.split()
                values = {key: int(value) for key, value in (field.split("=") for field in fields)}
                if phase == "entry":
                    values["wall_ns"] = values.pop("monotonic_ns") - started
                    observations[scenario, "launch_to_exit"]["wall_ns"].append(ended - started)
                for key, value in values.items():
                    if value < 0:
                        raise ValueError(f"negative {key} in {scenario} {phase}")
                    observations[scenario, phase][key].append(value)
                if phase == "requests_and_consumption":
                    observations[scenario, phase]["records_per_second"].append(
                        round(100 * 1_000_000_000 / values["wall_ns"]))
    for (scenario, phase), fields in sorted(observations.items()):
        row = {"scenario": "_".join(scenario), "phase": phase,
               "samples": len(next(iter(fields.values())))}
        for key, values in fields.items():
            if key in {"records", "requests", "callback_bytes", "callbacks"}:
                if len(set(values)) != 1:
                    raise ValueError(f"inconsistent {key} in {scenario}")
                row[key] = values[0]
            else:
                q1, median, q3 = statistics.quantiles(values, n=4, method="inclusive")
                row.update({f"{key}_p25": round(q1), f"{key}_p50": round(median), f"{key}_p75": round(q3)})
        print(json.dumps(row, sort_keys=True))


if __name__ == "__main__":
    main(sys.argv[1])
