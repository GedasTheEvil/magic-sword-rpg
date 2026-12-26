"""The maps' music (plan map-music): fetches the tracks, evens and loops them, plays them to the user's ear.

    python3 tools/audio/map_music.py list               the slots, their tracks and runners-up
    python3 tools/audio/map_music.py play [SLOT ...]    the shipped tracks one after the other (q: the next one)
    python3 tools/audio/map_music.py play --all [SLOT ...]   each slot's runners-up after its track (fetched first)
    python3 tools/audio/map_music.py fetch [SLOT ...]   writes media/sounds/music/SLOT.ogg and CREDITS.md
    python3 tools/audio/map_music.py check              the shipped files' length, loudness, level at the loop's seam

To swap a slot's track: put another TRACKS name first in its SLOTS row, `fetch SLOT`, and its line in
content/credits.txt. Only CC0 tracks, the licence read on the track's own page. The downloads stay in
build/music-src/, a folder each. Every track: the silence at its ends cut, a piece that does not loop by itself
crossfaded over its own start (`xfade` seconds), the same loudness (TARGET_LUFS: one
gain, only its highest peaks rounded off),
Ogg Vorbis, 44.1 kHz stereo. An agent never runs `play`: it is heard. Needs ffmpeg (ffplay) and numpy.
"""

import json
import os
import subprocess
import sys
import zipfile
from dataclasses import dataclass

import numpy as np

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT = os.path.join(REPO, "media", "sounds", "music")
CACHE = os.path.join(REPO, "build", "music-src")
RATE = 44100
TARGET_LUFS = -20.0  # a bed under the effects and the ambience
KNEE, CEILING = 0.7, 0.9  # a peak past KNEE is rounded off, never past CEILING
QUALITY = "3"  # libvorbis -q, ~112 kb/s
SILENCE_DB = -55.0
REST_S = 1.0  # kept of the silence after a piece that ends
AUDIO = (".ogg", ".mp3", ".wav", ".flac")
OGA = "https://opengameart.org/content/"
OGA_FILES = "https://opengameart.org/sites/default/files/"
ARCHIVE = "https://archive.org/details/"
ARCHIVE_FILES = "https://archive.org/download/"


@dataclass
class Track:
    title: str
    author: str
    page: str
    url: str
    read: str  # the day its licence was read on `page`: CC0
    member: str = ""  # the file inside a zip
    xfade: float = 0.0  # seconds; 0: it loops by itself, or ends and begins again
    note: str = ""


TRACKS = {
    "soi1": Track("Soi vienosti murheeni soitto", "Aanimaisema-tiimi", ARCHIVE + "soi-vienosti-murheeni-soitto",
                  ARCHIVE_FILES + "soi-vienosti-murheeni-soitto/soi%20vienosti%20murheeni%20soitto.mp3", "2026-12-26",
                  xfade=3, note="5-string kantele and drone (Finnish); the tune: Oskar Merikanto, 1899, public domain"),
    "soi2": Track("soi vienosti murheeni soitto pt2", "Aanimaisema-tiimi",
                  ARCHIVE + "soi-vienosti-murheeni-soitto-pt-2",
                  ARCHIVE_FILES + "soi-vienosti-murheeni-soitto-pt-2/soi%20vienosti%20murheeni%20soitto%20pt2.mp3",
                  "2026-12-26", xfade=8, note="ambient drone, the second part of `baltic_1`'s piece"),
    "kantele": Track("5-string kantele soundscape", "Aanimaisema-tiimi",
                     ARCHIVE + "724388-aanimaisema-tiimi-5-string-kantele-soundscape-fx",
                     ARCHIVE_FILES + "724388-aanimaisema-tiimi-5-string-kantele-soundscape-fx/"
                     "724388__aanimaisema-tiimi__5-string-kantele-soundscape-fx.flac", "2026-12-26", xfade=1.5,
                     note="several 5-string kanteles (Finnish)"),
    "bards": Track("Medieval: The Bard's Tale", "RandomMind", OGA + "medieval-the-bards-tale",
                   OGA_FILES + "The_Bards_Tale.mp3", "2026-12-26"),
    "tower": Track("Medieval: The Old Tower Inn", "RandomMind", OGA + "medieval-the-old-tower-inn",
                   OGA_FILES + "The_Old_Tower_Inn.mp3", "2026-12-26"),
    "exploration": Track("Medieval: Exploration", "RandomMind", OGA + "medieval-exploration",
                         OGA_FILES + "Exploration_0.mp3", "2026-12-26"),
    "dowland": Track("If my complaints could passions move (John Dowland, 1597)", "Of Far Different Nature",
                     OGA + "historic-renaissance-music-from-1597-if-my-complaints-could-passions-move-by-john-dowland",
                     OGA_FILES + "Of%20Far%20Different%20Nature%20x%20John%20Dowland%20-%20If%20my%20Complaints%20"
                     "Could%20Passions%20Move_0.mp3", "2026-12-26"),
    "lament": Track("Fantasy: Lament for a Warrior's Soul", "RandomMind", OGA + "fantasy-lament-for-a-warriors-soul",
                    OGA_FILES + "Lament_for_a_Warriors_Soul_REUPLOAD.mp3", "2026-12-26",
                    note="STAND-IN: a sad medieval piece, not Slavic"),
    "cathedral": Track("Cathedral", "Umplix", OGA + "cathedral-0", OGA_FILES + "cathedral.wav", "2026-12-26",
                       note="STAND-IN: choir and organ, not Slavic"),
    "interweave": Track("Interweave", "Spring Spring", OGA + "interweave", OGA_FILES + "interweave_0.ogg",
                        "2026-12-26", note="STAND-IN: zither, bells, choir and drums, not Slavic"),
    "cave2": Track("Cave 2", "HoliznaCC0", OGA + "caves-collection", OGA_FILES + "caves_zip_0.zip", "2026-12-26",
                   member="Caves Zip/01 HoliznaCC0 - Cave 2.ogg", note="dungeon-crawl's bat galleries"),
    "dark_cavern": Track("Dark Cavern Ambient (loop)", "Paul Wortmann", OGA + "dark-cavern-ambient",
                         OGA_FILES + "dark_cavern_ambient_002.ogg", "2026-12-26", xfade=0.05,
                         note="dungeon-crawl's web halls"),
    "caverns": Track("Ancient Caverns (horror ambient loop)", "congusbongus",
                     OGA + "ancient-caverns-horror-ambient-loop", OGA_FILES + "caverns_0.ogg", "2026-12-26"),
    "tomb": Track("Forgoten tomb ambience", "kindland", OGA + "forgoten-tomb-ambience",
                  OGA_FILES + "Forgoten_tombs_1.mp3", "2026-12-26", note="dungeon-crawl's tomb entrance"),
}

