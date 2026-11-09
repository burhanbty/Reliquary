"""Original 20-bar electronic score for the Reliquary announcement film."""

import argparse
from functools import lru_cache
from pathlib import Path
import wave

import numpy as np
from scipy import ndimage, signal


RATE = 48_000
DURATION = 40
BAR = 2.0
BEAT = BAR / 4
TAU = 2 * np.pi
TABLE_SIZE = 8192


def timebase(length):
    return np.arange(round(length * RATE)) / RATE


def hz(note):
    return 440 * 2 ** ((note - 69) / 12)


def envelope(t, attack, release):
    return np.sin(.5 * np.pi * np.minimum(t / attack, 1)) ** 2 * np.sin(
        .5 * np.pi * np.clip((t[-1] - t) / release, 0, 1)
    ) ** 2


@lru_cache(None)
def saw_table(harmonics):
    spectrum = np.zeros(TABLE_SIZE // 2 + 1, dtype=complex)
    k = np.arange(1, harmonics + 1)
    spectrum[k] = -1j * (1 - .6 * (k / harmonics) ** 2) / k
    return (np.fft.irfft(spectrum, TABLE_SIZE) * TABLE_SIZE / np.pi).astype(np.float32)


def saw(phase, harmonics):
    index = (phase * TABLE_SIZE).astype(np.int64) % TABLE_SIZE
    return saw_table(harmonics)[index]


def pan(mono, position):
    angle = (1 + position) * np.pi * .25
    return mono[:, None] * np.array([np.cos(angle), np.sin(angle)])


def place(bus, when, audio, gain=1):
    start = round(when * RATE)
    n = min(len(audio), len(bus) - start)
    if n > 0:
        bus[start:start + n] += audio[:n] * gain


def filter_audio(x, cutoff, kind):
    return signal.sosfilt(signal.butter(3, cutoff, fs=RATE, btype=kind, output="sos"), x, axis=0)


# Bass pitches, upper voices and open voicings are written separately so that
# the inversions keep common notes when the bass line advances.
HARMONY = [
    (29, (53, 60, 63, 67)), (25, (53, 56, 60, 63)), (32, (51, 56, 60, 67)),
    (29, (53, 56, 60, 67)), (25, (53, 56, 60, 63)), (32, (51, 56, 60, 67)),
    (27, (51, 58, 60, 65)), (29, (53, 56, 60, 67)), (25, (53, 56, 60, 63)),
    (32, (51, 56, 60, 67)), (27, (51, 55, 58, 65)), (25, (53, 56, 60, 63)),
    (29, (53, 56, 60, 67)), (27, (51, 56, 58, 65)), (27, (51, 56, 60, 65)),
    (29, (53, 56, 60, 67)), (25, (53, 56, 60, 63)), (27, (51, 56, 58, 65)),
    (32, (51, 56, 60, 70)), (32, (51, 56, 60, 70)),
]


def chord(voices, length, intensity, rng):
    t = timebase(length)
    result = np.zeros((len(t), 2), np.float32)
    env = envelope(t, .4 - .28 * intensity, min(length * .42, .57))
    swell = .23 + (.32 + intensity * .40) * (1 - np.exp(-t * (1.6 + intensity)))
    for row, note in enumerate(voices):
        frequency = hz(note)
        for detune, pos in [(-.0041, -.88), (-.0012, .34), (.0014, -.23), (.0046, .84)]:
            phase = frequency * (1 + detune) * t + rng.random()
            phase += .027 * np.sin(TAU * (.27 + .02 * row) * t + row)
            mellow = saw(phase, 4)
            tone = mellow + (saw(phase, 19) - mellow) * swell
            result += pan(tone * env, pos if row % 2 else -pos)
    return filter_audio(result / 4.5, 122, "highpass")


def lead(note, length, force, glide=0):
    t = timebase(length)
    f = hz(note)
    # A short portamento, delayed vibrato and breath at the front shape each
    # phrase. The intervals stay legato while the filter reopens at note onset.
    phase = f * t + f * (2 ** (glide / 12) - 1) * .070 * (1 - np.exp(-t / .070))
    phase += .042 * np.sin(TAU * 4.65 * t) * np.minimum(t / .55, 1)
    env = envelope(t, .055 if force > .6 else .085, min(length * .34, .23))
    sound = np.zeros((len(t), 2), np.float32)
    for detune, pos, offset in [(-.0036, -.72, .27), (0, 0, .0), (.0033, .7, .77)]:
        p = phase * (1 + detune) + offset
        body = .60 * np.sin(TAU * p) + .47 * saw(p, 8)
        reed = .34 * saw(p + .19, 18) - .22 * saw(p + .65, 18)
        octave = .19 * saw(2 * p + .1, 6) + .09 * np.sin(4 * np.pi * p)
        sound += pan(env * (body + force * (reed + octave)), pos)
    return sound / 2.5


def pulse(note, length, position, brightness):
    t = timebase(length)
    phase = hz(note) * t
    snap = np.exp(-t * 10)
    # Resonant analogue sequencer with a per-note falling filter envelope.
    tone = .65 * saw(phase, 3) + snap * brightness * .72 * saw(phase, 15)
    tone += snap * .16 * np.sin(TAU * (phase * 2.007))
    amp = envelope(t, .008, min(.085, length / 3)) * np.exp(-t * 4.6)
    return pan(tone * amp, position)


def bass(note, length):
    t = timebase(length)
    phase = hz(note) * t
    env = envelope(t, .012, min(.10, length * .35))
    clean = np.sin(TAU * phase)
    growl = np.tanh(1.9 * (saw(phase * 2, 7) + .16 * saw(phase * 3, 8)))
    overtone = np.sin(TAU * phase * 3) + .4 * np.sin(TAU * phase * 4)
    return pan(env * (clean * .73 + growl * .35 + overtone * .12), 0)


def drums(kind, rng):
    if kind == "kick":
        t = timebase(.59)
        pitch = 44 * t + 1.30 * (1 - np.exp(-t * 49)) + .165 * (1 - np.exp(-t * 270))
        body = np.sin(TAU * pitch) * np.exp(-t * 8.4)
        attack = filter_audio(rng.normal(size=len(t)), 1450, "lowpass") * np.exp(-t * 150)
        return pan(np.tanh(1.45 * (body + .45 * attack)) * envelope(t, .0012, .07), 0)
    if kind == "snare":
        t = timebase(.54)
        pitch = 170 * t + 1.7 * (1 - np.exp(-t * 31))
        body = np.sin(TAU * pitch) * np.exp(-t * 18)
        noise = filter_audio(rng.normal(size=(len(t), 2)), [650, 7600], "bandpass")
        tails = np.exp(-t * 13) + .50 * (t > .022) * np.exp(-np.maximum(0, t-.022) * 36)
        return (pan(body * .76, 0) + noise * tails[:, None] * .74) * envelope(t, .0012, .095)[:, None]
    t = timebase(.155)
    air = filter_audio(rng.normal(size=len(t)), [5400, 12500], "bandpass")
    return pan(air * np.exp(-t * 30) * envelope(t, .002, .04), rng.uniform(-.4, .4))


def hall(source, rng):
    t = timebase(2.3)
    out = np.zeros_like(source)
    for channel in range(2):
        field = filter_audio(rng.normal(size=len(t)), [240, 5100], "bandpass")
        impulse = field * np.exp(-t * 3.75) * (1 - np.exp(-t * 9))
        impulse[:round(.026 * RATE)] = 0
        impulse /= np.linalg.norm(impulse)
        out[:, channel] = signal.fftconvolve(source[:, channel], impulse, mode="full")[:len(source)]
    return out


def render_score(output_path):
    """Write the complete 40-second, 48 kHz stereo master."""
    rng = np.random.default_rng(91204)
    shape = (RATE * DURATION, 2)
    bed, melody, seq, lows, drum_bus, fx = (np.zeros(shape, np.float32) for _ in range(6))
    duck = np.ones(shape[0], np.float32)
    drum_sounds = {name: drums(name, rng) for name in ("kick", "snare", "hat")}
    for bar, (root, notes) in enumerate(HARMONY):
        when = bar * BAR
        opening = bar < 3
        suspended = bar == 14
        final = 15 <= bar <= 17
        coda = bar >= 18
        power = .20 if opening else .45 if bar < 7 else .81 if bar < 11 else .88
        if final or suspended or coda:
            power = 1.0 if final else .15 if suspended else .64
        length = 2.48 if bar not in (13, 14, 17, 19) else 1.76 if suspended else 2.01
        place(bed, when, chord(notes, length, power, rng), .110 + .111 * power)
        if opening or coda or suspended:
            place(lows, when, bass(root, 1.92 if not coda else 2.08), .20 if suspended else .30)
        else:
            for p, duration, vel in [(0, .68, 1), (.76, .20, .66), (1.0, .67, .93), (1.76, .18, .72)]:
                place(lows, when+p, bass(root + (12 if p == 1.76 else 0), duration), (.34+.13*power)*vel)

        if 3 <= bar <= 17 and not suspended:
            # 3+3+2 accents create forward movement across the four-square beat.
            pattern = (0, 2, 1, 3, 2, 0, 1, 2)
            for step, voice in enumerate(pattern):
                hit = when + step * BEAT / 2 + (.014 if step % 2 else 0)
                octave = 12 if step in (3, 6) and (bar >= 7) else 0
                velocity = (1, .57, .68, .93, .58, .75, .84, .53)[step]
                place(seq, hit, pulse(notes[voice]+octave, .30, .42*np.sin(step*1.71), power),
                      (.21 + .14 * power) * velocity)
            if bar in (6, 10, 12, 13, 16):
                place(seq, when+1.87, pulse(notes[-1]+12, .19, -.58, 1), .13)

        kicks = [0] if bar in (0, 2, 18) else []
        if 3 <= bar < 7:
            kicks = [0, 1.50] if bar % 2 else [0, 1]
        if 7 <= bar < 14 or final:
            kicks = [0, .75, 1.00, 1.75] if bar in (8,12,16) else [0, .75, 1.5]
        for k in kicks:
            strength = 1 if k == 0 else .68 if k == 1.75 else .78
            place(drum_bus, when+k, drum_sounds["kick"], strength*(.57+.30*power))
            at = round((when+k)*RATE)
            t = timebase(.30)
            duck[at:at+len(t)] = np.minimum(duck[at:at+len(t)], 1 - (.19+.16*power)*np.exp(-t*12))
        if (5 <= bar < 14) or final:
            place(drum_bus, when+1.0, drum_sounds["snare"], .33+.24*power)
            if bar in (6, 10, 13, 16):
                place(drum_bus, when+1.75, drum_sounds["snare"], .16)
        if 5 <= bar < 14 or final:
            for eighth in range(8):
                place(drum_bus, when + eighth*.25, drum_sounds["hat"],
                      (.054 if eighth%2==0 else .090) * power)

    # The opening call is answered a fifth higher on the first reveal. At the
    # final drop the same contour returns in longer notes over a rising bass.
    phrases = [
        (.28, 68, .78), (1.01, 72, 1.14), (2.27, 67, .69), (3.00, 65, 1.72),
        (5.35, 63, .46), (5.76, 65, .68), (7.02, 68, 1.55),
        (9.15, 67, .63), (9.77, 68, .95), (11.04, 72, 1.48), (12.62, 70, .64),
        (13.26, 72, .60), (14.02, 77, 1.41), (15.42, 75, .55), (16.01, 72, 1.47),
        (17.51, 68, .50), (18.03, 72, 1.52), (19.57, 70, .44), (20.04, 67, 1.45),
        (21.56, 68, .44), (22.02, 72, 1.38), (23.49, 75, .54), (24.04, 77, 1.43),
        (25.54, 75, .46), (26.03, 70, 1.44), (27.51, 72, .46), (28.11, 70, 1.17),
        (30.03, 77, 1.35), (31.42, 80, .59), (32.04, 75, 1.31), (33.43, 72, .58),
        (34.04, 70, .83), (34.94, 75, .78), (36.02, 72, 2.20), (38.24, 68, 1.60),
    ]
    for when, note, length in phrases:
        force = .28 if when < 6 else .47 if when < 14 else .85 if when < 28 else .32 if when < 30 else 1
        audio = lead(note, length, force, -1 if length > 1 else 0)
        gain = .26 + force*.15
        place(melody, when, audio, gain)
        place(melody, when+.375, audio[:, ::-1], gain*.15)
        place(melody, when+.75, audio, gain*.075)
        if 30 <= when < 36:
            place(melody, when+.014, lead(note-12, length*.985, .8), .19)

    # Noise and resonant impact tails supply scale without borrowing samples.
    for end, length, strength in [(6, 1.3, .10), (14, 2.05, .18), (22, 1.5, .15),
                                  (28, 1.45, .15), (30, 1.66, .24), (36, 1.08, .15)]:
        t = timebase(length)
        a = t / length
        air = filter_audio(rng.normal(size=(len(t), 2)), [780, 6800], "bandpass")
        sweep = np.sin(TAU * 84 * length / np.log(8) * (8**a-1))*.12
        place(fx, end-length, (air + sweep[:, None]) * (a**3 * envelope(t,.08,.045))[:, None], strength)
    for hit, strength in [(0, .22), (14, .40), (22, .28), (30, .55), (36, .33)]:
        t = timebase(1.9)
        sub = np.sin(TAU*(34*t+.95*(1-np.exp(-t*15)))) * np.exp(-t*3.3)
        air = filter_audio(rng.normal(size=(len(t),2)), [380, 5600], "bandpass")
        impact = pan(sub, 0) + air*.41*np.exp(-t[:, None]*3.0)
        place(fx, hit, impact * envelope(t,.005,.2)[:,None], strength)

    # Half a beat of negative space just before the final downbeat.
    t = timebase(DURATION)
    hollow = np.interp(t, (0, 28, 28.65, 29.54, 29.84, 29.993, 30.008, 40),
                      (1, 1, .83, .60, .28, .16, 1, 1))
    sends = .24*melody + .17*bed + .14*seq + .055*drum_bus + .21*fx
    space = hall(sends, rng)
    music = (bed + seq + lows) * duck[:, None] + melody
    mix = (music + space + drum_bus) * hollow[:, None] + fx
    mix *= np.interp(t, (0, 38.1, 39.6, 39.999), (1, 1, .56, 0))[:, None]
    mix = filter_audio(mix, 25, "highpass")
    mix = np.tanh(mix * 1.12)
    # Look ahead across both channels together; preserve panorama and leave
    # headroom for intersample peaks in the AAC delivery encode.
    peak = np.max(np.abs(mix), axis=1)
    future = ndimage.maximum_filter1d(peak, size=1441)
    reduction = np.minimum(1, .81 / np.maximum(future, .01))
    gain = ndimage.gaussian_filter1d(reduction[::48], 3)
    mix *= np.interp(np.arange(len(mix)), np.arange(len(gain))*48, gain)[:, None]
    # Opening air, full-width chorus, then a long resolution under the wordmark.
    staging = np.interp(t, (0, 5.5, 7.0, 13.9, 14, 27.9, 30, 40),
                       (.80, .80, .91, .91, .96, .96, 1, 1))
    mix *= staging[:, None]
    mix *= .765 / np.max(np.abs(mix))
    with wave.open(str(Path(output_path)), "wb") as out:
        out.setparams((2, 2, RATE, 0, "NONE", ""))
        out.writeframes(np.rint(32767 * mix).astype("<i2").tobytes())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    render_score(parser.parse_args().output)
