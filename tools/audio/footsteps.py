"""Synthesize the party's footsteps (plan first-person-movement): one step per surface kind, two of each (the left
and the right foot, played in turn), and a wading step for shallow water.

    python3 tools/audio/footsteps.py [out_dir]      (default: media/sounds/, writes steps/<kind>_<1|2>.wav for
                                                     grass, dirt, sand, road, rock, water, field, forest, moss)

Everything is generated (no samples), so this script is the source of the sounds; the helpers are dungeon-crawl's
(tools/audio/mechanism_sounds.py there). A surface kind without a step of its own (lakebed: under water, the wading
step) is mapped in the game (src/game/main.cpp, stepFile).
Output: 16-bit PCM mono 22050 Hz.
"""

import os
import sys
import wave

import numpy as np
from scipy.signal import butter, sosfilt

SR = 22050
REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
rng = np.random.default_rng(41)  # fixed seed: the same files on every run


def t_axis(duration):
    return np.arange(int(duration * SR)) / SR


def band(x, lo, hi, order=2):
    return sosfilt(butter(order, [lo, hi], btype="band", fs=SR, output="sos"), x)


def lowpass(x, hi, order=2):
    return sosfilt(butter(order, hi, fs=SR, output="sos"), x)


def env_ad(t, attack, decay):
    return (1 - np.exp(-t / attack)) * np.exp(-t / decay)


def place(out, clip, at, gain=1.0):
    i = int(at * SR)
    n = min(len(clip), len(out) - i)
    out[i : i + n] += gain * clip[:n]


def normalize(x, db=-3.0, fade=0.02):
    n = int(fade * SR)
    x = x.copy()
    x[-n:] *= np.linspace(1, 0, n)
    return x / np.max(np.abs(x)) * 10 ** (db / 20)


def noise(dur):
    return rng.standard_normal(int(dur * SR))


def ticks(dur, count, lo, hi, spread):
    """Small bright clicks scattered over the first `spread` seconds: grit, twigs, grains."""
    out = np.zeros(int(dur * SR))
    for _ in range(count):
        g = band(noise(0.006), lo, hi) * env_ad(t_axis(0.006), 0.0003, 0.0015)
        place(out, g, rng.uniform(0, spread), rng.uniform(0.2, 1.0))
    return out


def heel_toe(dur, thump_hz, body_lo, body_hi, decay, gap):
    """A boot coming down: a low heel thump, a band of body, the toe a little later and softer."""
    t = t_axis(dur)
    out = np.zeros(len(t))
    for at, gain in ((0.0, 1.0), (gap, 0.6)):
        thump = lowpass(noise(dur), thump_hz, 4) * env_ad(t, 0.002, decay) * 3
        body = band(noise(dur), body_lo, body_hi) * env_ad(t, 0.002, decay * 0.7)
        place(out, thump + body, at, gain)
    return out


def grass():
    """A soft thud into turf, blades brushing."""
    dur = 0.3
    t = t_axis(dur)
    brush = band(noise(dur), 2500, 7000) * env_ad(t, 0.01, 0.06) * 0.5
    return normalize(heel_toe(dur, 180, 300, 1500, 0.03, 0.05) * 0.6 + brush, -12)


def dirt():
    """A dull packed-earth thud with a little grit."""
    dur = 0.25
    return normalize(heel_toe(dur, 220, 400, 2000, 0.025, 0.045) + 0.3 * ticks(dur, 8, 2000, 6000, 0.08), -11)


def sand():
    """A dry crunch that slides (dungeon-crawl's sand step, shorter)."""
    dur = 0.28
    t = t_axis(dur)
    crunch = band(noise(dur), 600, 5000) * env_ad(t, 0.008, 0.05)
    slide = band(noise(dur), 1500, 6000) * env_ad(t, 0.03, 0.08) * 0.4
    return normalize(crunch + slide + 0.4 * ticks(dur, 14, 2500, 8000, 0.15), -13)


def road():
    """Boots on cobbles: a firm knock, grit between the stones."""
    dur = 0.22
    return normalize(heel_toe(dur, 300, 700, 3000, 0.015, 0.04) + 0.25 * ticks(dur, 6, 3000, 8000, 0.06), -10)


def rock():
    """Boots on stone: a hard short knock with a ring of the hall."""
    dur = 0.3
    t = t_axis(dur)
    knock = heel_toe(dur, 350, 900, 4000, 0.012, 0.035)
    tail = band(noise(dur), 600, 2500) * env_ad(t, 0.01, 0.09) * 0.15
    return normalize(knock + tail, -10)


def water():
    """A wading step: a slosh as the leg pushes through, a few droplets."""
    dur = 0.45
    t = t_axis(dur)
    slosh = band(noise(dur), 250, 2200) * env_ad(t, 0.03, 0.12)
    gurgle = lowpass(noise(dur), 400, 4) * env_ad(t, 0.02, 0.08) * 2
    drops = np.zeros(len(t))
    for _ in range(5):
        f = rng.uniform(900, 2200)
        dt = t_axis(0.04)
        drop = np.sin(2 * np.pi * (f + 3000 * dt) * dt) * env_ad(dt, 0.001, 0.01)
        place(drops, drop, rng.uniform(0.08, 0.3), rng.uniform(0.1, 0.3))
    return normalize(slosh + gurgle + drops, -10)


def field():
    """Ploughed earth (plan village-map): a soft sinking thud, clods crumbling off the boot."""
    dur = 0.3
    t = t_axis(dur)
    crumble = band(noise(dur), 800, 3500) * env_ad(t, 0.015, 0.07) * 0.35
    return normalize(heel_toe(dur, 160, 300, 1400, 0.035, 0.05) + crumble + 0.35 * ticks(dur, 10, 1500, 4500, 0.12),
                     -12)


def forest():
    """The forest floor (plan village-map): needles and dry leaves rustling, now and then a twig snapping."""
    dur = 0.32
    t = t_axis(dur)
    rustle = band(noise(dur), 2000, 8000) * env_ad(t, 0.012, 0.07) * 0.5
    twig = 0.6 * ticks(dur, 4, 1200, 3500, 0.05)
    return normalize(heel_toe(dur, 170, 300, 1500, 0.03, 0.05) * 0.5 + rustle + twig + 0.4 * ticks(dur, 18, 3000, 9000,
                                                                                                     0.14), -12)


def moss():
    """Bog moss (plan village-map): a soft squelch, water pressed out of it."""
    dur = 0.4
    t = t_axis(dur)
    squish = band(noise(dur), 300, 1800) * env_ad(t, 0.02, 0.08)
    suck = lowpass(noise(dur), 300, 4) * env_ad(t, 0.04, 0.1) * 1.5
    return normalize(heel_toe(dur, 140, 250, 1000, 0.04, 0.06) * 0.4 + squish + suck, -12)


SOUNDS = {"grass": grass, "dirt": dirt, "sand": sand, "road": road, "rock": rock, "water": water, "field": field,
          "forest": forest, "moss": moss}


def main():
    out_dir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(REPO, "media", "sounds")
    for name, fn in SOUNDS.items():
        for foot in (1, 2):
            pcm = (fn() * 32767).astype("<i2")
            path = os.path.join(out_dir, "steps", "{}_{}.wav".format(name, foot))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with wave.open(path, "wb") as w:
                w.setnchannels(1)
                w.setsampwidth(2)
                w.setframerate(SR)
                w.writeframes(pcm.tobytes())
            print("wrote {} ({:.2f} s)".format(path, len(pcm) / SR))


if __name__ == "__main__":
    main()