# The file's slot: its track, then the runners-up.
SLOTS = {
    "menu": ("kantele", "soi1"),
    "baltic_1": ("soi1", "kantele"),
    "baltic_2": ("soi2", "kantele"),
    "medieval_1": ("bards", "tower"),
    "medieval_2": ("exploration", "dowland"),
    "slavic_1": ("lament", "interweave"),
    "slavic_2": ("cathedral", "interweave"),
    "dungeon_1": ("cave2", "tomb"),
    "dungeon_2": ("dark_cavern", "tomb"),
    "dungeon_3": ("caverns", "tomb"),
}


def source(name):
    """The track's file, downloaded once into a folder of its own; of a zip only its one audio member."""
    track = TRACKS[name]
    folder = os.path.join(CACHE, name)
    os.makedirs(folder, exist_ok=True)
    suffix = os.path.splitext(track.url)[1]
    path = os.path.join(folder, "download" + suffix)
    if not os.path.exists(path):
        print(f"  download {track.url}")
        subprocess.run(["curl", "-sSfL", "--max-time", "900", "-o", path + ".part", track.url], check=True)
        os.replace(path + ".part", path)
    if track.member:
        suffix = os.path.splitext(track.member)[1]
        unpacked = os.path.join(folder, "member" + suffix)
        if not os.path.exists(unpacked):
            with zipfile.ZipFile(path) as z, open(unpacked, "wb") as f:
                f.write(z.read(track.member))
        path = unpacked
    if suffix not in AUDIO:
        raise SystemExit(f"{name}: {suffix} is no audio file")
    return path


def decode(path):
    raw = subprocess.run(["ffmpeg", "-v", "error", "-nostdin", "-i", path, "-vn", "-ac", "2", "-ar", str(RATE),
                          "-f", "f32le", "-"], capture_output=True, check=True).stdout
    return np.frombuffer(raw, np.float32).reshape(-1, 2)


def loudness(path):
    log = subprocess.run(["ffmpeg", "-hide_banner", "-nostdin", "-i", path, "-af",
                          "loudnorm=print_format=json", "-f", "null", "-"], capture_output=True, text=True,
                         check=True).stderr
    m = json.loads(log[log.rindex("{"):log.rindex("}") + 1])
    return float(m["input_i"]), float(m["input_tp"])


def trim(x, rest):
    """The silence at both ends cut, `rest` seconds of it kept at the end."""
    loud = np.flatnonzero(np.abs(x).max(axis=1) > 10 ** (SILENCE_DB / 20))
    return x[loud[0]:min(len(x), loud[-1] + 1 + int(rest * RATE))]


def looped(x, seconds):
    """The end faded into the start, so the file's last sample runs on into its first."""
    n = int(seconds * RATE)
    t = np.linspace(0, np.pi / 2, n, dtype=np.float32)[:, None]
    return np.concatenate([x[n:-n], x[-n:] * np.cos(t) + x[:n] * np.sin(t)])


def soft_peaks(x):
    over = np.maximum(np.abs(x) - KNEE, 0) / (CEILING - KNEE)
    return np.where(over > 0, np.sign(x) * (KNEE + (CEILING - KNEE) * np.tanh(over)), x)


