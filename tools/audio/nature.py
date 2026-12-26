"""Nature's loops (plan nature-ambience): the birds by day, the night, the wind, the waters, the bog, the caves.

    python3 tools/audio/nature.py list               the loops and what they are made of
    python3 tools/audio/nature.py play [LOOP ...]    each shipped loop in turn with its name (q: the next one)
    python3 tools/audio/nature.py fetch [LOOP ...]   writes media/sounds/nature/LOOP.ogg and CREDITS.md
    python3 tools/audio/nature.py check [OUT.png]    length, loudness, peak, the seam; OUT.png: their spectrograms

A loop is a piece of a field recording (a LOOPS row's parts: source, start second, level) or synthesized here (the
crickets, the owl, the caves). Only CC0 recordings, the licence read on the recording's own page. The downloads stay in
tmp/nature-src/, a folder each. Every loop: its end crossfaded over its start, its own loudness (`lufs`: far under the
music's -20, near the steps' and the rain's), Ogg Vorbis, 32 kHz stereo. An agent never runs `play`: it is heard.
Needs ffmpeg (ffplay), numpy, scipy; Pillow for the spectrograms.
"""

import os
import subprocess
import sys
from dataclasses import dataclass, field
from typing import Callable

import numpy as np
from scipy.signal import butter, fftconvolve, sosfilt, sosfiltfilt, stft

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT = os.path.join(REPO, "media", "sounds", "nature")
CACHE = os.path.join(REPO, "tmp", "nature-src")
SR = 32000
XFADE = 4.0  # seconds of the end over the start
CEILING = 0.8
QUALITY = "1"  # libvorbis -q
AGENT = "CC0SoundFetch/1.0"
ARCHIVE = "https://archive.org/"
MURILLO = "Albert Murillo"


@dataclass
class Source:
    title: str
    author: str
    page: str
    url: str
    read: str  # the day its licence was read on `page`: CC0
    note: str = ""


@dataclass
class Part:
    source: str
    start: float
    level: float = 0.0  # dB, against the loop's other parts (each first brought to the same rms)
    low: float = 60.0  # what lies under it is cut (Hz): an engine far off, the wind on the microphone


@dataclass
class Loop:
    what: str
    lufs: float
    seconds: float
    parts: list = field(default_factory=list)
    synth: Callable | None = None  # seconds -> stereo samples, mixed over the parts


SOURCES = {
    "laferte": Source("Laferte Sur Amance Pájaros", MURILLO, ARCHIVE + "details/laferte-sur-amance-pajaros",
                      ARCHIVE + "download/laferte-sur-amance-pajaros/Laferte%20sur%20amance%20p%C3%A1jaros.WAV",
                      "2026-12-26", "magpies and small birds at the day's end, a French village"),
    "waidach": Source("Waidachswald Oberschefflenz Abend", "Evillan",
                      "https://commons.wikimedia.org/wiki/File:Waidachswald_Oberschefflenz_Abend_20250616_2005.ogg",
                      "https://upload.wikimedia.org/wikipedia/commons/6/65/"
                      "Waidachswald_Oberschefflenz_Abend_20250616_2005.ogg", "2026-12-26",
                      "birds of a German wood on a summer evening"),
    "chaffinch": Source("Fringilla coelebs singing in Norfolk, England", "Adam Clark",
                        "https://commons.wikimedia.org/wiki/File:Fringilla_coelebs_singing_in_Norfolk,_England.ogg",
                        "https://upload.wikimedia.org/wikipedia/commons/d/d7/"
                        "Fringilla_coelebs_singing_in_Norfolk%2C_England.ogg", "2026-12-26", "a chaffinch"),
    "ollo": Source("Viento en el Valle de Ollo", MURILLO, ARCHIVE + "details/VentAlValleDelOllo",
                   ARCHIVE + "download/VentAlValleDelOllo/Vent%20al%20Valle%20del%20Ollo.wav", "2026-12-26",
                   "wind in the trees of a bare mountain, Navarre"),
    "gardabaer": Source("Islandia Rio Garðabær", MURILLO, ARCHIVE + "details/islandiariogardabaer",
                        ARCHIVE + "download/islandiariogardabaer/Islandia%20rio%20Gar%C3%B0ab%C3%A6r.wav",
                        "2026-12-26", "a small river, Iceland"),
    "malar": Source("Sigtuna Cerca Del Lago Mälar", MURILLO, ARCHIVE + "details/sigtunacercadellagomalar",
                    ARCHIVE + "download/sigtunacercadellagomalar/Sigtuna%20cerca%20del%20Lago%20M%C3%A4lar.wav",
                    "2026-12-26", "the lake Mälaren lapping at Sigtuna, Sweden"),
    "granotes": Source("Riumors Granotes", MURILLO, ARCHIVE + "details/riumors-granotes",
                       ARCHIVE + "download/riumors-granotes/Riumors_granotes.wav", "2026-12-26",
                       "frogs in the flooded fields of Riumors, Catalonia"),
}


