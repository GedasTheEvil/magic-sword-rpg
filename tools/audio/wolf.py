"""Synthesize the wolf's voices (plan wolves): the snarl of its bite, its death's whine and the howl of a pack that
notices the party (monsters.tsv's model wolf: wolf_att.wav, wolf_die.wav, wolf_wake.wav, played by src/game/fight.cpp).

    python3 tools/audio/wolf.py [out_dir]      (default: media/sounds/monsters/animals/)

Everything is generated (no samples). Helpers, levels and format: tools/audio/actions.py.
"""

import os
import sys
import wave

import numpy as np

import actions as a

OUT = os.path.join(a.REPO, "media", "sounds", "monsters", "animals")


def voiced(f, partials, rough=0.0, breath=0.03):
    """A voice along the pitch curve f (Hz a sample), its overtones' gains; `rough`: how torn it is (a growl)."""
    dur = len(f) / a.SR
    t = a.t_axis(dur)[: len(f)]
    phase = 2 * np.pi * np.cumsum(f) / a.SR
    x = sum(g * np.sin((k + 1) * phase) for k, g in enumerate(partials))
    if rough:
        x = x * (1 - rough * (0.5 + 0.5 * np.sin(2 * np.pi * np.cumsum(31 + 8 * np.sin(7 * t)) / a.SR)))
    return x + breath * a.noise(dur)[: len(f)]


def mouth(x, resonances):
    return sum(g * a.band(x, hz * 0.8, hz * 1.25) for hz, g in resonances)


def curve(dur, points):
    """A smooth pitch curve through (second, Hz)."""
    t = a.t_axis(dur)
    at, hz = zip(*points)
    n = int(0.06 * a.SR) | 1
    raw = np.interp(t, at, hz)
    return np.convolve(np.pad(raw, n // 2, mode="edge"), np.hanning(n) / np.hanning(n).sum(), "valid")[: len(t)]


def shaped(x, attack, hold, fall):
    t = np.arange(len(x)) / a.SR
    return x * np.clip(t / attack, 0, 1) * np.exp(-np.maximum(t - hold, 0) / fall)


def att():
    f = curve(0.6, [(0, 95), (0.12, 150), (0.3, 125), (0.6, 80)])
    x = voiced(f, [1, 0.8, 0.7, 0.6, 0.5, 0.4, 0.3, 0.25, 0.2, 0.15], 0.75, 0.25)
    out = shaped(mouth(x, [(420, 1.0), (980, 0.9), (2300, 0.5)]), 0.03, 0.2, 0.11)
    a.place(out, a.clink(1900, 0.012), 0.27, 0.12)  # the teeth
    return out


def die():
    f = curve(1.0, [(0, 520), (0.1, 760), (0.35, 600), (0.6, 430), (1.0, 260)])
    x = voiced(f, [1, 0.5, 0.25, 0.12], 0.25, 0.08)
    return shaped(mouth(x, [(620, 1.0), (1400, 0.6)]), 0.02, 0.35, 0.2)


def howl_line(dur, start, top, end, cracked):
    wobble = 1 + 0.006 * np.sin(2 * np.pi * 5.2 * a.t_axis(dur))
    f = curve(dur, [(0, start), (0.35, top * 0.96), (0.7, top), (cracked, top * 1.02), (cracked + 0.12, top * 0.93),
                    (dur, end)]) * wobble
    x = voiced(f, [1, 0.32, 0.16, 0.06], 0, 0.02)
    return shaped(mouth(x, [(430, 1.0), (820, 0.7), (1500, 0.25)]), 0.18, dur * 0.72, dur * 0.12)


def wake():
    out = np.zeros(int(3.6 * a.SR))
    a.place(out, howl_line(2.4, 260, 440, 300, 1.5), 0, 1.0)
    a.place(out, howl_line(2.2, 300, 545, 350, 1.2), 0.8, 0.5)  # another answers
    # The forest gives it back.
    for delay, gain in ((0.19, 0.25), (0.37, 0.16), (0.61, 0.09)):
        n = int(delay * a.SR)
        out[n:] += gain * a.lowpass(out, 1200)[: len(out) - n]
    return out


SOUNDS = {"wolf_att": (att, 21, -17), "wolf_die": (die, 22, -18), "wolf_wake": (wake, 23, -20)}


def main():
    out_dir = sys.argv[1] if len(sys.argv) > 1 else OUT
    os.makedirs(out_dir, exist_ok=True)
    for name, (make, seed, level) in SOUNDS.items():
        a.rng = np.random.default_rng(seed)
        x = a.finish(make(), level, 0.06)
        with wave.open(os.path.join(out_dir, name + ".wav"), "wb") as w:
            w.setnchannels(1)
            w.setsampwidth(2)
            w.setframerate(a.SR)
            w.writeframes((x * 32767).astype("<i2").tobytes())
        print(f"{name}: {len(x) / a.SR:.2f} s, peak {a.db(np.max(np.abs(x))):.1f} dB, loudest {a.db(a.loudness(x)):.1f}")


if __name__ == "__main__":
    main()
