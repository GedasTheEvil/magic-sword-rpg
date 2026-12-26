"""The voices of the animals (plan animal-sounds): what the farm, the birds and the wolves say while idle, and the cry
or the wings of one that flees.

    python3 tools/audio/animals.py list              the sounds and what they are made of
    python3 tools/audio/animals.py play [SOUND ...]  each shipped sound in turn with its name (q: the next one)
    python3 tools/audio/animals.py fetch [SOUND ...] writes media/sounds/monsters/animals/SOUND.wav and CREDITS.md
    python3 tools/audio/animals.py check [OUT.png]   length, loudness, peak, both ends; OUT.png: their spectrograms

The files are VOICE_idle_N.wav and VOICE_flee.wav, VOICE as monsters.tsv's `voice` names it (src/game/animal_sounds.cpp
finds them). A sound is a piece of a recording, its steady noise taken out (cleaned), or synthesized here (the cows' lows,
the sparrows, the wolves' far howl: no clean CC0 recording was found). Only CC0 recordings, the licence read on the
recording's own page. The downloads stay in tmp/animals-src/, a folder each. Levels as tools/audio/actions.py measures
them (the loudest 50 ms); the game lowers them by the distance. Mono 22050 Hz, 16 bit. An agent never runs `play`.
Needs ffmpeg (ffplay), numpy, scipy; Pillow for the spectrograms.
"""

import os
import subprocess
import sys
import wave
from dataclasses import dataclass
from typing import Callable

import numpy as np
from scipy.ndimage import uniform_filter
from scipy.signal import istft, stft

import actions as a
import wolf

OUT = os.path.join(a.REPO, "media", "sounds", "monsters", "animals")
CACHE = os.path.join(a.REPO, "tmp", "animals-src")
AGENT = "CC0SoundFetch/1.0"
READ = "2026-12-26"  # the day the licences were read on the sources' pages: CC0
ARCHIVE = "https://archive.org/"


@dataclass
class Source:
    title: str
    author: str
    item: str  # archive.org's
    file: str

    @property
    def page(self):
        return ARCHIVE + "details/" + self.item

    @property
    def url(self):
        return ARCHIVE + "download/" + self.item + "/" + self.file


@dataclass
class Clip:
    what: str
    level: float  # dB (actions.finish)
    source: str = ""  # or
    make: Callable | None = None
    start: float = 0.0
    end: float = 0.0
    low: float = 150.0  # what lies under it is cut, Hz
    high: float = 9000.0
    fade: float = 0.08  # seconds its end dies away in
    clean: float = 1.0  # how much of the steady noise is taken out; 0: left


USC = "Sunset Editorial Collection, USC School of Cinematic Arts (Red Library)"


def usc(group, file):
    return Source(file[:-4].replace("%20", " "), USC, "Red_Library_Animals_" + group, file)


SOURCES = {
    "goats": usc("Farm", "R01-36-Goats%20Bleating.wav"),
    "dog_single": usc("Dogs", "R01-62-Single%20Dog%20Barks.wav"),
    "dog_small": usc("Dogs", "R29-52-Small%20Dog%20Barks.wav"),
    "dog_whimper": usc("Dogs", "R01-13-Dog%20Whimpering.wav"),
    "hens": usc("Birds", "R01-55-Chicken%20Vocals.wav"),
    "hens_close": usc("Birds", "R01-58-Close%20Chicken%20Vocals.wav"),
    "hens_cluck": usc("Birds", "R05-05-Chickens%20Clucking.wav"),
    "hens_agitated": usc("Birds", "R01-09-Chickens%20Agitated%20and%20Excited.wav"),
    "wings": usc("Birds", "R21-40b-Bird%20Wings%20Flapping.wav"),
    "horse_snorts": usc("Horses_1", "R12-57-Horses%20Snorting.wav"),
    "horse_snort": usc("Horses_1", "R13-04-Horse%20Snort.wav"),
    "whinnies": usc("Horses_1", "R12-58-Several%20Horse%20Whinnies.wav"),
    "neighs": usc("Horses_1", "R13-02-Scared%20Neighs.wav"),
    "donkey": Source("Donkey, Braying", "Nicholas A. Judy (The Designer's Choice)",
                     "Designers-Choice-Collection-Animals",
                     "ANIMALS/HORSE/ANMLHors-Samsung%20Galaxy%20Smartphone%2C%20CU_Donkey%2C%20Braying_"
                     "The%20Designer%27s%20Choice_GNRL1.wav"),
    "crows": Source("Cuervos en Viena", "Albert Murillo", "1200pxCrowsInEngland", "Cuervos%20en%20Vienna.wav"),
}


# --- synthesized -----------------------------------------------------------------------------------------------------

