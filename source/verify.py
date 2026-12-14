"""Geometry and restart checks for the opening of the film. Run after build.cmd."""
import csv
import hashlib
import os
from pathlib import Path
import subprocess as sp

WORK = Path(__file__).resolve().parent.parent / "work"
os.chdir(WORK)
os.environ.pop("BEIMING_STUDY", None)


def spans(rows, matches):
    indices = [int(row["frame"]) for row in rows if matches(row)]
    ranges = []
    for index in indices:
        if ranges and index == ranges[-1][1] + 1:
            ranges[-1][1] = index
        else:
            ranges.append([index, index])
    return ranges


def camera():
    with open("track.csv", "wb") as fp:
        sp.run(["./film.exe", "--track"], stdout=fp, check=True)
    with open("track.csv", newline="") as fp:
        rows = [{k: float(v) for k, v in row.items()} for row in csv.DictReader(fp)]
    assert [row["frame"] for row in rows] == list(range(744))
    assert all(a["range"] < b["range"] for a, b in zip(rows, rows[1:]))
    kun = spans(rows, lambda p: max(abs(p[k]) for k in
                 ("kleft", "kright", "ktop", "kbottom")) < 1)
    whale = spans(rows, lambda p: p["wleft"] < 1 and p["wright"] > -1
                  and p["wtop"] > -1 and p["wbottom"] < 1)
    breach = spans(rows, lambda p: p["kun_height"] >= 0)
    port = spans(rows, lambda p: p["port_height"] >= 0)
    print("Kun in aperture", kun, "Whale overlaps aperture", whale)
    print("Above mean sea level, Kun", breach, "Camera", port)
    assert len(kun) == len(whale) == len(breach) == len(port) == 1
    assert kun[0][0] + 120 <= breach[0][0] < kun[0][1]
    assert breach[0][0] + 48 < port[0][0]
    start = next(i for i, p in enumerate(rows) if p["lift"] > 0)
    print("First lift frame", start, "full silhouette lead", (start - kun[0][0]) / 24)
    assert kun[0][0] + 24 <= start < breach[0][0] <= kun[0][1]
    assert max(r["eye_depth"] for r in rows[:start]) - min(
        r["eye_depth"] for r in rows[:start]) < .0001
    assert all(a["lift"] <= b["lift"] for a, b in zip(rows, rows[1:]))
    assert whale[0][1] > start + 48
    # Signed heights are measured in the water frame, independently of
    # framing. Both screen coordinates range from -1 to 1 in the aperture.
    depths = [r["whale_depth"] for r in rows]
    assert max(depths) - min(depths) < 0.0001
    steps = [(b["whale_z"] - a["whale_z"]) * 120 for a, b in zip(rows, rows[1:])]
    assert max(abs(mps - 2.45) for mps in steps) < .004
    level = rows[11 * 24:23 * 24]
    assert max(r["whale_y"] for r in level) - min(r["whale_y"] for r in level) < .002
    assert all(b['whale_x'] <= a['whale_x'] + .00001 for a,b in zip(level, level[1:]))
    takeoff = rows[start:23 * 24]
    assert takeoff[-1]["eye_y"] - takeoff[0]["eye_y"] > .45
    print("During takeoff, movement as a percentage of the picture height")
    for k in ("whale_y", "eye_y"):
        print(k, round(50 * (takeoff[-1][k] - takeoff[0][k]), 2))


def digest(first, last):
    cmd = ["./film.exe", "640", str(first), str(last), "1", "1", "4"]
    rgba = sp.check_output(cmd)
    assert len(rgba) == 640 * 360 * 4 * (last - first)
    return [hashlib.sha256(rgba[offset:offset + 640 * 360 * 4]).hexdigest()
            for offset in range(0, len(rgba), 640 * 360 * 4)]


if __name__ == "__main__":
    camera()
    reference = digest(705, 711)
    assert digest(708, 711) == reference[3:]
    print("Restart matched at frames 708 through 710", reference[3:])
