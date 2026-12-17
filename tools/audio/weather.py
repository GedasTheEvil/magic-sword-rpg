"""Synthesize the weather's sounds (plan rain): a seamless loop of steady rain.

    python3 tools/audio/weather.py [out_dir]      (default: media/sounds/, writes weather/rain.wav)

Everything is generated (no samples), so this script is the source of the sound; the helpers as
tools/audio/footsteps.py has them. The game loops it on the ambience channel while rain falls outdoors, its level by
how much falls (src/game/exploration.cpp).
Output: 16-bit PCM stereo 22050 Hz, LOOP seconds, its end crossfaded into its start.
"""

import os
import sys
import wave

import numpy as np
from scipy.signal import butter, sosfilt

SR = 22050
LOOP = 10.0  # seconds
FADE = 1.0  # the crossfade of the end into the start
REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
rng = np.random.default_rng(73)  # fixed seed: the same file on every run


def t_axis(duration):
    return np.arange(int(round(duration * SR))) / SR


def band(x, lo, hi, order=2):
    return sosfilt(butter(order, [lo, hi], btype="band", fs=SR, output="sos"), x)


def lowpass(x, hi, order=2):
    return sosfilt(butter(order, hi, fs=SR, output="sos"), x)


def env_ad(t, attack, decay):
    return (1 - np.exp(-t / attack)) * np.exp(-t / decay)


def noise(dur):
    return rng.standard_normal(int(round(dur * SR)))


def place(out, clip, at, gain=1.0):
    i = int(at * SR)
    n = min(len(clip), len(out) - i)
    if n > 0:
        out[i : i + n] += gain * clip[:n]


def channel(dur):
    """One ear's rain: the hiss of the far drops, a low rumble, the near drops ticking, a few plinks in puddles."""
    t = t_axis(dur)
    hiss = band(noise(dur), 1500, 9000) * 0.5 + band(noise(dur), 400, 1500) * 0.35
    rumble = lowpass(noise(dur), 250, 2) * 0.8
    # A slow swell that repeats within the loop (5 s and LOOP / 3), so the loop's seam does not break it.
    swell = 1 + 0.12 * np.sin(2 * np.pi * t / 5.0) + 0.06 * np.sin(2 * np.pi * t * 3 / LOOP + 1.3)
    drops = np.zeros(len(t))
    for _ in range(int(260 * dur)):
        d = rng.uniform(0.002, 0.006)
        tick = band(noise(0.012), 2000, 7000) * env_ad(t_axis(0.012), 0.0003, d)
        place(drops, tick, rng.uniform(0, dur), rng.uniform(0.1, 1.0) ** 2)
    plinks = np.zeros(len(t))
    for _ in range(int(5 * dur)):
        f = rng.uniform(1000, 2800)
        pt = t_axis(0.05)
        plink = np.sin(2 * np.pi * (f + 2500 * pt) * pt) * env_ad(pt, 0.001, 0.012)
        place(plinks, plink, rng.uniform(0, dur), rng.uniform(0.1, 0.35))
    return (hiss + rumble) * swell + drops * 0.9 + plinks * 0.6


def looped(x):
    """LOOP seconds of x, its tail past LOOP crossfaded (equal power) into its start: seamless when repeated."""
    n, f = int(LOOP * SR), int(FADE * SR)
    out = x[:n].copy()
    ramp = np.linspace(0, np.pi / 2, f)
    out[:f] = x[:f] * np.sin(ramp) + x[n : n + f] * np.cos(ramp)
    return out


def rain():
    left, right = (looped(channel(LOOP + FADE)) for _ in range(2))
    both = np.stack([left, right], axis=1)
    return both / np.max(np.abs(both)) * 10 ** (-14 / 20)


def main():
    out_dir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(REPO, "media", "sounds")
    pcm = (rain() * 32767).astype("<i2")
    path = os.path.join(out_dir, "weather", "rain.wav")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with wave.open(path, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(pcm.tobytes())
    print("wrote {} ({:.2f} s)".format(path, len(pcm) / SR))


if __name__ == "__main__":
    main()
