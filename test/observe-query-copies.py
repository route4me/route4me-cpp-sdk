"""Count intercepted copy operations attributed to the historical query builder."""

import json
from pathlib import Path
import subprocess
import sys
import tempfile


def measure(executable, members):
    with tempfile.TemporaryDirectory() as scratch:
        profile = Path(scratch) / "query.dhat"
        result = subprocess.run(
            ["valgrind", "--tool=dhat", "--mode=copy", "--num-callers=40",
             f"--dhat-out-file={profile}", executable, str(members)],
            capture_output=True, check=True, timeout=45)
        url_bytes = int(result.stdout.strip())
        with profile.open() as stream:
            data = json.load(stream)
    if data["mode"] != "copy":
        raise ValueError("unexpected DHAT mode")
    copies = size = control_calls = control_bytes = 0
    frames = data["ftbl"]
    for point in data["pps"]:
        stack = [frames[i] for i in point["fs"]]
        if not any("observedSdkQuery" in frame for frame in stack):
            continue
        if any("queryCopyControl" in frame for frame in stack):
            control_calls += point["tbk"]
            control_bytes += point["tb"]
        else:
            copies += point["tbk"]
            size += point["tb"]
    if (control_calls, control_bytes) != (1, 257):
        raise ValueError("attributed copy control did not match")
    return dict(query_members=members, url_bytes=url_bytes, intercepted_copy_calls=copies,
                intercepted_copy_bytes=size, control_calls=control_calls, control_bytes=control_bytes)


if __name__ == "__main__":
    for arm, executable in zip(("baseline", "candidate"), sys.argv[1:], strict=True):
        for members in (1, 17, 257):
            print(json.dumps(dict(arm=arm, **measure(executable, members))), flush=True)