def formants(x, tracks):
    """x through resonances whose Hz glide: (start Hz, end Hz, gain) each, crossfaded over the sound."""
    u = np.linspace(0, 1, len(x))
    out = np.zeros(len(x))
    for hz0, hz1, gain in tracks:
        steps = 5
        for k in range(steps):
            hz = hz0 + (hz1 - hz0) * k / (steps - 1)
            weight = np.clip(1 - np.abs(u * (steps - 1) - k), 0, 1)
            out += gain * weight * a.band(x, hz * 0.82, hz * 1.2)
    return out


def low(dur, start, top, end, opens):
    """A cow's low: a buzzing voice through a mouth shut at first (mm), then open (oo), falling at the end."""
    f = wolf.curve(dur, [(0, start), (dur * 0.35, top), (dur * 0.7, top * 0.97), (dur, end)])
    t = np.arange(len(f)) / a.SR
    f = f * (1 + 0.012 * np.convolve(a.rng.standard_normal(len(f)), np.hanning(900) / np.hanning(900).sum() * 20,
                                     "same"))
    x = wolf.voiced(f, [1 / (k + 1) ** 0.75 for k in range(22)], 0.12, 0.10)
    shut = formants(x, [(210, 260, 1.0), (900, 900, 0.05)])
    mouth = formants(x, [(330, 470, 1.0), (680, 900, 0.75), (2300, 2300, 0.22), (3200, 3200, 0.08)])
    mix = 1 / (1 + np.exp(-(t - opens) / 0.07))
    return wolf.shaped(shut * 0.7 * (1 - mix) + mouth * mix, 0.13, dur * 0.72, dur * 0.09)


def chirp(kind):
    """A house sparrow's chirp: a short note bent up and down, its overtone and a rasp over it."""
    dur = a.rng.uniform(0.07, 0.12)
    base = a.rng.uniform(3000, 3700)
    f = wolf.curve(dur, [(0, base * 0.95), (dur * 0.3, base * a.rng.uniform(1.25, 1.45)),
                         (dur * 0.6, base * 1.05), (dur, base * (1.3 if kind else 0.85))])
    t = np.arange(len(f)) / a.SR
    x = wolf.voiced(f, [1, 0.35, 0.1], 0, 0.05) * (1 - 0.35 * (0.5 + 0.5 * np.sin(2 * np.pi * 170 * t)))
    return x * np.sin(np.pi * np.clip(t / dur, 0, 1)) ** 0.6


def chirps(count):
    out = np.zeros(int((0.25 + 0.34 * count) * a.SR))
    at = 0.01
    for k in range(count):
        a.place(out, chirp(k % 2), at, a.rng.uniform(0.6, 1.0))
        at += a.rng.uniform(0.17, 0.34)
    return out


def flutter(dur, rate, soft):
    """Small wings: a puff of air a beat, the beats dying off as the bird is away."""
    out = np.zeros(int(dur * a.SR))
    at, k = 0.0, 0
    while at < dur - 0.06:
        t = a.t_axis(0.05)
        puff = a.band(a.noise(0.05), 350, soft) * np.sin(np.pi * t / 0.05) ** 2
        a.place(out, puff, at, np.exp(-at / (dur * 0.45)) * a.rng.uniform(0.7, 1.0))
        at += a.rng.normal(1 / rate, 0.05 / rate)
        k += 1
    return out


def sparrow_off():
    out = flutter(0.8, 22, 3500) * 2.5
    for at in (0.0, 0.13, 0.24):
        a.place(out, chirp(1), at, 0.6)
    return out


def far_howl(lines):
    """The pack's howl from over the forest: the highs gone, the echo long."""
    out = np.zeros(int(5.2 * a.SR))
    for at, gain, line in lines:
        a.place(out, wolf.howl_line(*line), at, gain)
    out = a.lowpass(out, 900)
    dry = out.copy()
    for delay, gain in ((0.23, 0.4), (0.41, 0.3), (0.67, 0.22), (1.02, 0.14), (1.5, 0.08)):
        n = int(delay * a.SR)
        out[n:] += gain * a.lowpass(dry, 650)[:len(out) - n]
    return out