def write(x, path):
    ogg = ["-c:a", "libvorbis", "-q:a", QUALITY] if path.endswith(".ogg") else ["-c:a", "pcm_f32le"]
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-nostdin", "-f", "f32le", "-ar", str(RATE), "-ac", "2", "-i", "-",
                    "-map_metadata", "-1", "-fflags", "+bitexact", *ogg, path],
                   input=x.astype(np.float32).tobytes(), check=True)


def make(name, path):
    track = TRACKS[name]
    x = trim(decode(source(name)), 0 if track.xfade else REST_S)
    if track.xfade:
        x = looped(x, track.xfade)
    even = os.path.join(CACHE, name, "even.wav")
    write(x, even)
    lufs, peak = loudness(even)
    gain = TARGET_LUFS - lufs
    write(soft_peaks(x * 10 ** (gain / 20)), path)
    os.remove(even)
    print(f"  {lufs:.1f} LUFS, peak {peak:.1f} dB, gain {gain:+.1f} dB")


def credit_lines():
    lines = ["# Music credits", "",
             "One track per map (its `music` line; plan map-music) and the main menu's. Every track is CC0 (public",
             "domain): no credit is needed, these are given anyway. Written by tools/audio/map_music.py from its",
             "table; edit the table, not this. Changed here: the silence at the ends cut, some crossfaded into a loop,",
             "the loudness evened. STAND-IN: no CC0 track of the wanted kind was found; a later one replaces the file.",
             "", "| File | Track | Author | Licence | Read on | Source | Note |", "|---|---|---|---|---|---|---|"]
    for slot, names in SLOTS.items():
        t = TRACKS[names[0]]
        lines.append(f"| `{slot}.ogg` | {t.title} | {t.author} | CC0 | {t.read} | <{t.page}> | {t.note} |")
    return lines


def fetch(slots):
    for slot in slots:
        print(f"{slot}: {TRACKS[SLOTS[slot][0]].title}")
        make(SLOTS[slot][0], os.path.join(OUT, slot + ".ogg"))
    with open(os.path.join(OUT, "CREDITS.md"), "w", encoding="utf-8") as f:
        f.write("\n".join(credit_lines()) + "\n")


def show(slots):
    for slot in slots:
        for i, name in enumerate(SLOTS[slot]):
            t = TRACKS[name]
            print(f"{slot if i == 0 else '  or':11} {name:12} {t.title} ({t.author}){': ' + t.note if t.note else ''}")


def play(slots, runners_up):
    for slot in slots:
        for i, name in enumerate(SLOTS[slot][:None if runners_up else 1]):
            path = os.path.join(OUT, slot + ".ogg")
            if i > 0:
                path = os.path.join(CACHE, name, "candidate.ogg")
                if not os.path.exists(path):
                    make(name, path)
            t = TRACKS[name]
            print(f"\n{slot}{' runner-up' if i else ''}: {t.title} ({t.author}) {t.note}   [q: next, Ctrl+C: stop]")
            subprocess.run(["ffplay", "-hide_banner", "-loglevel", "error", "-nodisp", "-autoexit", path], check=False)


def check(slots):
    """Seam: the jump from the last sample to the first against the largest step within the second round it."""
    total = 0
    print(f"{'slot':11} {'length':>6} {'LUFS':>6} {'peak':>5} {'jump':>6} {'step':>6} {'end dB':>6} {'start':>6} "
          f"{'MB':>5}")
    for slot in slots:
        path = os.path.join(OUT, slot + ".ogg")
        x = decode(path)
        lufs, peak = loudness(path)
        half = RATE // 2
        step = max(np.abs(np.diff(x[:half], axis=0)).max(), np.abs(np.diff(x[-half:], axis=0)).max())
        level = [20 * np.log10(np.sqrt((part ** 2).mean()) + 1e-6) for part in (x[-half:], x[:half])]
        size = os.path.getsize(path)
        total += size
        seconds = len(x) / RATE
        print(f"{slot:11} {int(seconds) // 60}:{int(seconds) % 60:02} {lufs:8.1f} {peak:5.1f} "
              f"{np.abs(x[0] - x[-1]).max():6.3f} {step:6.3f} {level[0]:6.0f} {level[1]:6.0f} {size / 1e6:5.1f}")
    print(f"total {total / 1e6:.1f} MB")


def main():
    args = sys.argv[1:]
    runners_up = "--all" in args
    args = [a for a in args if a != "--all"]
    command, slots = (args[0], args[1:] or list(SLOTS)) if args else ("", [])
    commands = {"list": show, "play": lambda s: play(s, runners_up), "fetch": fetch, "check": check}
    unknown = [s for s in slots if s not in SLOTS]
    if command not in commands or unknown:
        raise SystemExit((f"no such slot: {' '.join(unknown)}\n" if unknown else "") + __doc__)
    commands[command](slots)


if __name__ == "__main__":
    main()
