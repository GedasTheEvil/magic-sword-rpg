"""Synthesize the sounds of the party's own actions outside the fight (plan action-sounds): drinking, brewing and a
mix that explodes, a spell learned, a refusal, a cast that fizzles, an item taken up, put down and put on, the
spellbook opened.

    python3 tools/audio/actions.py [out_dir]      (default: media/sounds/, writes the files of SOUNDS)

Everything is generated (no samples), so this script is the source of the sounds; the helpers as
tools/audio/footsteps.py has them. Each sound has a seed of its own: changing one leaves the others as they are.
Levels: `level` is the loudest 50 ms above 300 Hz in dB, the peak held under PEAK. For comparison, measured the same
way: the fight's sounds about -17, the page turn -23, the footsteps -21 to -29. The game plays them
(src/game/action_sounds.cpp).
Output: 16-bit PCM mono 22050 Hz.
"""

import os
import sys
import wave

import numpy as np
from scipy.signal import butter, sosfilt

SR = 22050
PEAK = -2.0  # dB: no sample above it
REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
rng = np.random.default_rng(0)  # main seeds it anew for each sound


def t_axis(duration):
    return np.arange(int(round(duration * SR))) / SR


def band(x, lo, hi, order=2):
    return sosfilt(butter(order, [lo, hi], btype="band", fs=SR, output="sos"), x)


def lowpass(x, hi, order=2):
    return sosfilt(butter(order, hi, fs=SR, output="sos"), x)


def highpass(x, lo, order=2):
    return sosfilt(butter(order, lo, btype="high", fs=SR, output="sos"), x)


def env_ad(t, attack, decay):
    return (1 - np.exp(-t / attack)) * np.exp(-t / decay)


def hump(t, at, width):
    return np.exp(-(((t - at) / width) ** 2))


def noise(dur):
    return rng.standard_normal(int(round(dur * SR)))


def place(out, clip, at, gain=1.0):
    i = int(at * SR)
    n = min(len(clip), len(out) - i)
    if n > 0:
        out[i : i + n] += gain * clip[:n]


def sweep(dur, f0, f1, curve=1.0):
    """A sine gliding from f0 to f1 Hz."""
    t = t_axis(dur)
    f = f0 + (f1 - f0) * (t / dur) ** curve
    return np.sin(2 * np.pi * np.cumsum(f) / SR)


def bell(dur, partials, decay):
    """Partials (Hz, gain) ringing out, the high ones first."""
    t = t_axis(dur)
    out = np.zeros(len(t))
    for hz, gain in partials:
        out += gain * np.sin(2 * np.pi * hz * t) * env_ad(t, 0.0008, decay * (partials[0][0] / hz) ** 0.7)
    return out


def clink(hz, decay=0.07):
    """Glass on glass: a small vessel's uneven partials and the tick of the touch."""
    out = bell(0.4, [(hz, 1.0), (hz * 1.52, 0.6), (hz * 2.31, 0.45), (hz * 3.07, 0.2)], decay)
    place(out, band(noise(0.004), 3000, 9000) * np.linspace(1, 0, int(round(0.004 * SR))), 0, 0.25)
    return out


def bubble(f0, f1, dur):
    """A bubble let go: a short tone rising as it closes."""
    t = t_axis(dur)
    return sweep(dur, f0, f1, 1.6) * env_ad(t, 0.004, dur * 0.35)


def rustle(dur, lo, hi, folds):
    """Cloth or paper moved: noise under an uneven envelope of `folds` small swells."""
    t = t_axis(dur)
    env = 0.25 * np.sin(np.pi * t / dur) ** 0.7
    for _ in range(folds):
        env += rng.uniform(0.4, 1.0) * hump(t, rng.uniform(0.12, 0.85) * dur, rng.uniform(0.008, 0.03))
    return band(noise(dur), lo, hi) * env


def thud(dur, hz, decay):
    """Something soft or wooden set down: a low tone dropping, a dull knock over it."""
    t = t_axis(dur)
    return sweep(dur, hz * 1.25, hz, 0.5) * env_ad(t, 0.002, decay) + lowpass(noise(dur), hz * 5, 4) * env_ad(
        t, 0.001, decay * 0.5
    ) * 1.6