CLIPS = {
    "cow_idle_1": Clip("a cow lows, long", -17, make=lambda: low(2.1, 118, 158, 104, 0.55)),
    "cow_idle_2": Clip("a cow lows, short", -18, make=lambda: low(1.35, 128, 172, 120, 0.3)),
    "cow_idle_3": Clip("a cow hums, its mouth hardly open", -20, make=lambda: low(1.5, 108, 136, 100, 1.0)),
    "goat_idle_1": Clip("a goat bleats", -18, "goats", start=2.1, end=3.6),
    "goat_idle_2": Clip("a goat bleats, longer", -18, "goats", start=5.0, end=6.65),
    "goat_idle_3": Clip("a goat bleats, short", -18, "goats", start=6.9, end=8.25),
    "goat_flee": Clip("a goat's cry as it runs", -16, "goats", start=1.05, end=2.08),
    "horse_idle_1": Clip("a horse snorts", -20, "horse_snorts", start=0.55, end=1.25, low=90, clean=0.6),
    "horse_idle_2": Clip("a horse blows", -20, "horse_snort", start=0.85, end=1.85, low=90, clean=0.6),
    "horse_idle_3": Clip("a horse whinnies", -19, "whinnies", start=3.4, end=5.75),
    "horse_flee": Clip("a horse neighs, frightened", -16, "neighs", start=0.65, end=1.9),
    "donkey_idle_1": Clip("a donkey brays", -17, "donkey", start=0.6, end=4.35, low=120),
    "donkey_idle_2": Clip("a donkey brays, dying off", -18, "donkey", start=3.4, end=6.2, low=120),
    "dog_idle_1": Clip("the spitz yaps", -17, "dog_small", start=2.62, end=3.45),
    "dog_idle_2": Clip("the spitz yaps twice", -17, "dog_small", start=0.2, end=0.95),
    "dog_flee": Clip("the spitz whimpers", -19, "dog_whimper", start=0.95, end=2.7),
    "laika_idle_1": Clip("the laika barks twice", -17, "dog_single", start=0.98, end=2.25),
    "laika_idle_2": Clip("the laika barks once", -17, "dog_single", start=5.7, end=6.4),
    "laika_flee": Clip("the laika whimpers (the spitz's, deeper)", -18, "dog_whimper", start=0.95, end=2.7),
    "hen_idle_1": Clip("a hen clucks", -21, "hens", start=10.2, end=11.65, low=250),
    "hen_idle_2": Clip("a hen clucks sharply", -22, "hens_cluck", start=0.22, end=1.4, low=250),
    "hen_idle_3": Clip("a hen clucks, near", -21, "hens_close", start=0.05, end=1.7, low=250),
    "hen_flee": Clip("a hen squawks", -17, "hens_agitated", start=1.2, end=2.75, low=250),
    "crow_idle_1": Clip("a crow caws", -18, "crows", start=1.85, end=4.3, low=500),
    "crow_idle_2": Clip("a crow caws, calling on", -18, "crows", start=25.0, end=28.0, low=500),
    "crow_idle_3": Clip("a crow caws, hoarse", -18, "crows", start=63.75, end=67.0, low=500),
    "crow_flee": Clip("a crow's wings", -19, "wings", start=0.95, end=2.3, low=120, clean=0.9, fade=0.9),
    "sparrow_idle_1": Clip("a sparrow chirps", -23, make=lambda: chirps(3)),
    "sparrow_idle_2": Clip("a sparrow chirps on", -23, make=lambda: chirps(5)),
    "sparrow_idle_3": Clip("a sparrow chirps once or twice", -24, make=lambda: chirps(2)),
    "sparrow_flee": Clip("a sparrow flutters off", -21, make=sparrow_off),
    "wolf_idle_1": Clip("a wolf howls far off", -20,
                        make=lambda: far_howl([(0, 1.0, (3.0, 270, 430, 290, 1.9))])),
    "wolf_idle_2": Clip("a wolf howls far off, another answers", -20,
                        make=lambda: far_howl([(0, 1.0, (2.6, 250, 400, 280, 1.4)),
                                               (1.2, 0.6, (2.7, 300, 505, 330, 1.6))])),
}
PITCH = {"laika_flee": 0.8}  # played slower, so deeper


# --- made and checked ------------------------------------------------------------------------------------------------

def source(name):
    """The recording, downloaded once into a folder of its own."""
    s = SOURCES[name]
    path = os.path.join(CACHE, name, "download.wav")
    if not os.path.exists(path):
        os.makedirs(os.path.dirname(path), exist_ok=True)
        print(f"  download {s.url}")
        subprocess.run(["curl", "-sSfL", "-A", AGENT, "--max-time", "900", "-o", path + ".part", s.url], check=True)
        os.replace(path + ".part", path)
    return path


def decode(path, rate=a.SR):
    raw = subprocess.run(["ffmpeg", "-v", "error", "-nostdin", "-i", path, "-vn", "-ac", "1", "-ar", str(rate), "-f",
                          "f32le", "-"], capture_output=True, check=True).stdout
    return np.frombuffer(raw, np.float32).astype(np.float64)


