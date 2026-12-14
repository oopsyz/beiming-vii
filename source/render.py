"""Run the native renderer, piping RGBA to FFmpeg without intermediate image files."""
import json
import os
from pathlib import Path
import subprocess as sp
import sys
import time

os.chdir(Path(__file__).resolve().parent.parent / "work")


def render(width, first, last, step, aa, out, extra, passes=1):
    start = time.monotonic()
    cmd = ["./film.exe", *map(str, [width, first, last, step, aa, passes])]
    with sp.Popen(cmd, stdout=sp.PIPE) as p:
        q = sp.run(["ffmpeg", "-loglevel", "error", "-y", "-f", "rawvideo",
                    "-pix_fmt", "rgba", "-s", f"{width}x{width * 9 // 16}", "-r", "24",
                    "-i", "-", *extra, out], stdin=p.stdout)
        p.stdout.close()
        if p.wait() or q.returncode:
            raise RuntimeError(out)
    print(f"{out} took {time.monotonic() - start:.1f} s", flush=True)


# Camera timing is authored in 24 fps frames. Keep the same exposure
# interval for offline masters, alternate sizes and isolated frame tests.
def encode(name, width, first, last, passes, cq="16"):
    os.environ.pop("BEIMING_STUDY", None)
    opts = ["-vf", "scale=out_color_matrix=bt709,format=yuv420p", "-c:v", "h264_nvenc",
            "-preset", "p6", "-rc", "vbr", "-cq", cq, "-b:v", "0", "-g", "48",
            "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709",
            "-movflags", "+faststart"]
    render(width, first, last, 1, 1, name, opts, passes)
    check(name, last-first, width)


def check(name, count, width):
    probe = sp.check_output(["ffprobe", "-v", "error", "-count_frames", "-select_streams", "v",
                             "-show_streams", "-of", "json", name])
    stream, = json.loads(probe)["streams"]
    if not (stream["width"] == width and stream["height"] == width * 9 // 16 and
            int(stream["nb_read_frames"]) == count and stream["r_frame_rate"] == "24/1"):
        raise RuntimeError("Unexpected stream properties or frame count in " + name)


def mux(video, destination, first=0, last=1440):
    sp.run(["ffmpeg", "-v", "error", "-y", "-i", video, "-ss", str(first/24), "-t",
            str((last-first)/24), "-i", "mix.wav", "-map", "0:v", "-map", "1:a", "-map_metadata",
            "-1", "-c:v", "copy", "-c:a", "aac", "-b:a", "320k", "-movflags", "+faststart",
            destination], check=True)


cuts = [0, 480, 744, 1032, 1272, 1440]


def fly(reuse_tail=False):
    """Rebuild the approach, optionally retaining verified frames 984-1031."""
    os.environ["BEIMING_HDR"] = "1"
    if reuse_tail:
        check("tips.mp4",48,3840)
    encode("approach.mp4",3840,744,984,3,"14")
    if not reuse_tail:
        encode("tips.mp4",3840,984,1032,12,"14")
    Path("flight.txt").write_text("file 'approach.mp4'\nfile 'tips.mp4'\n",encoding="ascii")
    sp.run(["ffmpeg","-v","error","-y","-f","concat","-i","flight.txt","-c","copy",
            "-video_track_timescale","12288","complete-pass.mp4"],check=True)
    check("complete-pass.mp4",288,3840)
    os.replace("complete-pass.mp4","part-2.mp4")


def part(i):
    """Rebuild only this part. Replace a previous file only on success."""
    if i == 2:
        return fly()
    os.environ["BEIMING_HDR"] = "1"
    a, b = cuts[i:i+2]
    name = f"part-{i}"
    encode(name+".new.mp4", 3840, a, b, 3, "14")
    os.replace(name+".new.mp4", name+".mp4")


def join():
    names = [f"part-{i}.mp4" for i in range(len(cuts)-1)]
    Path("join.txt").write_text("".join("file '"+s+"'\n" for s in names), encoding="ascii")
    sp.run(["ffmpeg", "-loglevel", "error", "-y", "-f", "concat", "-i", "join.txt",
            "-c", "copy", "-video_track_timescale", "24000", "picture.mp4"], check=True)
    # The five parts are frame-checked at the time of encoding. Verify
    # the join's packet timestamps before the two full decode checks.
    frames = sp.check_output(["ffprobe","-v","error","-select_streams","v","-show_entries",
                             "packet=pts","-of","csv=p=0","picture.mp4"])
    assert sorted(map(int,frames.split())) == list(range(0,1440000,1000))
    mux("picture.mp4", "../Beiming-VII-4K.mp4")
    mux("part-2.mp4", "../Beiming-VII-Flight-4K.mp4", 744, 1032)
    mux("part-4.mp4", "../Beiming-VII-Shadow-4K.mp4", 1272, 1440)
    sp.run(["ffmpeg", "-v", "error", "-y", "-i", "../Beiming-VII-4K.mp4", "-vf",
            "scale=1920:1080:flags=lanczos", "-c:v", "h264_nvenc", "-preset", "p6",
            "-rc", "vbr", "-cq", "16", "-b:v", "0", "-c:a", "copy", "-movflags",
            "+faststart", "../Beiming-VII-HD.mp4"], check=True)


    sp.run(["ffmpeg", "-v", "error", "-y", "-i", "../Beiming-VII-Flight-4K.mp4", "-vf",
            "scale=1920:1080:flags=lanczos", "-c:v", "h264_nvenc", "-preset", "p6",
            "-rc", "vbr", "-cq", "14", "-b:v", "0", "-c:a", "copy", "-movflags",
            "+faststart", "../Beiming-VII-Flight-HD.mp4"], check=True)


if __name__ == "__main__":
    mode = sys.argv[1] if len(sys.argv) == 2 else "help"
    if mode in ("preview", "picture"):
        encode("cut.mp4", 1152, 0, 1440, 1)
    if mode in ("preview", "sound"):
        mux("cut.mp4", "reel.mp4")
    elif mode == "pass":
        encode("pass-picture.mp4", 1440, 744, 1032, 1, "14")
        mux("pass-picture.mp4", "pass.mp4", 744, 1032)
    elif mode == "test":
        encode("sample-picture.mp4", 1280, 876, 948, 2)
        mux("sample-picture.mp4", "sample.mp4", 876, 948)
    elif mode == "final":
        for i in range(len(cuts)-1):
            part(i)
        join()
    elif mode.startswith("part"):
        part(int(mode[4:]))
    elif mode == "approach":
        fly(reuse_tail=True)
    elif mode == "join":
        join()
    elif mode != "picture":
        sys.exit("Choose preview, test or final.")
