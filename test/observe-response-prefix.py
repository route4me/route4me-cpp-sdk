"""Aggregate a bounded Lackey trace in memory. Only address-free totals go to CI."""

from collections import Counter, defaultdict
import json
import subprocess
import sys


def overlap(base, length, address, size):
    start = max(address - base, 0)
    end = min(address + size - base, length)
    count = max(0, end - start)
    return count, ((1 << count) - 1) << start if count else 0


class Window:
    def __init__(self, tag, old, length):
        if tag not in ("callback", "moved_control", "in_place_control") or not 0 <= length <= 16384:
            raise ValueError()
        self.tag, self.old, self.length = tag, old, length
        self.read_bytes = self.read_mask = 0
        self.stores = []

    def observe(self, access, address, size):
        if access in (b"L", b"M"):
            count, mask = overlap(self.old, self.length, address, size)
            self.read_bytes += count
            self.read_mask |= mask
        if access in (b"S", b"M"):
            # The destination is first known at return. Buffer only this callback's stores.
            if len(self.stores) >= 65536:
                raise ValueError()
            self.stores.append((address, size))

    def finish(self, new):
        if not new:
            raise ValueError()
        write_bytes = write_mask = 0
        for address, size in self.stores:
            count, mask = overlap(new, self.length, address, size)
            write_bytes += count
            write_mask |= mask
        return Counter(windows=1, logical_prefix_bytes=self.length,
                       old_load_bytes=self.read_bytes, new_store_bytes=write_bytes,
                       old_offsets_loaded=self.read_mask.bit_count(), new_offsets_stored=write_mask.bit_count(),
                       corresponding_offsets_observed=(self.read_mask & write_mask).bit_count())


def collect(executable, case):
    totals = defaultdict(Counter)
    cmd = ["valgrind", "--tool=lackey", "--trace-mem=yes", "--basic-counts=no",
           "--log-fd=1", executable, case]
    with subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT) as child:
        try:
            window = None
            volume = 0
            for line in child.stdout:
                volume += len(line)
                if volume > 768 * 1024 * 1024:
                    raise ValueError()
                if window and line[:3] in (b" L ", b" S ", b" M "):
                    address, size = line[3:].split(b",")
                    window.observe(line[1:2], int(address, 16), int(size))
                elif b"R4PREFIX " in line:
                    fields = line.split(b"R4PREFIX ", 1)[1].split()
                    if not window and len(fields) == 4 and fields[0] == b"begin":
                        window = Window(fields[1].decode(), int(fields[2], 16), int(fields[3]))
                    elif window and len(fields) == 2 and fields[0] == b"end":
                        new = int(fields[1], 16)
                        location = "moved" if new != window.old else "in_place"
                        totals[window.tag, location].update(window.finish(new))
                        window = None
                    else:
                        raise ValueError()
            if window or child.wait() != 0:
                raise ValueError()
        except BaseException:
            child.kill()
            raise
    return totals


def main(executables):
    for arm, executable in zip(("realloc", "string"), executables, strict=True):
        for case in ("controls", "64", "1024"):
            totals = collect(executable, case)
            if case == "controls":
                moved = totals["moved_control", "moved"]
                same = totals["in_place_control", "in_place"]
                if (len(totals) != 2 or moved["windows"] != 1 or same["windows"] != 1 or
                        moved["corresponding_offsets_observed"] != 1024 or
                        same["old_load_bytes"] or same["new_store_bytes"]):
                    raise SystemExit(f"{arm} trace controls failed")
            else:
                chunks = int(case)
                if (any(tag != "callback" for tag, _ in totals) or
                        sum(row["windows"] for row in totals.values()) != chunks or
                        sum(row["logical_prefix_bytes"] for row in totals.values()) != 16384 * (chunks - 1) // 2):
                    raise SystemExit(f"{arm} incomplete callback sequence for {case} chunks")
            for (tag, location), fields in sorted(totals.items()):
                print(json.dumps(dict(arm=arm, case=case, scope=tag, location=location, **fields)), flush=True)


if __name__ == "__main__":
    try:
        main(sys.argv[1:])
    except (ValueError, OSError):
        # Raw trace records and process addresses stay inside the pipe and observer.
        raise SystemExit("Response prefix observation failed or exceeded the trace bound") from None