# --- synthesized -----------------------------------------------------------------------------------------------------

def times(seconds):
    return np.arange(int(seconds * SR)) / SR


def band(x, low, high, order=2):
    return sosfilt(butter(order, [low, high], btype="band", fs=SR, output="sos"), x)


def panned(mono, pan):
    """-1 left, 1 right, equal power."""
    turn = (pan + 1) * np.pi / 4
    return np.stack([mono * np.cos(turn), mono * np.sin(turn)], axis=1)


def add(out, clip, at):
    i = int(at * SR)
    n = min(len(clip), len(out) - i)
    if n > 0:
        out[i:i + n] += clip[:n]


def room(rng, seconds, dark):
    """A space's echo: noise dying away, `dark` Hz and less, each ear its own."""
    t = times(seconds)
    noise = rng.standard_normal((len(t), 2)) * np.exp(-6.9 * t / seconds)[:, None]
    ir = sosfilt(butter(1, dark, fs=SR, output="sos"), noise, axis=0)
    return ir / np.sqrt((ir ** 2).sum(axis=0))


def echoed(x, ir, wet):
    tail = np.stack([fftconvolve(x[:, c], ir[:, c])[:len(x)] for c in range(2)], axis=1)
    return x + wet * tail


def cricket(rng, seconds, pitch, rate):
    """A field cricket (Gryllus campestris): chirps of four pulses, `rate` a second, near one pure tone; it rests."""
    out = np.zeros(int(seconds * SR))
    t = times(0.022)
    pulse = np.sin(np.pi * t / t[-1]) ** 1.5
    at, rest = rng.uniform(0, 1), rng.uniform(6, 20)
    while at < seconds:
        f = pitch * rng.uniform(0.995, 1.005)
        for k in range(4):
            add(out, pulse * np.sin(2 * np.pi * (f - 1500 * t) * t) * (0.55 + 0.15 * k), at + k * 0.036)
        at += rng.normal(1 / rate, 0.02)
        rest -= 1 / rate
        if rest < 0:
            at += rng.uniform(1.5, 6)
            rest = rng.uniform(8, 25)
    return out


def hoot(rng, seconds, tremble=0.0):
    """One note of a tawny owl: a breathy, flute-like tone that swells, bends and dies."""
    t = times(seconds)
    u = t / seconds
    f = 760 + 70 * np.sin(np.pi * np.minimum(u * 1.3, 1)) - 60 * u
    f = f + tremble * 28 * np.sin(2 * np.pi * 13 * t)
    phase = 2 * np.pi * np.cumsum(f) / SR
    tone = np.sin(phase) + 0.10 * np.sin(2 * phase) + 0.05 * np.sin(3 * phase)
    breath = band(rng.standard_normal(len(t)), 600, 1100) * 0.12
    body = np.sin(np.pi * np.clip(u, 0, 1) ** 0.7) ** 0.8
    return (tone + breath) * body * (1 - 0.55 * tremble * (0.5 + 0.5 * np.sin(2 * np.pi * 13 * t)))