def cleaned(x, start, end, amount):
    """x from start to end (seconds), the steady noise of its quieter moments taken out of every frequency."""
    n = 1024
    _, t, spec = stft(x, a.SR, nperseg=n, noverlap=n * 3 // 4)
    size = np.abs(spec)
    loud = size.sum(axis=0)
    heard = loud > loud.max() * 1e-4  # not the digital silence between two takes
    quiet = heard & (loud <= np.quantile(loud[heard], 0.25))
    noise = np.sqrt((size[:, quiet] ** 2).mean(axis=1))[:, None]
    keep = uniform_filter(np.clip(1 - (1.8 * noise / np.maximum(size, 1e-12)) ** 2, 0.03, 1), (3, 3))
    _, y = istft(spec * (1 - amount + amount * keep), a.SR, nperseg=n, noverlap=n * 3 // 4)
    return y[int(start * a.SR):int(end * a.SR)]


def make(name):
    clip = CLIPS[name]
    a.rng = np.random.default_rng(sum(name.encode()))
    if clip.make:
        x = clip.make()
    else:
        pitch = PITCH.get(name, 1.0)
        x = decode(source(clip.source), round(a.SR / pitch))
        x = cleaned(x, clip.start / pitch, clip.end / pitch, clip.clean)
        x = a.band(x, clip.low, clip.high)
        x[:200] *= np.linspace(0, 1, 200)
    return a.finish(x, clip.level, clip.fade)


def credit_lines():
    lines = ["# Animal sounds: credits", "",
             "The animals' idle voices and flights (plan animal-sounds). Every recording is CC0 (public domain): no",
             "credit is needed, these are given anyway. Written by tools/audio/animals.py from its table; edit the table,",
             "not this. Changed here: a piece cut out, the noise taken out, the level set. Synthesized: made by the",
             "script, no recording in it. The other sounds of this folder are synthesized too (tools/audio/).", "",
             "| File | Sound | Recording | Author | Licence | Read on | Source |", "|---|---|---|---|---|---|---|"]
    for name, clip in CLIPS.items():
        if clip.source:
            s = SOURCES[clip.source]
            lines.append(f"| `{name}.wav` | {clip.what} | {s.title} | {s.author} | CC0 | {READ} | <{s.page}> |")
        else:
            lines.append(f"| `{name}.wav` | {clip.what} | synthesized | - | our own | - | tools/audio/animals.py |")
    return lines


def path_of(name):
    return os.path.join(OUT, name + ".wav")


def fetch(names):
    os.makedirs(OUT, exist_ok=True)
    for name in names:
        with wave.open(path_of(name), "wb") as w:
            w.setnchannels(1)
            w.setsampwidth(2)
            w.setframerate(a.SR)
            w.writeframes((make(name) * 32767).astype("<i2").tobytes())
        print(name)
    with open(os.path.join(OUT, "CREDITS.md"), "w", encoding="utf-8") as f:
        f.write("\n".join(credit_lines()) + "\n")


def show(names):
    for name in names:
        clip = CLIPS[name]
        print(f"{name:15} {clip.what}: {SOURCES[clip.source].title if clip.source else 'synthesized'}")


def play(names):
    for name in names:
        print(f"{name}: {CLIPS[name].what}   [q: next, Ctrl+C: stop]", flush=True)
        subprocess.run(["ffplay", "-hide_banner", "-loglevel", "error", "-nodisp", "-autoexit", path_of(name)],
                       check=False)


def check(picture):
    rows = []
    for name in CLIPS:
        x = decode(path_of(name))
        ends = max(abs(x[0]), abs(x[-1]))
        print(f"{name:15} {len(x) / a.SR:5.2f} s  loudest {a.db(a.loudness(x)):6.1f} dB  "
              f"peak {a.db(np.abs(x).max()):5.1f} dB  ends {ends:.4f}")
        rows.append((name, x))
    if picture:
        sheet(rows, picture)


def sheet(rows, out):
    from PIL import Image, ImageDraw
    wide, high, across = 480, 130, 4
    page = Image.new("L", (across * wide, (len(rows) + across - 1) // across * high))
    draw = ImageDraw.Draw(page)
    for i, (name, x) in enumerate(rows):
        _, _, spec = stft(x, a.SR, nperseg=512, noverlap=448)
        level = np.clip((a.db(np.abs(spec[::-1]) + 1e-7) + 95) / 70, 0, 1) * 255
        at = (i % across * wide, i // across * high)
        page.paste(Image.fromarray(level.astype(np.uint8)).resize((wide - 4, high - 4)), at)
        draw.text((at[0] + 3, at[1] + 2), f"{name} {len(x) / a.SR:.1f} s", fill=255)
    page.save(out)


def main():
    commands = {"list": show, "play": play, "fetch": fetch}
    command, args = (sys.argv[1] if len(sys.argv) > 1 else ""), sys.argv[2:]
    if command == "check":
        check(args[0] if args else "")
    elif command in commands:
        unknown = [name for name in args if name not in CLIPS]
        if unknown:
            sys.exit(f"animals.py: no sound {', '.join(unknown)} (list)")
        commands[command](args or list(CLIPS))
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
