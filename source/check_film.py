"""Check the primary video and mix in a 4K delivery file using FFmpeg."""
import json
import subprocess
import sys
from fractions import Fraction
from pathlib import Path


def check(path):
    probe = subprocess.check_output([
        "ffprobe", "-v", "error", "-show_streams", "-of", "json", str(path)
    ])
    streams = json.loads(probe)["streams"]

    def primary(kind):
        for stream in streams:
            if (stream["codec_type"] == kind
                    and not stream.get("disposition", {}).get("attached_pic")):
                return stream
        raise ValueError(f"missing {kind} stream")

    video, audio = primary("video"), primary("audio")
    size = video["width"], video["height"]
    if size not in {(3840, 2160), (4096, 2160)}:
        raise ValueError(f"unexpected frame size {size}")
    fps = Fraction(video["avg_frame_rate"])
    if fps <= 0:
        raise ValueError("unknown frame rate")
    starts = [Fraction(s["start_time"]) for s in (video, audio)]
    durations = [Fraction(s["duration"]) for s in (video, audio)]
    if min(durations) <= 0:
        raise ValueError("empty stream")
    ends = [start + length for start, length in zip(starts, durations)]
    for label, pair in (("start", starts), ("end", ends)):
        offset = pair[1] - pair[0]
        print(f"Audio {label} relative to picture {float(offset):+.6f} s")
        if abs(offset) > 1 / fps + Fraction(1, 1000000):
            raise ValueError(f"{label} mismatch exceeds one frame")
    subprocess.run([
        "ffmpeg", "-nostdin", "-v", "error", "-xerror", "-i", str(path),
        "-map", f"0:{video['index']}", "-map", f"0:{audio['index']}",
        "-f", "null", "-"
    ], check=True)
    print(f"Decoded {size[0]}x{size[1]} at {fps} fps with {audio['channels']} audio channels")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("Usage: python check_film.py VIDEO")
    try:
        check(Path(sys.argv[1]).resolve(strict=True))
    except (OSError, subprocess.CalledProcessError, ValueError, KeyError, ZeroDivisionError) as exc:
        sys.exit(f"Film check failed or inconclusive: {exc}")