def night(seconds):
    """Crickets near and far, and a tawny owl twice: a long note, a pause, a short one, a long trembling one."""
    rng = np.random.default_rng(1250)
    out = np.zeros((int(seconds * SR), 2))
    for _ in range(7):
        far = rng.uniform(0.08, 0.5)
        song = cricket(rng, seconds, rng.uniform(4300, 4900), rng.uniform(2.4, 3.4))
        out += panned(sosfilt(butter(1, 3000 + 5000 * far, fs=SR, output="sos"), song) * far, rng.uniform(-0.9, 0.9))
    owl = np.zeros((len(out), 2))
    for at, pan, level in ((19.0, -0.5, 0.34), (61.0, 0.35, 0.2)):
        for start, note in ((0, hoot(rng, 0.9)), (3.4, hoot(rng, 0.22) * 0.6), (3.9, hoot(rng, 1.5, 1.0))):
            add(owl, panned(note, pan) * level, at + start)
    out = echoed(out, room(rng, 0.7, 4000), 0.25) + echoed(owl, room(rng, 1.8, 1500), 0.7)
    air = np.stack([band(rng.standard_normal(len(out)), 150, 900, 1) for _ in range(2)], axis=1)
    return out + 0.015 * air


def draught(rng, seconds):
    """A low breath through the rock: dark noise, slowly swelling, a hollow tone in it."""
    t = times(seconds)
    ears = []
    for ear in range(2):
        x = rng.standard_normal(len(t))
        swell = 0.6 + 0.25 * np.sin(2 * np.pi * t / 17 + ear * 0.4) + 0.15 * np.sin(2 * np.pi * t / 7.3 + 1 + ear)
        ears.append((band(x, 70, 260) + 0.5 * band(x, 170, 190, 1) + 0.12 * band(x, 300, 900, 1)) * swell)
    return np.stack(ears, axis=1)


def drip(rng):
    """A drop into a pool: a short bubble whose tone climbs."""
    t = times(0.09)
    f = rng.uniform(700, 1900)
    tone = np.sin(2 * np.pi * (f * t + f * rng.uniform(1.5, 4) * t ** 2)) * np.exp(-t / rng.uniform(0.012, 0.03))
    return tone * (1 - np.exp(-t / 0.0008))


def cave(seconds, drops=0.9):
    """Drops falling into water, near and far, in a stone room's echo, over the draught."""
    rng = np.random.default_rng(44)
    wet = np.zeros((int(seconds * SR), 2))
    spots = [(rng.uniform(3, 9), rng.uniform(-0.9, 0.9), rng.uniform(0.1, 0.9)) for _ in range(5)]
    for gap, pan, near in spots:
        at = rng.uniform(0, gap)
        while drops and at < seconds:
            add(wet, panned(drip(rng), pan) * near * rng.uniform(0.6, 1), at)
            at += gap * rng.uniform(0.75, 1.3)
    return echoed(wet, room(rng, 2.4, 2500), 1.1) * drops + 0.35 * draught(rng, seconds)


LOOPS = {
    "day_meadow": Loop("the open land by day: birds, a light wind", -32, 54,
                       [Part("laferte", 5, low=900), Part("ollo", 62, -14, low=200)]),
    "day_forest": Loop("the forest by day: birds all round, leaves", -29, 54,
                       [Part("waidach", 104, low=700), Part("chaffinch", 0, -11, low=1500),
                        Part("ollo", 62, -14, low=300)]),
    "night": Loop("the night: crickets, a tawny owl twice in the loop (synthesized)", -36, 86, synth=night),
    "wind": Loop("the wind on the heights", -28, 58, [Part("ollo", 62, low=90)]),
    "river": Loop("a river's murmur", -28, 50, [Part("gardabaer", 24, low=90)]),
    "lake": Loop("a lake's lapping", -29, 60, [Part("malar", 30, low=90)]),
    "bog": Loop("the bog's frogs", -31, 60, [Part("granotes", 78, low=700)]),
    "cave": Loop("a cave: drips, a low draught (synthesized)", -31, 48, synth=cave),
    "cave_dry": Loop("a dry cave: the draught alone (synthesized)", -34, 48, synth=lambda s: cave(s, 0)),
}


# --- made and checked ------------------------------------------------------------------------------------------------

