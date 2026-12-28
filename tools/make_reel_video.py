#!/usr/bin/env python3
"""The demo reel as a video: the plugin's own window, filmed while it plays the reel, over the sound of the reel as it is.

    python3 tools/make_reel.py /tmp/render_reel OUTFOLDER                    (writes the script of the reel, Vaskikas-demo-reel.txt)
    FILM=1 python3 tools/bench/build_window.py build/film                    (needs a finished Linux build)
    DISPLAY=:97 python3 tools/make_reel_video.py build/film OUTFOLDER/Vaskikas-demo-reel.txt Reel/Vaskikas-demo-reel.mp3 OUT.mp4 [PART ...]

With PART (counted from 0) only those parts are filmed anew; the others are taken from OUT-parts, where every part is kept.
Writes OUT.mp4 (1920 x 1080, 30 frames a second, H.264 and AAC, ready to be streamed) and OUT.jpg, the still for before it plays.
"""
import os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

POSTER = 13.5                                                       # seconds
FORGE, PLAYERS = "0 84 1190", "20 84 846"                            # where the camera is: x, y, width (a third as high)
TONE, COLORS, BLEND = "click 274 106", "click 340 106", "click 408 106"
def lane(color): return f"{36 + 208 * (color > 8)} {219 + 33 * ((color - 1) % 8)} 200 30"      # one of the sixteen of the Colors tab

# Every part: its name (nothing: the preset's), what it says, and how it is filmed (see tools/bench/film.cpp)
SHOTS = [
    ("", "One French horn, alone, with the theme", "cam 0 0 0 1840", "cam 1 0 0 1840", f"cam 4.5 {FORGE}"),
    ("", "Every key has the instruments that would play it, from tubas to trumpets", f"cam 0 {FORGE}", f"spot .3 4 34 122 268 36"),
    ("", "The vibrato comes late, as a player's does", "first", f"cam 0 {FORGE}", "cam .8 20 160 720", "spot 1 7.4 120 172 158 96"),
    ("Three soloists", "A flute, an oboe and a bassoon in conversation"),
    ("Clarinet, sax and tuba", "Swing, and a tuba that walks"),
    ("", "The color of a note chooses how it is played: staccato, a fall, a shake, a scoop, a growl", "first", COLORS, f"cam 0 {FORGE}", *(f"spot .4 7.6 {lane(n)}" for n in (4, 9, 10, 12, 15))),
    ("", "Sixteen stops, and pipes that speak one by one", f"cam 0 {FORGE}", "spot .3 5 36 156 408 326"),
    ("", "Players and synth on one breath", BLEND, f"cam 0 {FORGE}", "spot .3 3.7 36 216 408 112"),
    ("", "The pad goes from the players to the synth, and the fire follows", f"cam 0 {FORGE}", "spot .3 7.6 464 84 372 396"),
    ("Saxes over a bass section", "Players with the attack of a synth"),
    ("", "A trumpet in front, a saw right behind it", "first", BLEND, f"cam 0 {FORGE}", "cam 1.5 0 0 1840", "cam 6 0 0 1840"),
    ("All together", "Five of them at once, and a last chord in major", "end 20.6"),
]

tool, script, sound, out = sys.argv[1:5]
out = Path(out).resolve(); kept = out.with_name(out.stem + "-parts"); kept.mkdir(parents=True, exist_ok=True)
starts, names = [], []
for start, name in re.findall(r"^seg (\S+) .*\|(.*)$", Path(script).read_text(), re.M):
    if not starts or start != starts[-1]: starts.append(start); names.append(name)
assert len(starts) == len(SHOTS), f"{len(starts)} parts in the reel, {len(SHOTS)} are filmed"
shots = kept / "shots.txt"
shots.write_text("".join("\n".join(["part", f"name {name or names[i]}", f"says {says}", *how]) + "\n" for i, (name, says, *how) in enumerate(SHOTS)))

def film(i):
    to = kept / f"{i:02d}.mp4"
    if to.exists() and len(sys.argv) > 5 and str(i) not in sys.argv[5:]: return to
    frames = subprocess.Popen([tool, script, str(shots), str(i)], stdout=subprocess.PIPE)
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "1920x1080", "-r", "30", "-i", "-", "-vf", "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p",
                    "-c:v", "libx264", "-preset", "medium", "-crf", "17", "-threads", "2", "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709", str(to)], stdin=frames.stdout, check=True)
    if frames.wait(): sys.exit(f"part {i} was not filmed")
    return to

with ThreadPoolExecutor(os.cpu_count()) as pool: parts = list(pool.map(film, range(len(SHOTS))))
listed = kept / "parts.txt"; listed.write_text("".join(f"file '{p}'\n" for p in parts))
subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "concat", "-safe", "0", "-i", str(listed), "-i", sound, "-map", "0:v", "-map", "1:a", "-c:v", "copy", "-c:a", "aac", "-b:a", "256k",
                "-movflags", "+faststart", "-shortest", str(out)], check=True)
subprocess.run(["ffmpeg", "-v", "error", "-y", "-ss", str(POSTER), "-i", str(out), "-frames:v", "1", "-q:v", "2", str(out.with_suffix(".jpg"))], check=True)
print(out, subprocess.run(["ffprobe", "-v", "error", "-show_entries", "format=duration,size", "-of", "csv=p=0", str(out)], capture_output=True, text=True).stdout.strip())
