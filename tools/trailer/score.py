"""Original 120 BPM score and mechanical foley for the Reliquary trailer."""

import math
from pathlib import Path
import wave

import numpy as np


RATE = 48_000
DURATION = 32
TAU = 2 * math.pi
BEAT = 0.5


def seconds(length):
    return np.arange(round(length * RATE)) / RATE


def hz(note):
    return 440 * 2 ** ((note - 69) / 12)


def noise_band(length, low, high, rng):
    count = round(length * RATE)
    frequencies = np.fft.rfftfreq(count, 1 / RATE)
    spectrum = np.fft.rfft(rng.standard_normal(count))
    shape = np.exp(-((frequencies / high) ** 2))
    shape *= 1 - np.exp(-((frequencies / low) ** 2))
    signal = np.fft.irfft(spectrum * shape, n=count)
    return signal / max(np.sqrt(np.mean(signal**2)), 1e-6)


def attack_release(times, attack, release):
    return np.minimum(times / attack, 1) * np.minimum((times[-1] - times) / release, 1)


def render_score(output_path):
    """Write a deterministic, sample-free 32-second stereo PCM soundtrack."""
    mix = np.zeros((RATE * DURATION, 2))
    rng = np.random.default_rng(62317)

    def place(start, signal, level=1.0, pan=0.0):
        at = round(start * RATE)
        count = min(len(signal), len(mix) - at)
        if count <= 0:
            return
        angle = (pan + 1) * math.pi / 4
        signal = signal[:count] * level
        mix[at:at + count, 0] += signal * math.cos(angle)
        mix[at:at + count, 1] += signal * math.sin(angle)

    def reflections(start, signal, level, pan):
        place(start, signal, level, pan)
        for delay, gain, side in ((0.047, 0.14, -0.6), (0.116, 0.12, 0.7),
                                  (0.25, 0.13, -0.8), (0.375, 0.09, 0.8),
                                  (0.626, 0.055, -0.5), (0.891, 0.03, 0.55)):
            place(start + delay, signal, level * gain, side)

    def pluck(start, note, length, level, pan=0):
        t = seconds(length)
        phase = TAU * hz(note) * t
        strike = 2.4 * np.exp(-10 * t) * np.sin(phase * 2.002)
        tone = np.sin(phase + strike) + 0.18 * np.sin(phase * 2.003 + 0.4)
        envelope = np.exp(-3.8 * t / length) * attack_release(t, 0.005, 0.09)
        reflections(start, tone * envelope, level, pan)

    def pad(start, length, notes, level):
        t = seconds(length)
        envelope = np.sin(0.5 * math.pi * attack_release(t, 0.7, 0.85)) ** 2
        for index, note in enumerate(notes):
            pan = (-0.57, 0.35, -0.24, 0.65)[index % 4]
            phase = TAU * hz(note) * t + rng.uniform(0, TAU)
            flutter = 0.23 * np.sin(TAU * 0.42 * t + index)
            for drift, side in ((0.9988, pan), (1.0013, -pan)):
                p = phase * drift + flutter
                tone = np.sin(p) + 0.25 * np.sin(2 * p) + 0.13 * np.sin(3 * p + 0.5)
                place(start, tone * envelope, level, side)

    def bass(start, note, length, level):
        t = seconds(length)
        phase = TAU * hz(note) * t
        harmonics = np.sin(phase) + 0.38 * np.sin(2 * phase) + 0.16 * np.sin(3 * phase)
        envelope = np.exp(-1.35 * t / length) * attack_release(t, 0.014, 0.08)
        place(start, harmonics * envelope, level)

    def kick(start, level):
        t = seconds(0.4)
        phase = TAU * (46 * t + 3.5 * (1 - np.exp(-37 * t)))
        sound = np.sin(phase) * np.exp(-12 * t) * attack_release(t, 0.003, 0.04)
        place(start, sound, level)

    def shutter(start, level, pan):
        for delay, pitch, gain in ((0, 1360, 1), (0.033, 910, 0.64), (0.083, 610, 0.38)):
            t = seconds(0.115)
            spring = np.sin(TAU * pitch * t + 1.4 * np.sin(TAU * 217 * t))
            click = noise_band(0.115, 450, 5300, rng) * 0.6 + spring * 0.4
            envelope = np.exp(-t * 77) * attack_release(t, 0.0007, 0.009)
            place(start + delay, click * envelope, level * gain, pan)

    def sweep(end, length, level):
        t = seconds(length)
        ascent = (t / length) ** 2.8
        air = noise_band(length, 220, 2400, rng)
        air += 0.38 * ascent * noise_band(length, 1900, 6900, rng)
        place(end - length, air * ascent * attack_release(t, 0.02, 0.042), level, -0.16)

    # The opening shutter hands its rhythm to a tuned glass motif.
    shutter(0.026, 0.46, -0.18)
    kick(0.048, 0.64)
    bass(0.055, 38, 1.45, 0.39)
    for at, note in ((0.19, 74), (0.56, 69), (1.04, 76), (2.52, 74), (3.26, 69)):
        pluck(at, note, 1.5, 0.15, -0.25 if note == 74 else 0.25)

    chords = (
        (0, 5.6, (50, 57, 64, 65), 0.041),
        (4.95, 3.6, (46, 53, 57, 64), 0.05),
        (7.95, 3.6, (48, 55, 59, 64), 0.049),
        (10.95, 4.6, (50, 57, 64, 65), 0.059),
        (14.95, 3.6, (46, 53, 57, 60), 0.055),
        (17.95, 4.6, (43, 53, 57, 62), 0.062),
        (21.95, 2.6, (45, 52, 55, 62), 0.058),
        (23.95, 2.6, (46, 53, 57, 64), 0.058),
        (25.95, 2.6, (48, 55, 59, 64), 0.053),
        (27.96, 3.94, (50, 57, 62, 65), 0.066),
    )
    for start, length, notes, level in chords:
        pad(start, length, notes, level)

    def root(at):
        for boundary, note in ((28, 38), (26, 36), (24, 34), (22, 33),
                               (18, 31), (15, 34), (11, 38), (8, 36), (5, 34)):
            if at >= boundary:
                return note
        return 38

    # Suspending the groove before each new scene leaves space for the cut.
    cuts = (5, 11, 18, 24, 28)
    for cut in cuts:
        sweep(cut, 0.94 if cut != 28 else 1.45, 0.10 if cut != 28 else 0.15)
        shutter(cut + 0.011, 0.21, 0.24 if cut in (11, 24) else -0.3)
    for beat in range(10, 56):
        at = BEAT * beat
        if any(0 < cut - at <= 0.5 for cut in cuts):
            continue
        strong = beat % 2 == 0 or at in cuts
        if strong or 18 <= at < 26:
            kick(at, 0.48 if strong else 0.28)
        if strong:
            bass(at + 0.035, root(at), 0.60, 0.37)
        if 11 <= at and beat % 4 in (1, 3):
            shutter(at + 0.012, 0.17, 0.13)
        if at >= 11:
            for part in range(2 if at >= 18 else 1):
                t = seconds(0.105)
                hat = noise_band(0.105, 3500, 9000, rng)
                hat *= np.exp(-t * (58 + 16 * part)) * attack_release(t, 0.002, 0.025)
                place(at + 0.25 + part * 0.125, hat, 0.070 - 0.028 * part, (-1) ** beat * 0.38)
        if at >= 5:
            offsets = (19, 24, 26, 31, 24, 19, 26, 24)
            note = root(at) + offsets[beat % len(offsets)]
            pluck(at + 0.25, note, 0.48, 0.113 if at >= 11 else 0.082, (-1) ** beat * 0.4)

    # Four-note signoff: a quiet octave answers the final chord.
    kick(28, 0.73)
    bass(28.015, 38, 2.22, 0.48)
    for at, note, level in ((28.04, 62, 0.19), (28.28, 69, 0.18),
                            (28.54, 76, 0.155), (29.03, 74, 0.20)):
        pluck(at, note, 2.1, level, (at - 28.5) * 0.5)

    fade_length = round(0.6 * RATE)
    mix[-fade_length:] *= np.linspace(1, 0, fade_length)[:, None] ** 1.4
    mix = np.tanh(mix * 1.45)
    mix *= 0.875 / np.max(np.abs(mix))
    samples = np.rint(mix * 32767).astype("<i2")
    with wave.open(str(Path(output_path)), "wb") as audio:
        audio.setparams((2, 2, RATE, 0, "NONE", "not compressed"))
        audio.writeframes(samples.tobytes())


if __name__ == "__main__":
    import argparse

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    render_score(parser.parse_args().output)