def source(name):
    """The recording, downloaded once into a folder of its own."""
    s = SOURCES[name]
    folder = os.path.join(CACHE, name)
    path = os.path.join(folder, "download" + os.path.splitext(s.url)[1].lower())
    if not os.path.exists(path):
        os.makedirs(folder, exist_ok=True)
        print(f"  download {s.url}")
        subprocess.run(["curl", "-sSfL", "-A", AGENT, "--max-time", "900", "-o", path + ".part", s.url], check=True)
        os.replace(path + ".part", path)
    return path


def decode(path, start=0.0, seconds=None):
    cut = ["-ss", str(start)] + (["-t", str(seconds)] if seconds else [])
    raw = subprocess.run(["ffmpeg", "-v", "error", "-nostdin", *cut, "-i", path, "-vn", "-ac", "2", "-ar", str(SR),
                          "-f", "f32le", "-"], capture_output=True, check=True).stdout
    return np.frombuffer(raw, np.float32).reshape(-1, 2).astype(np.float64)


def loudness(path):
    """The integrated loudness (LUFS) and the true peak (dB) by ffmpeg's ebur128."""
    log = subprocess.run(["ffmpeg", "-hide_banner", "-nostdin", "-i", path, "-af", "ebur128=peak=true", "-f", "null",
                          "-"], capture_output=True, text=True, check=True).stderr
    end = log[log.rindex("Summary:"):]
    value = {key: float(end.split(key)[1].split()[0]) for key in ("I:", "Peak:")}
    return value["I:"], value["Peak:"]


def looped(x):
    """The end faded into the start (equal power), so the last sample runs on into the first."""
    n = int(XFADE * SR)
    turn = np.linspace(0, np.pi / 2, n)[:, None]
    return np.concatenate([x[-n:] * np.cos(turn) + x[:n] * np.sin(turn), x[n:-n]])


def write(x, path):
    ogg = ["-c:a", "libvorbis", "-q:a", QUALITY] if path.endswith(".ogg") else ["-c:a", "pcm_f32le"]
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-nostdin", "-f", "f32le", "-ar", str(SR), "-ac", "2", "-i", "-",
                    "-map_metadata", "-1", "-fflags", "+bitexact", "-flags:a", "+bitexact", *ogg, path],
                   input=x.astype(np.float32).tobytes(), check=True)