def potion_drink():
    """The cork out, three gulps, each a throat's knock and the bottle's glug after it."""
    out = np.zeros(int(1.0 * SR))
    pop = sweep(0.05, 420, 950) * env_ad(t_axis(0.05), 0.001, 0.012)
    place(out, pop + band(noise(0.05), 800, 4000) * env_ad(t_axis(0.05), 0.0005, 0.006) * 0.4, 0.0, 0.7)
    for at, pitch, gain in ((0.17, 1.0, 1.0), (0.41, 1.07, 0.95), (0.64, 0.94, 0.85)):
        place(out, thud(0.09, 150 * pitch, 0.025), at, 0.7 * gain)
        place(out, bubble(330 * pitch, 760 * pitch, 0.11), at + 0.03, gain)
        place(out, bubble(520 * pitch, 1050 * pitch, 0.07), at + 0.09, 0.45 * gain)
        t = t_axis(0.16)
        place(out, band(noise(0.16), 500, 2200) * np.sin(np.pi * t / 0.16) ** 2, at, 0.22 * gain)
    return out


def potion_brew():
    """Two clinks of the bottles, then the mixture bubbling up."""
    out = np.zeros(int(1.1 * SR))
    place(out, clink(2150), 0.0, 0.8)
    place(out, clink(2480), 0.13, 0.6)
    for i in range(13):
        f = rng.uniform(320, 620) * (1 + i * 0.05)
        place(out, bubble(f, f * rng.uniform(1.7, 2.3), rng.uniform(0.05, 0.1)), 0.26 + i * 0.053, rng.uniform(0.4, 0.8))
    t = t_axis(0.8)
    place(out, band(noise(0.8), 2500, 7000) * np.sin(np.pi * t / 0.8) ** 2, 0.25, 0.09)  # the fizz
    return out


def potion_explode():
    """A crack, a boom falling away, the bottle's shards coming down."""
    dur = 1.3
    t = t_axis(dur)
    out = band(noise(dur), 700, 8000) * env_ad(t, 0.0005, 0.035) * 1.2
    out += lowpass(noise(dur), 900, 2) * env_ad(t, 0.003, 0.16) * 3.0
    out += lowpass(noise(dur), 260, 2) * env_ad(t, 0.01, 0.35) * 4.0
    out += sweep(dur, 120, 38, 0.4) * env_ad(t, 0.003, 0.2) * 1.4
    out = np.tanh(out * 0.9)
    for _ in range(14):
        place(out, clink(rng.uniform(2600, 5200), 0.03), 0.12 + rng.uniform(0, 0.65), rng.uniform(0.03, 0.12))
    return out


def spell_learn():
    """A bright chime running up a major chord, its last note ringing, a shimmer over it."""
    out = np.zeros(int(1.5 * SR))
    for i, hz in enumerate((659.3, 830.6, 987.8, 1318.5)):
        note = bell(1.5, [(hz, 1.0), (hz * 2.0, 0.35), (hz * 2.76, 0.22), (hz * 5.4, 0.08)], 0.32 if i < 3 else 0.5)
        place(out, note, i * 0.085, 0.6 + 0.12 * i)
    t = t_axis(1.2)
    for hz in (2637.0, 3322.4, 3951.1):
        tremble = 1 + 0.5 * np.sin(2 * np.pi * rng.uniform(6, 9) * t + rng.uniform(0, 6))
        place(out, np.sin(2 * np.pi * hz * t) * tremble * env_ad(t, 0.12, 0.28), 0.25, 0.1)
    return out


def refused():
    """No: two dull knocks, the second lower."""
    out = np.zeros(int(0.36 * SR))
    place(out, thud(0.16, 210, 0.04), 0.0, 1.0)
    place(out, thud(0.2, 150, 0.055), 0.13, 1.0)
    return lowpass(out, 1100)


def spell_fizzle():
    """A cast that comes to nothing: a hum that sags, sputtering out."""
    dur = 0.55
    t = t_axis(dur)
    hum = (sweep(dur, 520, 170, 0.7) + 0.5 * sweep(dur, 786, 251, 0.7)) * env_ad(t, 0.02, 0.13)
    sputter = np.zeros(len(t))
    for i in range(9):
        puff = band(noise(0.03), 1200, 6000) * env_ad(t_axis(0.03), 0.001, 0.008)
        place(sputter, puff, 0.05 + 0.45 * (i / 9) ** 1.3 + rng.uniform(0, 0.015), 1.0 - i / 11)
    return hum * 0.7 + sputter * 0.8


def item_pick_up():
    """A light rustle, quickening."""
    t = t_axis(0.18)
    return rustle(0.18, 900, 5500, 2) * (0.4 + t / 0.18)


