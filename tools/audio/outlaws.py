"""Synthesize the voices of the bandits and the thieves (plan bandits-thieves) and of the devil worshippers (plan
saturn-signs): <model>_wake.wav (the first of them that sees the party: a bandit's "hey", a thief's whistle, the worshippers'
hum with no words, many throats and none in tune), _att and _die, played by src/game/fight.cpp.

    python3 tools/audio/outlaws.py [out_dir]      (default: media/sounds/monsters/people/)

Everything is generated (no samples): bog_dead.py's throat, a living man's. Helpers, levels and format:
tools/audio/actions.py.
"""

import os
import sys
import wave

import numpy as np

import actions as a
from bog_dead import shaped, throat

OUT = os.path.join(a.REPO, "media", "sounds", "monsters", "people")


def joined(first, second, cross=0.07):
    """One sound gliding into the next: a mouth that changes its vowel."""
    n = int(cross * a.SR)
    up = np.linspace(0, 1, n)
    return np.concatenate([first[:-n], first[-n:] * (1 - up) + second[:n] * up, second[n:]])


def bandit_wake():
    e = throat(0.3, 150, 215, [(540, 1.0), (1750, 0.7), (2500, 0.35)], 0.15)
    i = throat(0.4, 215, 150, [(330, 1.0), (2150, 0.6), (2800, 0.35)], 0.15)
    return shaped(joined(e, i), 0.03, 0.4, 0.09)


def bandit_att():
    x = shaped(throat(0.42, 165, 105, [(620, 1.0), (1100, 0.8), (2500, 0.3)], 0.35), 0.015, 0.14, 0.07)
    a.place(x, a.rustle(0.25, 700, 3500, 5), 0.12, 0.04)
    return x


def bandit_die():
    x = shaped(throat(1.3, 190, 70, [(640, 1.0), (1080, 0.7), (2400, 0.2)], 0.45), 0.02, 0.4, 0.25)
    a.place(x, a.thud(0.45, 60, 0.12), 0.85, 0.16)
    return x


def thief_wake():
    t = a.t_axis(0.62)
    f = np.interp(t, [0, 0.13, 0.2, 0.24, 0.45, 0.62], [1500, 2300, 2350, 1700, 2650, 2500])
    tone = np.sin(2 * np.pi * np.cumsum(f) / a.SR) + 0.1 * a.band(a.noise(0.62), 1800, 3200)[: len(t)]
    gap = 1 - np.exp(-(((t - 0.22) / 0.018) ** 2))  # two notes
    return shaped(tone * gap, 0.02, 0.45, 0.05)


def thief_att():
    x = shaped(throat(0.3, 230, 170, [(560, 1.0), (1500, 0.8), (3000, 0.5)], 0.2), 0.01, 0.07, 0.05)
    a.place(x, a.clink(2600, 0.03), 0.09, 0.03)
    return x


def thief_die():
    x = shaped(throat(1.0, 290, 120, [(680, 1.0), (1350, 0.7), (2800, 0.3)], 0.35), 0.015, 0.28, 0.2)
    a.place(x, a.thud(0.4, 75, 0.1), 0.65, 0.12)
    a.place(x, a.clink(2300, 0.06), 0.7, 0.05)
    return x


HUM = [(260, 1.0), (520, 0.25), (2400, 0.05)]  # a shut mouth: "mmm"


def worshipper_wake():
    """Their hum, a copy of their gods' (game-lore.md, The devil worshippers): voices a little out of tune with each other."""
    voices = [throat(1.6, f, f * 1.01, HUM, 0.1) for f in (108, 115, 161, 169, 227)]
    return shaped(sum(voices) / 3, 0.25, 1.1, 0.25)


def worshipper_att():
    x = shaped(throat(0.36, 150, 120, [(300, 1.0), (900, 0.5), (2400, 0.15)], 0.3), 0.01, 0.12, 0.07)
    a.place(x, a.rustle(0.22, 800, 3800, 5), 0.1, 0.035)
    return x


def worshipper_die():
    """The hum, breaking off."""
    x = sum(throat(1.2, f, f * 0.55, HUM, 0.4) for f in (120, 168))
    x = shaped(x / 2, 0.02, 0.35, 0.25)
    a.place(x, a.thud(0.45, 60, 0.12), 0.8, 0.16)
    return x


def main():
    out_dir = sys.argv[1] if len(sys.argv) > 1 else OUT
    os.makedirs(out_dir, exist_ok=True)
    for seed, make in enumerate((bandit_wake, bandit_att, bandit_die, thief_wake, thief_att, thief_die, worshipper_wake,
                                 worshipper_att, worshipper_die), 41):
        a.rng = np.random.default_rng(seed)
        x = a.finish(make(), -18)
        with wave.open(os.path.join(out_dir, make.__name__ + ".wav"), "wb") as w:
            w.setnchannels(1)
            w.setsampwidth(2)
            w.setframerate(a.SR)
            w.writeframes((x * 32767).astype("<i2").tobytes())
        print(f"{make.__name__}: {len(x) / a.SR:.2f} s, peak {a.db(np.max(np.abs(x))):.1f} dB, loudest {a.db(a.loudness(x)):.1f}")


if __name__ == "__main__":
    main()