def make(name, path):
    loop = LOOPS[name]
    seconds = loop.seconds + XFADE
    x = np.zeros((int(seconds * SR), 2))
    for part in loop.parts:
        piece = decode(source(part.source), part.start, seconds)
        piece = sosfiltfilt(butter(2, part.low, btype="high", fs=SR, output="sos"), piece, axis=0)
        if len(piece) < len(x):  # shorter than the loop: its own end over its start, then round again
            piece = looped(piece)
            piece = np.tile(piece, (len(x) // len(piece) + 1, 1))
        x += piece[:len(x)] / np.sqrt((piece ** 2).mean()) * 10 ** (part.level / 20)
    if loop.synth:
        x += loop.synth(seconds)[:len(x)]
    x = looped(x)
    x *= 0.05 / np.sqrt((x ** 2).mean())
    even = os.path.join(CACHE, name + "-even.wav")
    os.makedirs(CACHE, exist_ok=True)
    write(x, even)
    x *= 10 ** ((loop.lufs - loudness(even)[0]) / 20)
    os.remove(even)
    over = np.abs(x).max() / CEILING
    write(CEILING * np.tanh(x / CEILING) if over > 0.7 else x, path)


def credit_lines():
    lines = ["# Nature sounds: credits", "",
             "The loops of the places, the hours and the caves (plan nature-ambience). Every recording is CC0 (public",
             "domain): no credit is needed, these are given anyway. Written by tools/audio/nature.py from its table; edit",
             "the table, not this. Changed here: a piece cut out, the low rumble cut, pieces mixed, the end crossfaded",
             "into the start, the loudness set. Synthesized: made by the script, no recording in it.", "",
             "| File | Recording | Author | Licence | Read on | Source | Note |", "|---|---|---|---|---|---|---|"]
    for name, loop in LOOPS.items():
        for part in loop.parts:
            s = SOURCES[part.source]
            lines.append(f"| `{name}.ogg` | {s.title} | {s.author} | CC0 | {s.read} | <{s.page}> | {s.note} |")
        if loop.synth:
            lines.append(f"| `{name}.ogg` | synthesized | - | our own | - | tools/audio/nature.py | {loop.what} |")
    return lines


def fetch(names):
    os.makedirs(OUT, exist_ok=True)
    for name in names:
        print(name)
        make(name, os.path.join(OUT, name + ".ogg"))
    with open(os.path.join(OUT, "CREDITS.md"), "w", encoding="utf-8") as f:
        f.write("\n".join(credit_lines()) + "\n")


def show(names):
    for name in names:
        print(f"{name:11} {LOOPS[name].what}")
        for part in LOOPS[name].parts:
            s = SOURCES[part.source]
            print(f"{'':11}   {s.title} ({s.author}): {s.note}")


def play(names):
    for name in names:
        print(f"\n{name}: {LOOPS[name].what}   [q: next, Ctrl+C: stop]")
        subprocess.run(["ffplay", "-hide_banner", "-loglevel", "error", "-nodisp", "-autoexit",
                        os.path.join(OUT, name + ".ogg")], check=False)


def rms_db(x):
    return 20 * np.log10(np.sqrt((x ** 2).mean()) + 1e-6)


def check(args):
    """jump: from the last sample to the first; step: the largest between two samples near them (a jump under it is no
    click); ends, start: the level of the half seconds that meet there; swing: the loudest second against the
    quietest."""
    total = 0
    print(f"{'loop':11} {'s':>4} {'LUFS':>6} {'peak':>6} {'jump':>7} {'step':>7} {'ends':>6} {'start':>6} {'swing':>6}"
          f" {'kB':>5}")
    for name in LOOPS:
        path = os.path.join(OUT, name + ".ogg")
        x = decode(path)
        lufs, peak = loudness(path)
        half = SR // 2
        step = max(np.abs(np.diff(x[:half], axis=0)).max(), np.abs(np.diff(x[-half:], axis=0)).max())
        seconds = [rms_db(x[i:i + SR]) for i in range(0, len(x) - SR + 1, SR)]
        size = os.path.getsize(path)
        total += size
        print(f"{name:11} {len(x) / SR:4.0f} {lufs:6.1f} {peak:6.1f} {np.abs(x[0] - x[-1]).max():7.4f} {step:7.4f} "
              f"{rms_db(x[-half:]):6.1f} {rms_db(x[:half]):6.1f} {max(seconds) - min(seconds):6.1f} {size / 1000:5.0f}")
    print(f"total {total / 1e6:.1f} MB")
    if args:
        spectrograms(args[0])


def spectrograms(out):
    """Each loop's spectrogram, its second half first: the seam lies in the middle, where a break would show."""
    from PIL import Image, ImageDraw
    rows = []
    for name in LOOPS:
        x = decode(os.path.join(OUT, name + ".ogg")).mean(axis=1)
        x = np.roll(x, len(x) // 2)
        z = np.abs(stft(x, SR, nperseg=1024, noverlap=512)[2])
        grey = np.uint8(np.clip((20 * np.log10(z + 1e-7)[::-1] + 120) / 80, 0, 1) * 255)
        image = Image.fromarray(grey).resize((1400, 150))
        draw = ImageDraw.Draw(image)
        draw.text((4, 2), f"{name}, 0 to {SR // 2000} kHz, {len(x) / SR:.0f} s, the seam in the middle", fill=255)
        rows += [np.asarray(image), np.full((3, 1400), 128, np.uint8)]
    Image.fromarray(np.vstack(rows)).save(out)


def main():
    command, args = (sys.argv[1], sys.argv[2:]) if len(sys.argv) > 1 else ("", [])
    commands = {"list": show, "play": play, "fetch": fetch}
    unknown = [a for a in args if a not in LOOPS]
    if command == "check":
        check(args)
    elif command in commands and not unknown:
        commands[command](args or list(LOOPS))
    else:
        raise SystemExit((f"no such loop: {' '.join(unknown)}\n" if unknown else "") + __doc__)


if __name__ == "__main__":
    main()
