"""Synthesize the voices of the nykštukai (plan nykstukai): the blow and the death (monsters.tsv's model: nykstukas_att.wav,
nykstukas_die.wav, played by src/game/fight.cpp).

    python3 tools/audio/nykstukai.py [out_dir]      (default: media/sounds/monsters/people/)

Everything is generated (no samples): bog_dead.py's throat, smaller and dry: a short gruff bark with an iron clink; a
cry that sinks, and what he carried rattling down. Helpers, levels and format: tools/audio/actions.py.
"""

import os
import sys
import wave

import numpy as np

import actions as a
from bog_dead import shaped, throat

OUT = os.path.join(a.REPO, "media", "sounds", "monsters", "people")


def att():
    x = shaped(throat(0.5, 175, 118, [(560, 1.0), (1150, 0.8), (2700, 0.3)], 0.3), 0.02, 0.14, 0.09)
    a.place(x, a.clink(1900, 0.05), 0.24, 0.05)
    return x


def die():
    x = shaped(throat(1.3, 210, 82, [(600, 1.0), (1050, 0.7), (2500, 0.2)], 0.45), 0.02, 0.4, 0.25)
    a.place(x, a.thud(0.4, 75, 0.1), 0.8, 0.14)
    for k, hz in enumerate((1500, 2100, 1300)):
        a.place(x, a.clink(hz, 0.06), 0.82 + 0.09 * k, 0.05)
    return x


def main():
    out_dir = sys.argv[1] if len(sys.argv) > 1 else OUT
    os.makedirs(out_dir, exist_ok=True)
    for name, make, seed, level in (("nykstukas_att", att, 21, -18), ("nykstukas_die", die, 22, -18)):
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
