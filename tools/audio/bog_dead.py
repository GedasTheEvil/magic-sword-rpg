"""Synthesize the voices of the bog's dead (plan bog-dead): the blow and the death of the drowned man, the bog walker
and the ghost (monsters.tsv's models: <model>_att.wav, <model>_die.wav, played by src/game/fight.cpp).

    python3 tools/audio/bog_dead.py [out_dir]      (default: media/sounds/monsters/undead/)

Everything is generated (no samples): a hoarse throat (pulses with an uneven pitch through a mouth's resonances) with
water in it (bubbles); the ghost's a breath and a thin gliding tone. Helpers, levels and format: tools/audio/actions.py.
"""

import os
import sys
import wave

import numpy as np

import actions as a

OUT = os.path.join(a.REPO, "media", "sounds", "monsters", "undead")


def throat(dur, f0, f1, mouth, rough=0.5):
    """A groan gliding from f0 to f1 Hz, its mouth's resonances `mouth` (Hz, gain); `rough`: how torn it is."""
    t = a.t_axis(dur)
    wander = a.lowpass(a.noise(dur), 9) * 14
    f = (f0 + (f1 - f0) * t / dur) * (1 + 0.06 * np.clip(wander, -2, 2))
    phase = np.cumsum(f) / a.SR
    pulse = (1 - (phase % 1.0)) ** 5 - 0.17
    flutter = 1 - rough * (0.5 + 0.5 * np.sin(2 * np.pi * np.cumsum(27 + 9 * np.sin(5 * t)) / a.SR))
    source = pulse * flutter + 0.12 * a.noise(dur)
    return sum(g * a.band(source, hz * 0.86, hz * 1.16) for hz, g in mouth)


def gurgle(dur, count, low=170, high=520):
    out = np.zeros(int(round(dur * a.SR)))
    for _ in range(count):
        f = a.rng.uniform(low, high)
        a.place(out, a.bubble(f, f * a.rng.uniform(1.3, 2.0), a.rng.uniform(0.05, 0.11)), a.rng.uniform(0, dur * 0.85),
                a.rng.uniform(0.3, 1.0))
    return out


def shaped(x, attack, hold, fall):
    t = np.arange(len(x)) / a.SR
    return x * np.clip(t / attack, 0, 1) * np.exp(-np.maximum(t - hold, 0) / fall)


def drowned_att():
    x = throat(0.85, 92, 74, [(420, 1.0), (850, 0.7), (2300, 0.25)])
    return shaped(x + 0.05 * gurgle(0.85, 9), 0.05, 0.35, 0.14)


def drowned_die():
    x = throat(1.6, 88, 48, [(380, 1.0), (760, 0.6), (2100, 0.15)], 0.7)
    return shaped(x + 0.09 * gurgle(1.6, 26), 0.05, 0.6, 0.35)


def walker_att():
    x = throat(1.0, 62, 48, [(290, 1.0), (620, 0.8), (1700, 0.3)], 0.65)
    out = shaped(x + 0.05 * gurgle(1.0, 8, 110, 300), 0.06, 0.45, 0.16)
    a.place(out, a.rustle(0.5, 900, 5000, 6), 0.25, 0.05)
    return out


def walker_die():
    x = throat(1.8, 58, 30, [(260, 1.0), (560, 0.6), (1500, 0.2)], 0.8)
    out = shaped(x + 0.09 * gurgle(1.8, 24, 90, 280), 0.05, 0.7, 0.4)
    a.place(out, a.thud(0.5, 55, 0.12), 1.05, 0.12)
    return out


def wail(dur, notes, breath):
    """A thin voice gliding through `notes` (Hz, evenly apart) over a breath."""
    t = a.t_axis(dur)
    f = np.interp(t / dur, np.linspace(0, 1, len(notes)), notes) * (1 + 0.012 * np.sin(2 * np.pi * 5.3 * t))
    p = 2 * np.pi * np.cumsum(f) / a.SR
    tone = np.sin(p) + 0.35 * np.sin(2.01 * p) + 0.18 * np.sin(2.98 * p)
    return tone * 0.25 + breath * a.band(a.noise(dur), 700, 3200)


def ghost_att():
    return shaped(wail(0.95, [520, 760, 690, 430], 0.35), 0.08, 0.4, 0.17)


def ghost_die():
    return shaped(wail(1.9, [640, 720, 480, 300, 210], 0.3), 0.06, 0.6, 0.5)


SOUNDS = {
    "drowned_att": (drowned_att, 11, -18), "drowned_die": (drowned_die, 12, -18),
    "bog_walker_att": (walker_att, 13, -17), "bog_walker_die": (walker_die, 14, -17),
    "bog_ghost_att": (ghost_att, 15, -20), "bog_ghost_die": (ghost_die, 16, -20),
}


def main():
    out_dir = sys.argv[1] if len(sys.argv) > 1 else OUT
    os.makedirs(out_dir, exist_ok=True)
    for name, (make, seed, level) in SOUNDS.items():
        a.rng = np.random.default_rng(seed)
        x = a.finish(make(), level)
        with wave.open(os.path.join(out_dir, name + ".wav"), "wb") as w:
            w.setnchannels(1)
            w.setsampwidth(2)
            w.setframerate(a.SR)
            w.writeframes((x * 32767).astype("<i2").tobytes())
        print(f"{name}: {len(x) / a.SR:.2f} s, peak {a.db(np.max(np.abs(x))):.1f} dB, loudest {a.db(a.loudness(x)):.1f}")


if __name__ == "__main__":
    main()