def item_put_down():
    """A small thing laid on cloth."""
    out = np.zeros(int(0.22 * SR))
    place(out, thud(0.2, 170, 0.03), 0.01, 1.0)
    place(out, rustle(0.14, 700, 3800, 2), 0.02, 0.5)
    return out


def equip_cloth():
    """Cloth or leather drawn on, tugged straight at the end."""
    out = rustle(0.42, 500, 4200, 5)
    place(out, thud(0.12, 160, 0.02), 0.3, 0.5)
    return out


def equip_metal():
    """Iron settling: a dull knock, two rings of plate, a buckle's tick."""
    out = np.zeros(int(0.55 * SR))
    place(out, thud(0.15, 190, 0.03), 0.0, 0.7)
    place(out, bell(0.5, [(640, 0.7), (1370, 0.9), (2290, 0.6), (3470, 0.45), (5150, 0.25)], 0.12), 0.005, 0.6)
    place(out, bell(0.35, [(910, 0.6), (1930, 0.8), (3110, 0.5), (4620, 0.3)], 0.07), 0.12, 0.5)
    place(out, band(noise(0.02), 2500, 8000) * env_ad(t_axis(0.02), 0.0005, 0.004), 0.24, 0.4)
    return out


def spellbook_open():
    """The cover's creak and turn, its boards on the table, a few leaves falling open."""
    out = np.zeros(int(0.75 * SR))
    creak = np.zeros(int(0.16 * SR))
    for i in range(14):  # the binding: small ticks, closer and closer
        tick = band(noise(0.008), 500, 2600) * env_ad(t_axis(0.008), 0.0004, 0.002)
        place(creak, tick, 0.15 * (i / 14) ** 0.7, 0.5 + 0.03 * i)
    place(out, creak, 0.0, 0.8)
    place(out, thud(0.2, 120, 0.04), 0.2, 1.0)
    place(out, rustle(0.42, 1200, 7000, 5), 0.24, 0.7)
    return out


# file: (its maker, seed, level)
SOUNDS = {
    "items/alchemy/potion_drink.wav": (potion_drink, 101, -17.0),
    "items/alchemy/potion_brew.wav": (potion_brew, 102, -18.0),
    "items/alchemy/potion_explode.wav": (potion_explode, 103, -13.2),
    "items/magic/spell_learn.wav": (spell_learn, 104, -17.0),
    "items/magic/spell_fizzle.wav": (spell_fizzle, 105, -19.0),
    "items/misc/item_pick_up.wav": (item_pick_up, 106, -24.0),
    "items/misc/item_put_down.wav": (item_put_down, 107, -22.0),
    "items/armour/equip_cloth.wav": (equip_cloth, 108, -21.0),
    "items/armour/equip_metal.wav": (equip_metal, 109, -19.0),
    "ui/refused.wav": (refused, 110, -20.0),
    "ui/spellbook_open.wav": (spellbook_open, 111, -21.0),
}


def loudness(x):
    """The loudest 50 ms above 300 Hz: what small speakers play too."""
    a = highpass(x, 300)
    n = int(0.05 * SR)
    return max(np.sqrt(np.mean(a[i : i + n] ** 2)) for i in range(0, max(1, len(a) - n), n // 2))


def finish(x, level, fade=0.03):
    """No rumble under 35 Hz, silent at both ends, at its level unless its peak would pass PEAK."""
    x = highpass(x, 35)
    x[:20] *= np.linspace(0, 1, 20)
    n = int(fade * SR)
    x[-n:] *= np.linspace(1, 0, n)
    return x * min(10 ** (level / 20) / loudness(x), 10 ** (PEAK / 20) / np.max(np.abs(x)))


def db(v):
    return 20 * np.log10(v)


def main():
    global rng
    out_dir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(REPO, "media", "sounds")
    for name, (make, seed, level) in SOUNDS.items():
        rng = np.random.default_rng(seed)
        x = finish(make(), level)
        path = os.path.join(out_dir, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with wave.open(path, "wb") as w:
            w.setnchannels(1)
            w.setsampwidth(2)
            w.setframerate(SR)
            w.writeframes((x * 32767).astype("<i2").tobytes())
        print(f"wrote {path} ({len(x) / SR:.2f} s, peak {db(np.max(np.abs(x))):.1f} dB, loudest {db(loudness(x)):.1f})")


if __name__ == "__main__":
    main()
