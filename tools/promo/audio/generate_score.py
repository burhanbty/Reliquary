"""Procedural 40-second 120 BPM obsidian tech-trailer score & SFX generator for Reliquary.

Generates a 48 kHz, stereo, 16-bit signed PCM WAV soundtrack at:
    tools/promo/public/assets/soundtrack.wav

All synthesis is 100% procedural (NumPy + SciPy + stdlib) with zero external samples.
"""

from __future__ import annotations

import math
from pathlib import Path
import wave

import numpy as np
from scipy import signal
from scipy.ndimage import maximum_filter1d

# ---------------------------------------------------------------------------
# Global Audio Constants
# ---------------------------------------------------------------------------
SR = 48_000
DURATION_S = 40.0
TOTAL_SAMPLES = int(round(DURATION_S * SR))  # 1_920_000
CHANNELS = 2

BPM = 120.0
BEAT_S = 60.0 / BPM          # 0.500 s
SIXTEENTH_S = BEAT_S / 4.0   # 0.125 s
BAR_S = BEAT_S * 4.0         # 2.000 s

TARGET_PEAK_DBFS = -1.0
TARGET_PEAK_AMP = 10.0 ** (TARGET_PEAK_DBFS / 20.0)  # ~0.89125

RNG = np.random.default_rng(20261119)


# ---------------------------------------------------------------------------
# Pitch & Utility Helpers
# ---------------------------------------------------------------------------
def midi_to_hz(midi: float) -> float:
    return 440.0 * (2.0 ** ((midi - 69.0) / 12.0))


def pan_gains(pan: float) -> tuple[float, float]:
    """Constant-power stereo panning for pan in [-1.0 (L), +1.0 (R)]."""
    p = float(np.clip(pan, -1.0, 1.0))
    angle = (p + 1.0) * (math.pi * 0.25)
    return math.cos(angle), math.sin(angle)


def to_stereo(mono: np.ndarray, pan: float = 0.0) -> np.ndarray:
    gl, gr = pan_gains(pan)
    out = np.empty((len(mono), 2), dtype=np.float64)
    out[:, 0] = mono * gl
    out[:, 1] = mono * gr
    return out


def add_stereo(buf: np.ndarray, start_s: float, sig: np.ndarray) -> None:
    """Mixes a stereo (N, 2) or mono (N,) signal into `buf` at `start_s`."""
    if sig.ndim == 1:
        sig = to_stereo(sig, 0.0)
    idx = int(round(start_s * SR))
    n = len(sig)
    src_start = 0
    if idx < 0:
        src_start = -idx
        idx = 0
    if idx >= len(buf) or src_start >= n:
        return
    copy_len = min(n - src_start, len(buf) - idx)
    if copy_len > 0:
        buf[idx : idx + copy_len] += sig[src_start : src_start + copy_len]


def smooth_edge(n: int, attack_s: float = 0.003, release_s: float = 0.005) -> np.ndarray:
    """Raised-cosine edge window to guarantee click-free boundaries."""
    env = np.ones(n, dtype=np.float64)
    a_n = min(n // 2, max(1, int(round(attack_s * SR))))
    r_n = min(n // 2, max(1, int(round(release_s * SR))))
    if a_n > 1:
        env[:a_n] *= 0.5 * (1.0 - np.cos(np.pi * np.linspace(0.0, 1.0, a_n)))
    if r_n > 1:
        env[-r_n:] *= 0.5 * (1.0 + np.cos(np.pi * np.linspace(0.0, 1.0, r_n)))
    return env


def time_vec(dur_s: float) -> np.ndarray:
    n = max(1, int(round(dur_s * SR)))
    return np.arange(n, dtype=np.float64) / SR


def band_sos(
    btype: str,
    cutoff_hz: float | tuple[float, float],
    order: int = 2,
) -> np.ndarray:
    nyq = SR * 0.5
    if isinstance(cutoff_hz, tuple):
        lo = max(15.0, min(cutoff_hz[0], nyq * 0.92)) / nyq
        hi = max(lo + 0.005, min(cutoff_hz[1], nyq * 0.96) / nyq)
        wn = (lo, hi)
    else:
        wn = max(15.0, min(cutoff_hz, nyq * 0.96)) / nyq
    return signal.butter(order, wn, btype=btype, output="sos")


def apply_sos(sig: np.ndarray, sos: np.ndarray) -> np.ndarray:
    return signal.sosfilt(sos, sig, axis=0)


def biquad_eq_sos(kind: str, freq_hz: float, q: float, gain_db: float) -> np.ndarray:
    """Audio EQ Cookbook 2nd-order shelving/peaking biquad returned in SOS format."""
    a = 10.0 ** (gain_db / 40.0)
    w0 = 2.0 * math.pi * freq_hz / SR
    cos_w0 = math.cos(w0)
    sin_w0 = math.sin(w0)
    alpha = sin_w0 / (2.0 * max(0.1, q))
    two_sqrt_a_alpha = 2.0 * math.sqrt(a) * alpha

    if kind == "peaking":
        b0 = 1.0 + alpha * a
        b1 = -2.0 * cos_w0
        b2 = 1.0 - alpha * a
        a0 = 1.0 + alpha / a
        a1 = -2.0 * cos_w0
        a2 = 1.0 - alpha / a
    elif kind == "lowshelf":
        b0 = a * ((a + 1.0) - (a - 1.0) * cos_w0 + two_sqrt_a_alpha)
        b1 = 2.0 * a * ((a - 1.0) - (a + 1.0) * cos_w0)
        b2 = a * ((a + 1.0) - (a - 1.0) * cos_w0 - two_sqrt_a_alpha)
        a0 = (a + 1.0) + (a - 1.0) * cos_w0 + two_sqrt_a_alpha
        a1 = -2.0 * ((a - 1.0) + (a + 1.0) * cos_w0)
        a2 = (a + 1.0) + (a - 1.0) * cos_w0 - two_sqrt_a_alpha
    elif kind == "highshelf":
        b0 = a * ((a + 1.0) + (a - 1.0) * cos_w0 + two_sqrt_a_alpha)
        b1 = -2.0 * a * ((a - 1.0) + (a + 1.0) * cos_w0)
        b2 = a * ((a + 1.0) + (a - 1.0) * cos_w0 - two_sqrt_a_alpha)
        a0 = (a + 1.0) - (a - 1.0) * cos_w0 + two_sqrt_a_alpha
        a1 = 2.0 * ((a - 1.0) - (a + 1.0) * cos_w0)
        a2 = (a + 1.0) - (a - 1.0) * cos_w0 - two_sqrt_a_alpha
    else:
        raise ValueError(f"Unsupported biquad EQ kind: {kind}")

    return np.array([[b0 / a0, b1 / a0, b2 / a0, 1.0, a1 / a0, a2 / a0]], dtype=np.float64)


def ola_time_varying_filter(
    sig: np.ndarray,
    mode: str,
    center_fn,
    q_or_res_fn,
    slope_order: float = 2.5,
    frame_size: int = 2048,
    hop: int = 512,
) -> np.ndarray:
    """Phase-coherent overlap-add spectral filter (`bandpass` or `lowpass`) with time-varying params."""
    n_total = len(sig)
    is_stereo = sig.ndim == 2
    channels = sig.shape[1] if is_stereo else 1
    work = sig if is_stereo else sig[:, None]

    padded_len = n_total + frame_size
    padded = np.zeros((padded_len, channels), dtype=np.float64)
    padded[:n_total] = work
    out = np.zeros_like(padded)
    norm_acc = np.zeros(padded_len, dtype=np.float64)

    win = np.hanning(frame_size)
    freqs = np.fft.rfftfreq(frame_size, d=1.0 / SR)
    freqs_safe = np.maximum(freqs, 1.0)

    for start in range(0, n_total, hop):
        end = start + frame_size
        t_mid = (start + frame_size * 0.5) / SR
        fc = max(30.0, float(center_fn(t_mid)))
        param = float(q_or_res_fn(t_mid))

        if mode == "bandpass":
            q = max(0.5, param)
            bw = fc / q
            rel = (freqs_safe - fc) / max(15.0, bw)
            mag = 1.0 / np.sqrt(1.0 + np.abs(rel) ** (2.0 * slope_order))
            mag *= np.clip((freqs - 18.0) / 30.0, 0.0, 1.0)
        elif mode == "lowpass":
            res = max(0.0, param)
            ratio = freqs_safe / fc
            lp = 1.0 / np.sqrt(1.0 + ratio ** (2.0 * slope_order))
            res_bump = 1.0 + res * np.exp(-((np.log2(np.maximum(ratio, 1e-4))) ** 2) / 0.16)
            mag = lp * res_bump
        else:
            raise ValueError(f"Unsupported OLA filter mode: {mode}")

        for ch in range(channels):
            frame = padded[start:end, ch] * win
            spec = np.fft.rfft(frame)
            filtered = np.fft.irfft(spec * mag, n=frame_size) * win
            out[start:end, ch] += filtered
        norm_acc[start:end] += win * win

    mask = norm_acc > 1e-8
    out[mask] /= norm_acc[mask, None]
    result = out[:n_total]
    return result if is_stereo else result[:, 0]


# ---------------------------------------------------------------------------
# Polyphonic / Analog / FM Synthesis Primitives
# ---------------------------------------------------------------------------
def _bandlimited_saw_tri(freq: float, t: np.ndarray, max_harm: int = 16) -> np.ndarray:
    """Fast chunked band-limited warm analog saw/triangle blend."""
    n = len(t)
    k_max = min(max_harm, max(1, int(14500.0 / freq)))
    ks = np.arange(1, k_max + 1, dtype=np.float64)
    # Warm analog saw + subtle odd-harmonic weight
    weights = (1.0 / (ks ** 1.08)) * np.where(ks % 2 == 1, 1.0, 0.84)
    phases0 = RNG.uniform(0.0, 2.0 * math.pi, size=k_max)

    out = np.empty(n, dtype=np.float64)
    chunk = 16384
    two_pi_f = 2.0 * math.pi * freq
    for s in range(0, n, chunk):
        e = min(n, s + chunk)
        tc = t[s:e]
        arg = np.outer(ks, two_pi_f * tc) + phases0[:, None]
        out[s:e] = weights @ np.sin(arg)
    return out


def synth_analog_pad(
    midis: list[float],
    dur_s: float,
    cutoff_start: float,
    cutoff_peak: float,
    cutoff_end: float,
    attack_s: float = 0.28,
    release_s: float = 0.55,
    detune_cents: float = 11.0,
    resonance: float = 0.26,
    lfo_hz: float = 0.35,
    gain: float = 0.22,
) -> np.ndarray:
    """Warm detuned multi-voice analog pad filtered with coherent resonant OLA low-pass."""
    t = time_vec(dur_s)
    n = len(t)
    raw = np.zeros((n, 2), dtype=np.float64)

    unison_cents = [-detune_cents, 0.0, detune_cents]
    unison_pans = [-0.74, 0.0, 0.74]
    unison_amps = [0.76, 1.0, 0.76]

    for m_idx, midi in enumerate(midis):
        f0 = midi_to_hz(midi)
        for c_off, pan, u_amp in zip(unison_cents, unison_pans, unison_amps):
            freq = f0 * (2.0 ** (c_off / 1200.0))
            voice = _bandlimited_saw_tri(freq, t, max_harm=16)
            gl, gr = pan_gains(pan + (0.14 if m_idx % 2 == 0 else -0.14))
            raw[:, 0] += voice * (u_amp * gl)
            raw[:, 1] += voice * (u_amp * gr)

    peak_u = min(0.45, max(0.12, attack_s / max(1e-6, dur_s)))

    def cutoff_fn(tm: float) -> float:
        u = float(np.clip(tm / max(1e-6, dur_s), 0.0, 1.0))
        if u < peak_u:
            fc = cutoff_start + (cutoff_peak - cutoff_start) * math.sin(0.5 * math.pi * u / peak_u)
        else:
            fc = cutoff_end + (cutoff_peak - cutoff_end) * math.exp(
                -3.2 * (u - peak_u) / max(1e-4, 1.0 - peak_u)
            )
        return fc * (1.0 + 0.08 * math.sin(2.0 * math.pi * lfo_hz * tm))

    filtered = ola_time_varying_filter(
        raw,
        mode="lowpass",
        center_fn=cutoff_fn,
        q_or_res_fn=lambda tm: resonance,
        slope_order=3.0,
    )

    env = np.ones(n, dtype=np.float64)
    a_n = min(n // 2, max(1, int(round(attack_s * SR))))
    r_n = min(n // 2, max(1, int(round(release_s * SR))))
    env[:a_n] = 0.5 * (1.0 - np.cos(np.pi * np.linspace(0.0, 1.0, a_n)))
    env[-r_n:] *= 0.5 * (1.0 + np.cos(np.pi * np.linspace(0.0, 1.0, r_n)))

    norm = max(1.0, len(midis) * 1.9)
    filtered *= (gain / norm) * env[:, None]
    return filtered


def synth_fm_pluck(
    midi: float,
    dur_s: float = 0.28,
    mod_ratio: float = 2.0,
    mod_index: float = 2.8,
    mod_decay_s: float = 0.045,
    amp_decay_s: float = 0.085,
    pan: float = 0.0,
    detune_cents: float = 4.0,
    gain: float = 0.28,
) -> np.ndarray:
    """Razor-sharp glassy modular FM synth pluck / arpeggio voice."""
    t = time_vec(dur_s)
    n = len(t)
    f0 = midi_to_hz(midi)
    amp_env = np.exp(-t / max(0.008, amp_decay_s)) * smooth_edge(n, 0.0018, 0.015)
    mod_env = mod_index * np.exp(-t / max(0.005, mod_decay_s))

    f_l = f0 * (2.0 ** (-detune_cents / 1200.0))
    f_r = f0 * (2.0 ** (+detune_cents / 1200.0))

    sig_l = np.sin(2.0 * math.pi * f_l * t + mod_env * np.sin(2.0 * math.pi * f_l * mod_ratio * t))
    sig_r = np.sin(2.0 * math.pi * f_r * t + mod_env * np.sin(2.0 * math.pi * f_r * mod_ratio * t))
    sig_l += 0.16 * np.sin(4.0 * math.pi * f_l * t) * np.exp(-t / (amp_decay_s * 0.7))
    sig_r += 0.16 * np.sin(4.0 * math.pi * f_r * t) * np.exp(-t / (amp_decay_s * 0.7))

    gl, gr = pan_gains(pan)
    out = np.empty((n, 2), dtype=np.float64)
    out[:, 0] = sig_l * amp_env * gain * gl
    out[:, 1] = sig_r * amp_env * gain * gr
    return out


def synth_fm_bell(
    midi: float,
    dur_s: float = 1.4,
    pan: float = 0.0,
    gain: float = 0.25,
    brightness: float = 1.0,
) -> np.ndarray:
    """Crystalline obsidian glass bell / chime with stereo shimmer."""
    t = time_vec(dur_s)
    n = len(t)
    f0 = midi_to_hz(midi)

    env_main = np.exp(-t / (dur_s * 0.34)) * smooth_edge(n, 0.002, 0.08)
    env_hi = np.exp(-t / (dur_s * 0.12)) * smooth_edge(n, 0.0015, 0.04)

    mod_i = 1.8 * brightness * np.exp(-t / 0.14)
    f_l = f0 * 0.9985
    f_r = f0 * 1.0015

    def glass_voice(fc: float) -> np.ndarray:
        c1 = np.sin(2.0 * math.pi * fc * t + mod_i * np.sin(2.0 * math.pi * (fc * 2.0) * t))
        c2 = 0.42 * np.sin(2.0 * math.pi * (fc * 2.0) * t) * env_hi
        c3 = 0.18 * brightness * np.sin(2.0 * math.pi * (fc * 3.004) * t) * env_hi
        c4 = 0.10 * brightness * np.sin(2.0 * math.pi * (fc * 4.018) * t) * np.exp(-t / 0.08)
        return c1 * env_main + c2 + c3 + c4

    gl, gr = pan_gains(pan)
    out = np.empty((n, 2), dtype=np.float64)
    out[:, 0] = glass_voice(f_l) * gain * gl
    out[:, 1] = glass_voice(f_r) * gain * gr
    return out


def synth_bass_pluck(
    midi: float,
    dur_s: float = 0.24,
    cutoff_peak: float = 1450.0,
    cutoff_floor: float = 180.0,
    gain: float = 0.34,
) -> np.ndarray:
    """Tight rhythmic modular bass pluck (mono sub, slightly wide upper harmonics)."""
    t = time_vec(dur_s)
    n = len(t)
    f0 = midi_to_hz(midi)
    amp_env = np.exp(-t / max(0.06, dur_s * 0.65)) * smooth_edge(n, 0.002, 0.015)
    cutoff = cutoff_floor + (cutoff_peak - cutoff_floor) * np.exp(-t / 0.055)

    sub = np.sin(2.0 * math.pi * f0 * t) + 0.32 * np.sin(4.0 * math.pi * f0 * t)
    upper_l = np.zeros(n, dtype=np.float64)
    upper_r = np.zeros(n, dtype=np.float64)
    max_h = min(14, max(3, int(9000.0 / f0)))
    for k in range(3, max_h + 1):
        fk = k * f0
        lp = 1.0 / np.sqrt(1.0 + (fk / cutoff) ** 4)
        w = (1.0 / k) * lp
        upper_l += w * np.sin(2.0 * math.pi * (fk * 0.998) * t)
        upper_r += w * np.sin(2.0 * math.pi * (fk * 1.002) * t)

    out = np.empty((n, 2), dtype=np.float64)
    out[:, 0] = (sub + 0.68 * upper_l) * amp_env * gain * 0.72
    out[:, 1] = (sub + 0.68 * upper_r) * amp_env * gain * 0.72
    return out


# ---------------------------------------------------------------------------
# Sub, Kick, Drums, & Percussive Impact Engines
# ---------------------------------------------------------------------------
def synth_kick(dur_s: float = 0.30, punch: float = 1.0, gain: float = 0.66) -> np.ndarray:
    """Tight modern electronic kick with pitch-swept body and crisp transient."""
    t = time_vec(dur_s)
    n = len(t)
    f_end = 46.0
    f_start = 165.0 + 35.0 * punch
    tau_f = 0.028
    phase = 2.0 * math.pi * (
        f_end * t + (f_start - f_end) * tau_f * (1.0 - np.exp(-t / tau_f))
    )
    body_env = np.exp(-t / 0.105) * smooth_edge(n, 0.001, 0.025)
    body = np.sin(phase) * body_env

    click = np.sin(2.0 * math.pi * 1650.0 * t) * np.exp(-t / 0.0035) * (0.35 * punch)
    air = RNG.normal(0.0, 1.0, n) * np.exp(-t / 0.005)
    air = apply_sos(air, band_sos("bandpass", (1200.0, 4800.0), order=2)) * (0.18 * punch)

    mono = np.tanh((body + click + air) * 1.3) / math.tanh(1.3)
    return to_stereo(mono * gain, 0.0)


def synth_sub_drop(
    root_hz: float = 36.71,
    dur_s: float = 2.4,
    start_hz: float = 125.0,
    gain: float = 0.62,
) -> np.ndarray:
    """Massive clean trailer sub-bass drop with 2nd-harmonic speaker translation."""
    t = time_vec(dur_s)
    n = len(t)
    tau_f = 0.075
    phase = 2.0 * math.pi * (
        root_hz * t + (start_hz - root_hz) * tau_f * (1.0 - np.exp(-t / tau_f))
    )
    env = np.exp(-t / (dur_s * 0.52)) * smooth_edge(n, 0.002, 0.18)
    sub = np.sin(phase)
    harm2 = 0.22 * np.sin(2.0 * phase) * np.exp(-t / (dur_s * 0.34))
    punch = np.sin(2.0 * math.pi * 92.0 * t) * np.exp(-t / 0.032) * 0.30
    mono = np.tanh((sub + harm2 + punch) * env * 1.15) / math.tanh(1.15)
    return to_stereo(mono * gain, 0.0)


def synth_sub_swell(
    root_hz: float = 36.71,
    dur_s: float = 4.9,
    peak_at_s: float = 1.4,
    gain: float = 0.36,
) -> np.ndarray:
    """Deep obsidian sub swell opening Act 1."""
    t = time_vec(dur_s)
    n = len(t)
    rise = np.clip(t / max(0.05, peak_at_s), 0.0, 1.0)
    rise_curve = 0.5 * (1.0 - np.cos(np.pi * rise))
    decay_curve = np.where(t > peak_at_s, np.exp(-(t - peak_at_s) / 2.0), 1.0)
    env = rise_curve * decay_curve * smooth_edge(n, 0.025, 0.18)

    sig = (
        np.sin(2.0 * math.pi * root_hz * t)
        + 0.26 * np.sin(2.0 * math.pi * (root_hz * 2.0) * t)
        + 0.09 * np.sin(2.0 * math.pi * (root_hz * 3.0) * t) * rise_curve
    )
    return to_stereo(sig * env * gain, 0.0)


def synth_hat(
    dur_s: float = 0.065,
    decay_s: float = 0.022,
    pan: float = 0.0,
    gain: float = 0.18,
    open_hat: bool = False,
) -> np.ndarray:
    """Tight stereo electronic hi-hat with metallic cluster + crisp air."""
    t = time_vec(dur_s)
    n = len(t)
    d = decay_s * (2.6 if open_hat else 1.0)
    env = np.exp(-t / d) * smooth_edge(n, 0.0008, 0.008)
    noise = RNG.normal(0.0, 1.0, n)
    noise = apply_sos(noise, band_sos("bandpass", (6200.0, 14500.0), order=2))
    metal = (
        0.25 * np.sin(2.0 * math.pi * 4310.0 * t)
        + 0.20 * np.sin(2.0 * math.pi * 6890.0 * t)
        + 0.15 * np.sin(2.0 * math.pi * 9420.0 * t)
    )
    sig = (noise + 0.22 * metal) * env * gain
    return to_stereo(sig, pan)


def synth_snare_snap(gain: float = 0.34, width: float = 0.65) -> np.ndarray:
    """Sleek modern obsidian snare / micro-clap snap."""
    dur_s = 0.16
    t = time_vec(dur_s)
    n = len(t)
    f_body = 195.0 + 95.0 * np.exp(-t / 0.014)
    body = np.sin(2.0 * math.pi * np.cumsum(f_body) / SR) * np.exp(-t / 0.040) * 0.58

    clap_l = np.zeros(n, dtype=np.float64)
    clap_r = np.zeros(n, dtype=np.float64)
    for delay_ms, amp_tap in [(0.0, 0.7), (7.5, 0.5), (14.0, 0.9)]:
        d_idx = int(round((delay_ms / 1000.0) * SR))
        if d_idx < n:
            len_rem = n - d_idx
            burst_l = RNG.normal(0.0, 1.0, len_rem) * np.exp(-np.arange(len_rem) / (SR * 0.030))
            burst_r = RNG.normal(0.0, 1.0, len_rem) * np.exp(-np.arange(len_rem) / (SR * 0.030))
            clap_l[d_idx:] += burst_l * amp_tap
            clap_r[d_idx:] += burst_r * amp_tap

    bp = band_sos("bandpass", (1350.0, 9200.0), order=2)
    clap_l = apply_sos(clap_l, bp)
    clap_r = apply_sos(clap_r, bp)

    mid = 0.5 * (clap_l + clap_r)
    side = 0.5 * (clap_l - clap_r) * width
    out = np.empty((n, 2), dtype=np.float64)
    out[:, 0] = (body + 0.52 * (mid + side)) * smooth_edge(n, 0.001, 0.02) * gain
    out[:, 1] = (body + 0.52 * (mid - side)) * smooth_edge(n, 0.001, 0.02) * gain
    return out


# ---------------------------------------------------------------------------
# Specialized SFX & Trailer Cue Designers
# ---------------------------------------------------------------------------
def synth_sonar_ping(
    freq_hz: float = 1318.51,
    pan: float = 0.08,
    gain: float = 0.34,
) -> np.ndarray:
    """Crisp obsidian sonar ping with stereo ping-pong delay echoes."""
    dur_s = 2.6
    t = time_vec(dur_s)
    n = len(t)
    env = np.exp(-t / 0.36) * smooth_edge(n, 0.002, 0.08)
    ping_sig = (
        np.sin(2.0 * math.pi * freq_hz * t + 0.9 * np.exp(-t / 0.04) * np.sin(4.0 * math.pi * freq_hz * t))
        + 0.25 * np.sin(2.0 * math.pi * (freq_hz * 2.0) * t) * np.exp(-t / 0.14)
    ) * env

    out = np.zeros((n, 2), dtype=np.float64)
    gl, gr = pan_gains(pan)
    out[:, 0] += ping_sig * gl
    out[:, 1] += ping_sig * gr

    taps = [(0.375, -0.68, 0.44), (0.750, 0.68, 0.25), (1.125, -0.58, 0.14), (1.500, 0.52, 0.07)]
    for d_s, t_pan, t_amp in taps:
        d_idx = int(round(d_s * SR))
        if d_idx < n:
            rem = n - d_idx
            lp = band_sos("lowpass", 3400.0 * (0.78 ** (d_s / 0.375)), order=2)
            echo = apply_sos(ping_sig[:rem], lp) * t_amp
            egl, egr = pan_gains(t_pan)
            out[d_idx:, 0] += echo * egl
            out[d_idx:, 1] += echo * egr
    return out * gain


def synth_kinetic_impact_tick(pan: float = 0.0, pitch_scale: float = 1.0, gain: float = 0.50) -> np.ndarray:
    """Crisp percussive kinetic tick + subtle low thud for Act 1 headlines."""
    dur_s = 0.32
    t = time_vec(dur_s)
    n = len(t)

    tau = 0.032
    f_start = 128.0 * pitch_scale
    f_end = 42.0
    phase = 2.0 * math.pi * (f_end * t + (f_start - f_end) * tau * (1.0 - np.exp(-t / tau)))
    thud = np.sin(phase) * np.exp(-t / 0.085) * smooth_edge(n, 0.0015, 0.025) * 0.68

    tick_tone = (
        np.sin(2.0 * math.pi * (2650.0 * pitch_scale) * t) * np.exp(-t / 0.008)
        + 0.6 * np.sin(2.0 * math.pi * (4900.0 * pitch_scale) * t) * np.exp(-t / 0.004)
    )
    air = RNG.normal(0.0, 1.0, n) * np.exp(-t / 0.018)
    air = apply_sos(air, band_sos("bandpass", (2200.0, 9500.0), order=2))

    gl, gr = pan_gains(pan)
    out = np.empty((n, 2), dtype=np.float64)
    out[:, 0] = (thud + (0.62 * tick_tone + 0.45 * air) * gl) * gain
    out[:, 1] = (thud + (0.62 * tick_tone + 0.45 * air) * gr) * gain
    return out


def synth_riser(
    dur_s: float,
    f_start: float = 280.0,
    f_end: float = 7200.0,
    pitch_start: float | None = 146.83,
    pitch_end: float | None = 587.33,
    steepness: float = 2.4,
    gain: float = 0.36,
) -> np.ndarray:
    """Crisp bandpass noise sweep riser + optional rising synth harmonic."""
    t = time_vec(dur_s)
    n = len(t)
    u = t / max(1e-6, dur_s)

    noise_lr = RNG.normal(0.0, 1.0, (n, 2))

    def center_fn(tm: float) -> float:
        x = float(np.clip(tm / max(1e-6, dur_s), 0.0, 1.0))
        return f_start * ((f_end / f_start) ** (x ** 1.35))

    def q_fn(tm: float) -> float:
        x = float(np.clip(tm / max(1e-6, dur_s), 0.0, 1.0))
        return 1.8 + 2.8 * x

    swept = ola_time_varying_filter(noise_lr, "bandpass", center_fn, q_fn, slope_order=2.2)

    amp_curve = (u ** steepness) * smooth_edge(n, 0.025, 0.006)
    swept *= amp_curve[:, None] * 1.25

    if pitch_start is not None and pitch_end is not None:
        freq_t = pitch_start * ((pitch_end / pitch_start) ** (u ** 1.6))
        phase = 2.0 * math.pi * np.cumsum(freq_t) / SR
        synth_sw = 0.30 * (np.sin(phase) + 0.42 * np.sin(2.0 * phase)) * amp_curve
        swept[:, 0] += synth_sw * 0.92
        swept[:, 1] += synth_sw * 1.08

    mid = 0.5 * (swept[:, 0] + swept[:, 1])
    side = 0.5 * (swept[:, 0] - swept[:, 1]) * (0.3 + 0.9 * u)
    return np.column_stack([mid + side, mid - side]) * gain


def synth_zoom_impact(gain: float = 0.65) -> np.ndarray:
    """Deep microscope zoom-impact hit at 12.00s (4x4 pixel lock)."""
    dur_s = 1.4
    t = time_vec(dur_s)
    n = len(t)

    tau = 0.055
    phase = 2.0 * math.pi * (36.71 * t + (135.0 - 36.71) * tau * (1.0 - np.exp(-t / tau)))
    sub = np.sin(phase) * np.exp(-t / 0.40) * smooth_edge(n, 0.002, 0.12)

    lock = (
        np.sin(2.0 * math.pi * 880.0 * t) * np.exp(-t / 0.032)
        + 0.7 * np.sin(2.0 * math.pi * 1760.0 * t) * np.exp(-t / 0.018)
    )
    burst = RNG.normal(0.0, 1.0, (n, 2)) * np.exp(-t[:, None] / 0.11)
    burst = apply_sos(burst, band_sos("bandpass", (320.0, 3800.0), order=2))

    out = np.empty((n, 2), dtype=np.float64)
    out[:, 0] = (sub * 0.85 + lock * 0.34 + burst[:, 0] * 0.48) * gain
    out[:, 1] = (sub * 0.85 + lock * 0.34 + burst[:, 1] * 0.48) * gain
    return out


def synth_tactile_snap(pan: float = 0.0, freq_hz: float = 2200.0, gain: float = 0.42) -> np.ndarray:
    """Crisp tactile card/frame snap click for Act 4."""
    dur_s = 0.09
    t = time_vec(dur_s)
    n = len(t)
    body = np.sin(2.0 * math.pi * freq_hz * t) * np.exp(-t / 0.007)
    harm = 0.5 * np.sin(2.0 * math.pi * (freq_hz * 1.58) * t) * np.exp(-t / 0.004)
    thump = np.sin(2.0 * math.pi * 240.0 * t) * np.exp(-t / 0.014) * 0.42
    air = RNG.normal(0.0, 1.0, n) * np.exp(-t / 0.012)
    air = apply_sos(air, band_sos("bandpass", (2800.0, 11500.0), order=2))
    sig = (0.75 * body + harm + thump + 0.65 * air) * smooth_edge(n, 0.0008, 0.01) * gain
    return to_stereo(sig, pan)


def synth_laser_scan(dur_s: float = 1.50, gain: float = 0.26) -> np.ndarray:
    """Futuristic stereo laser scan shimmer across 17.50s–19.00s."""
    t = time_vec(dur_s)
    n = len(t)
    u = t / max(1e-6, dur_s)

    beam_f = 620.0 + 1950.0 * np.sin(math.pi * u) ** 1.3
    raster_am = 0.68 + 0.32 * np.sin(2.0 * math.pi * 24.0 * t)
    phase = 2.0 * math.pi * np.cumsum(beam_f) / SR
    fm_beam = np.sin(phase + 2.1 * np.sin(2.0 * math.pi * np.cumsum(beam_f * 2.5) / SR))
    shimmer_tone = (0.7 * fm_beam + 0.35 * np.sin(2.0 * phase)) * raster_am

    noise = RNG.normal(0.0, 1.0, (n, 2))
    swept_air = ola_time_varying_filter(
        noise,
        "bandpass",
        lambda tm: 1100.0 + 3600.0 * math.sin(math.pi * float(np.clip(tm / dur_s, 0.0, 1.0))),
        lambda tm: 4.5,
        slope_order=2.5,
    )

    env = (np.sin(math.pi * u) ** 0.55) * smooth_edge(n, 0.03, 0.06)
    pan_curve = np.sin(2.0 * math.pi * 0.75 * u - math.pi * 0.35) * 0.85
    angle = (pan_curve + 1.0) * (math.pi * 0.25)
    gl = np.cos(angle)
    gr = np.sin(angle)

    mono_beam = shimmer_tone * env
    out = np.empty((n, 2), dtype=np.float64)
    out[:, 0] = (mono_beam * gl + 0.75 * swept_air[:, 0] * env) * gain
    out[:, 1] = (mono_beam * gr + 0.75 * swept_air[:, 1] * env) * gain
    return out


def synth_ui_click(pan: float = 0.0, pitch_hz: float = 3100.0, gain: float = 0.36) -> np.ndarray:
    """Sleek obsidian UI glass micro-click."""
    dur_s = 0.065
    t = time_vec(dur_s)
    n = len(t)
    f_sweep = pitch_hz * (1.0 + 0.22 * np.exp(-t / 0.0025))
    glass = np.sin(2.0 * math.pi * np.cumsum(f_sweep) / SR) * np.exp(-t / 0.0085)
    sub_tick = np.sin(2.0 * math.pi * 380.0 * t) * np.exp(-t / 0.006) * 0.55
    air = apply_sos(RNG.normal(0.0, 1.0, n), band_sos("highpass", 4200.0, order=2)) * np.exp(-t / 0.005) * 0.35
    sig = (glass + sub_tick + air) * smooth_edge(n, 0.0005, 0.008) * gain
    return to_stereo(sig, pan)


def synth_card_fan_whoosh(dur_s: float = 0.85, peak_ratio: float = 0.24, gain: float = 0.36) -> np.ndarray:
    """Smooth wide card-fan whoosh peaking cleanly at `peak_ratio * dur_s`."""
    t = time_vec(dur_s)
    n = len(t)
    u = t / max(1e-6, dur_s)

    noise = RNG.normal(0.0, 1.0, (n, 2))
    filtered = ola_time_varying_filter(
        noise,
        "bandpass",
        lambda tm: 450.0 + 3800.0 * math.exp(-((tm / dur_s - peak_ratio) ** 2) / 0.055),
        lambda tm: 1.4,
        slope_order=2.0,
    )

    u_rise = np.clip(u / max(1e-4, peak_ratio), 0.0, 1.0)
    u_fall = np.maximum(0.0, u - peak_ratio) / max(1e-4, 1.0 - peak_ratio)
    env = np.where(
        u < peak_ratio,
        np.sin(0.5 * math.pi * u_rise) ** 1.4,
        np.exp(-4.2 * u_fall),
    ) * smooth_edge(n, 0.02, 0.05)

    pan_curve = np.linspace(-0.85, 0.85, n)
    angle = (pan_curve + 1.0) * (math.pi * 0.25)
    gl = np.cos(angle)
    gr = np.sin(angle)

    sheen = np.sin(2.0 * math.pi * 880.0 * t) * env * 0.08
    out = np.empty((n, 2), dtype=np.float64)
    out[:, 0] = (filtered[:, 0] * 1.25 * env * gl + sheen * gl) * gain
    out[:, 1] = (filtered[:, 1] * 1.25 * env * gr + sheen * gr) * gain
    return out


def synth_kpi_pop(midi: float, pan: float = 0.0, gain: float = 0.38) -> np.ndarray:
    """Bright celebratory KPI card pop accent."""
    dur_s = 0.24
    t = time_vec(dur_s)
    n = len(t)
    f0 = midi_to_hz(midi)
    f_t = f0 * (1.0 - 0.22 * np.exp(-t / 0.008))
    phase = 2.0 * math.pi * np.cumsum(f_t) / SR
    pop = np.sin(phase) * np.exp(-t / 0.045)
    sparkle = 0.48 * np.sin(2.0 * math.pi * (f0 * 2.0) * t) * np.exp(-t / 0.085)
    click = apply_sos(RNG.normal(0.0, 1.0, n), band_sos("bandpass", (3200.0, 9500.0), order=2)) * np.exp(-t / 0.006) * 0.45
    sig = (pop + sparkle + click) * smooth_edge(n, 0.001, 0.02) * gain
    return to_stereo(sig, pan)


def synth_hex_scrambler_stream(dur_s: float = 2.73, gain: float = 0.32) -> np.ndarray:
    """Accelerating stream of deterministic SHA-256 hex-scrambler digital ticks."""
    n = int(round(dur_s * SR))
    out = np.zeros((n, 2), dtype=np.float64)

    cur_t = 0.0
    triggers: list[tuple[float, float]] = []
    while cur_t < dur_s - 0.02:
        progress = cur_t / dur_s
        rate = 6.5 + 36.0 * (progress ** 2.1)
        triggers.append((cur_t, progress))
        cur_t += 1.0 / rate

    hex_pitches = [587.33, 659.25, 698.46, 880.0, 1046.50, 1174.66, 1318.51, 1567.98]
    for idx, (t_trig, prog) in enumerate(triggers):
        tick_dur = 0.028 - 0.012 * prog
        t_local = time_vec(tick_dur)
        m = len(t_local)
        pitch = hex_pitches[(idx * 5 + 3) % len(hex_pitches)] * (1.0 + 0.65 * prog)
        tick = (
            np.sin(2.0 * math.pi * pitch * t_local + 1.6 * np.sin(2.0 * math.pi * (pitch * 2.5) * t_local))
            * np.exp(-t_local / (tick_dur * 0.35))
        )
        snap = RNG.normal(0.0, 1.0, m) * np.exp(-t_local / 0.003) * 0.32
        snap = apply_sos(snap, band_sos("bandpass", (2800.0, 11000.0), order=2))
        sig = (tick + snap) * smooth_edge(m, 0.0006, 0.004) * (0.45 + 0.65 * prog) * gain
        pan = math.sin(idx * 1.9) * (0.35 + 0.55 * prog)
        add_stereo(out, t_trig, to_stereo(sig, pan))

    return out


# ---------------------------------------------------------------------------
# Algorithmic Stereo Reverb Bus (Unit-Energy Normalized Obsidian Hall IR)
# ---------------------------------------------------------------------------
def build_obsidian_reverb_ir(dur_s: float = 1.65) -> np.ndarray:
    """Constructs a lush, unit-energy-calibrated stereo hall impulse response."""
    n = int(round(dur_s * SR))
    t = np.arange(n, dtype=np.float64) / SR
    ir = np.zeros((n, 2), dtype=np.float64)

    early_taps = [
        (0.011, -0.55, 0.24),
        (0.017, 0.50, 0.21),
        (0.024, -0.35, 0.18),
        (0.031, 0.65, 0.15),
        (0.041, -0.72, 0.12),
        (0.049, 0.42, 0.10),
    ]
    for d_s, pan, amp in early_taps:
        idx = int(round(d_s * SR))
        if idx < n:
            gl, gr = pan_gains(pan)
            ir[idx, 0] += amp * gl
            ir[idx, 1] += amp * gr

    tail_l = RNG.normal(0.0, 1.0, n)
    tail_r = RNG.normal(0.0, 1.0, n)
    low_mid_l = apply_sos(tail_l, band_sos("bandpass", (210.0, 2600.0), order=2)) * np.exp(-t / 0.55)
    low_mid_r = apply_sos(tail_r, band_sos("bandpass", (210.0, 2600.0), order=2)) * np.exp(-t / 0.55)
    high_l = apply_sos(tail_l, band_sos("bandpass", (2600.0, 9200.0), order=2)) * np.exp(-t / 0.24)
    high_r = apply_sos(tail_r, band_sos("bandpass", (2600.0, 9200.0), order=2)) * np.exp(-t / 0.24)

    predelay_n = int(round(0.018 * SR))
    diff_env = np.ones(n, dtype=np.float64)
    diff_env[:predelay_n] = np.linspace(0.0, 1.0, predelay_n)
    diff_env *= smooth_edge(n, 0.005, 0.15)

    diff_l = (low_mid_l * 0.85 + high_l * 0.45) * diff_env
    diff_r = (low_mid_r * 0.85 + high_r * 0.45) * diff_env
    # Normalize diffuse tail so each channel sum-of-squares ~ 0.65 (clean realistic wet tail)
    ch_energy = 0.5 * (float(np.sum(diff_l ** 2)) + float(np.sum(diff_r ** 2)))
    if ch_energy > 1e-12:
        scale = math.sqrt(0.65 / ch_energy)
        ir[:, 0] += diff_l * scale
        ir[:, 1] += diff_r * scale

    return ir


def convolve_reverb(wet_bus: np.ndarray, ir: np.ndarray) -> np.ndarray:
    n = len(wet_bus)
    out = np.zeros((n, 2), dtype=np.float64)
    out[:, 0] = signal.fftconvolve(wet_bus[:, 0], ir[:, 0], mode="full")[:n]
    out[:, 1] = signal.fftconvolve(wet_bus[:, 1], ir[:, 1], mode="full")[:n]
    return out


# ---------------------------------------------------------------------------
# Sidechain Ducking & Fast Brickwall Limiter
# ---------------------------------------------------------------------------
def build_sidechain_gain(kick_times: list[float], depth_db: float = -4.5, release_s: float = 0.14) -> np.ndarray:
    """Generates a smooth ducking envelope triggered on kick hits."""
    env = np.ones(TOTAL_SAMPLES, dtype=np.float64)
    min_gain = 10.0 ** (depth_db / 20.0)
    att_n = int(round(0.004 * SR))
    rel_n = int(round(release_s * SR))
    duck_curve = np.ones(att_n + rel_n, dtype=np.float64)
    duck_curve[:att_n] = np.linspace(1.0, min_gain, att_n)
    duck_curve[att_n:] = min_gain + (1.0 - min_gain) * (
        1.0 - np.exp(-np.arange(rel_n) / (SR * release_s * 0.36))
    )
    duck_curve[att_n:] = np.minimum(
        1.0,
        duck_curve[att_n:] + (1.0 - duck_curve[att_n:]) * (np.linspace(0.0, 1.0, rel_n) ** 3),
    )

    for kt in kick_times:
        idx = int(round(kt * SR))
        if 0 <= idx < TOTAL_SAMPLES:
            end = min(TOTAL_SAMPLES, idx + len(duck_curve))
            seg_len = end - idx
            env[idx:end] = np.minimum(env[idx:end], duck_curve[:seg_len])
    return env


def lookahead_brickwall_limiter(
    sig: np.ndarray,
    ceiling: float,
    lookahead_s: float = 0.005,
    release_s: float = 0.075,
) -> np.ndarray:
    """Fast hybrid control-rate + sample-exact lookahead stereo peak limiter."""
    n = len(sig)
    la_n = max(1, int(round(lookahead_s * SR)))
    peak_lr = np.max(np.abs(sig), axis=1)

    padded = np.pad(peak_lr, (0, la_n), mode="constant")
    future_peak = maximum_filter1d(padded, size=la_n * 2 + 1, mode="constant")[:n]
    desired_gain = np.where(future_peak > ceiling, ceiling / np.maximum(future_peak, 1e-12), 1.0)

    # Smooth release on 1ms blocks (48 samples) -> 40,000 blocks for 40s (~2ms runtime!)
    step = 48
    n_blocks = (n + step - 1) // step
    pad_b = n_blocks * step - n
    dg_blocks = np.pad(desired_gain, (0, pad_b), constant_values=1.0).reshape(n_blocks, step).min(axis=1)

    alpha_rel = math.exp(-step / (release_s * SR))
    ctrl_gain = np.ones(n_blocks, dtype=np.float64)
    cur = 1.0
    for i in range(n_blocks):
        dg = dg_blocks[i]
        if dg < cur:
            cur = dg
        else:
            cur = dg + (cur - dg) * alpha_rel
        ctrl_gain[i] = cur

    x_blocks = np.arange(n_blocks, dtype=np.float64) * step
    x_full = np.arange(n, dtype=np.float64)
    smooth_gain = np.interp(x_full, x_blocks, ctrl_gain)
    # Clamp strictly to sample-level desired_gain so zero overshoot can escape
    gain = np.minimum(smooth_gain, desired_gain)

    limited = sig * gain[:, None]
    max_val = float(np.max(np.abs(limited)))
    if max_val > ceiling:
        limited *= ceiling / max_val
    return limited


# ---------------------------------------------------------------------------
# Full 40-Second Score Composition
# ---------------------------------------------------------------------------
def compose_score() -> np.ndarray:
    sub_bus = np.zeros((TOTAL_SAMPLES, 2), dtype=np.float64)
    drum_bus = np.zeros((TOTAL_SAMPLES, 2), dtype=np.float64)
    pad_bus = np.zeros((TOTAL_SAMPLES, 2), dtype=np.float64)
    music_bus = np.zeros((TOTAL_SAMPLES, 2), dtype=np.float64)
    sfx_bus = np.zeros((TOTAL_SAMPLES, 2), dtype=np.float64)
    wet_pre_vac = np.zeros((TOTAL_SAMPLES, 2), dtype=np.float64)
    wet_post_vac = np.zeros((TOTAL_SAMPLES, 2), dtype=np.float64)

    kick_times: list[float] = []

    def add_music(t_s: float, sig: np.ndarray, rev_send: float = 0.25) -> None:
        add_stereo(music_bus, t_s, sig)
        if rev_send > 0.0:
            target = wet_pre_vac if t_s < 29.75 else wet_post_vac
            add_stereo(target, t_s, sig * rev_send)

    def add_pad(t_s: float, sig: np.ndarray, rev_send: float = 0.35) -> None:
        add_stereo(pad_bus, t_s, sig)
        if rev_send > 0.0:
            target = wet_pre_vac if t_s < 29.75 else wet_post_vac
            add_stereo(target, t_s, sig * rev_send)

    def add_sfx(t_s: float, sig: np.ndarray, rev_send: float = 0.22) -> None:
        add_stereo(sfx_bus, t_s, sig)
        if rev_send > 0.0:
            target = wet_pre_vac if t_s < 29.75 else wet_post_vac
            add_stereo(target, t_s, sig * rev_send)

    # =======================================================================
    # ACT 1: HOOK (0.00s – 5.00s)
    # =======================================================================
    # 0.00s: Deep obsidian sub swell + crisp sonar ping
    add_stereo(sub_bus, 0.00, synth_sub_swell(root_hz=midi_to_hz(26), dur_s=4.75, peak_at_s=1.35, gain=0.28))
    add_sfx(0.00, synth_sonar_ping(freq_hz=1318.51, pan=0.06, gain=0.46), rev_send=0.44)

    add_pad(
        0.35,
        synth_analog_pad([50, 57, 64], dur_s=4.55, cutoff_start=300, cutoff_peak=1050, cutoff_end=480, attack_s=1.2, release_s=0.45, gain=0.14),
        rev_send=0.36,
    )

    # 0.30s, 1.80s, 3.20s: 3 crisp percussive kinetic impact ticks + subtle low thuds
    for t_hit, pan_h, p_sc in [(0.30, -0.22, 1.00), (1.80, 0.20, 1.07), (3.20, -0.10, 1.15)]:
        add_sfx(t_hit, synth_kinetic_impact_tick(pan=pan_h, pitch_scale=p_sc, gain=0.52), rev_send=0.22)

    # 4.20s–5.00s: Bandpass noise sweep riser into Brand Reveal
    add_sfx(4.20, synth_riser(0.80, f_start=280.0, f_end=6800.0, pitch_start=146.83, pitch_end=587.33, steepness=2.1, gain=0.42), rev_send=0.22)

    # =======================================================================
    # ACT 2: BRAND REVEAL (5.00s – 9.00s) — D minor obsidian chord + 120 BPM groove
    # =======================================================================
    add_stereo(sub_bus, 5.00, synth_sub_drop(root_hz=midi_to_hz(26), dur_s=2.0, start_hz=130.0, gain=0.50))

    add_pad(5.00, synth_analog_pad([38, 50, 57, 60, 64, 65], dur_s=2.05, cutoff_start=580, cutoff_peak=2300, cutoff_end=1200, attack_s=0.14, release_s=0.28, gain=0.24), rev_send=0.30)
    add_pad(7.00, synth_analog_pad([34, 46, 53, 57, 62], dur_s=1.05, cutoff_start=720, cutoff_peak=2100, cutoff_end=1250, attack_s=0.12, release_s=0.20, gain=0.23), rev_send=0.30)
    add_pad(8.00, synth_analog_pad([36, 48, 55, 60, 65], dur_s=0.98, cutoff_start=780, cutoff_peak=2500, cutoff_end=1500, attack_s=0.10, release_s=0.15, gain=0.23), rev_send=0.30)

    for beat_i in range(8):
        bt = 5.00 + beat_i * BEAT_S
        add_stereo(drum_bus, bt, synth_kick(dur_s=0.25, punch=1.05, gain=0.56))
        kick_times.append(bt)
        off_t = bt + 0.25
        hat_pan = -0.38 if beat_i % 2 == 0 else 0.38
        add_stereo(drum_bus, off_t, synth_hat(dur_s=0.075, decay_s=0.028, pan=hat_pan, gain=0.23))
        add_stereo(drum_bus, bt + 0.125, synth_hat(dur_s=0.04, decay_s=0.012, pan=-hat_pan * 1.3, gain=0.08))
        add_stereo(drum_bus, bt + 0.375, synth_hat(dur_s=0.04, decay_s=0.012, pan=hat_pan * 1.2, gain=0.09))
        if beat_i % 2 == 1:
            add_stereo(drum_bus, bt, synth_snare_snap(gain=0.27, width=0.5))

    add_stereo(sub_bus, 7.00, synth_bass_pluck(34, dur_s=0.95, cutoff_peak=540, cutoff_floor=120, gain=0.36))
    add_stereo(sub_bus, 8.00, synth_bass_pluck(36, dur_s=0.90, cutoff_peak=580, cutoff_floor=130, gain=0.36))

    # 8.50s–9.00s: Sweep riser into Act 3
    add_sfx(8.50, synth_riser(0.50, f_start=450.0, f_end=7800.0, pitch_start=293.66, pitch_end=587.33, steepness=2.2, gain=0.38), rev_send=0.22)

    # =======================================================================
    # ACT 3: PIXEL MATRIX ENGINE (9.00s – 15.00s)
    # =======================================================================
    add_pad(9.00, synth_analog_pad([50, 57, 60, 65], dur_s=2.0, cutoff_start=750, cutoff_peak=2400, cutoff_end=1300, attack_s=0.10, release_s=0.2, gain=0.19), rev_send=0.26)
    add_pad(11.00, synth_analog_pad([46, 53, 57, 62], dur_s=1.0, cutoff_start=800, cutoff_peak=2200, cutoff_end=1350, attack_s=0.08, release_s=0.15, gain=0.19), rev_send=0.26)
    add_pad(12.00, synth_analog_pad([43, 50, 58, 62, 65], dur_s=1.5, cutoff_start=900, cutoff_peak=2700, cutoff_end=1500, attack_s=0.06, release_s=0.2, gain=0.21), rev_send=0.26)
    add_pad(13.50, synth_analog_pad([45, 52, 55, 60, 64], dur_s=1.45, cutoff_start=950, cutoff_peak=2900, cutoff_end=1750, attack_s=0.06, release_s=0.18, gain=0.21), rev_send=0.26)

    arp_patterns = {
        0: [62, 69, 65, 72, 62, 69, 76, 72],
        1: [58, 65, 62, 69, 58, 65, 74, 69],
        2: [55, 62, 65, 70, 62, 67, 74, 70],
        3: [57, 64, 67, 72, 60, 67, 72, 76],
    }
    for step in range(48):
        st = 9.00 + step * SIXTEENTH_S
        prog = step / 47.0
        if step < 16:
            pat = arp_patterns[0]
        elif step < 24:
            pat = arp_patterns[1]
        elif step < 36:
            pat = arp_patterns[2]
        else:
            pat = arp_patterns[3]

        note = pat[step % len(pat)]
        if step >= 24 and step % 4 == 2:
            note += 12
        accent = 1.18 if step % 4 == 0 else (0.95 if step % 2 == 0 else 0.72)
        pan_arp = 0.48 * math.sin(step * 0.78)
        mod_idx = 2.4 + 1.9 * prog + (0.9 if step % 4 == 0 else 0.0)
        add_music(
            st,
            synth_fm_pluck(note, dur_s=0.14, mod_ratio=2.0, mod_index=mod_idx, mod_decay_s=0.032, amp_decay_s=0.065, pan=pan_arp, gain=0.25 * accent),
            rev_send=0.24,
        )

    for eighth_i in range(24):
        et = 9.00 + eighth_i * 0.25
        root = 38 if eighth_i < 8 else (34 if eighth_i < 12 else (31 if eighth_i < 18 else 33))
        bass_midi = root + (12 if eighth_i % 2 == 1 else 0)
        add_music(et, synth_bass_pluck(bass_midi, dur_s=0.22, cutoff_peak=1650.0 if eighth_i % 2 == 0 else 2000.0, gain=0.31), rev_send=0.06)

    for beat_i in range(12):
        bt = 9.00 + beat_i * BEAT_S
        add_stereo(drum_bus, bt, synth_kick(dur_s=0.24, punch=1.12, gain=0.58))
        kick_times.append(bt)
        if beat_i % 2 == 1:
            add_stereo(drum_bus, bt, synth_snare_snap(gain=0.36, width=0.72))
        for sub_i in range(4):
            ht = bt + sub_i * SIXTEENTH_S
            is_off = sub_i == 2
            h_pan = (-0.52 if beat_i % 2 == 0 else 0.52) if is_off else (0.28 * ((sub_i % 2) * 2 - 1))
            h_gain = 0.23 if is_off else (0.10 if sub_i == 0 else 0.13)
            add_stereo(drum_bus, ht, synth_hat(dur_s=0.06, decay_s=0.025 if is_off else 0.013, pan=h_pan, gain=h_gain))

    # 12.00s: Deep zoom-impact hit
    add_sfx(12.00, synth_zoom_impact(gain=0.60), rev_send=0.28)

    # 14.50s–15.00s: Riser into Act 4
    add_sfx(14.50, synth_riser(0.50, f_start=500.0, f_end=8200.0, pitch_start=349.23, pitch_end=698.46, steepness=2.2, gain=0.40), rev_send=0.22)

    # =======================================================================
    # ACT 4: VIDEO SET FLOW (15.00s – 21.00s) — Harmonic shift up a minor third (F major lift)
    # =======================================================================
    add_stereo(sub_bus, 15.00, synth_sub_drop(root_hz=midi_to_hz(29), dur_s=1.4, start_hz=118.0, gain=0.46))

    add_pad(15.00, synth_analog_pad([41, 53, 57, 60, 64, 67], dur_s=2.05, cutoff_start=900, cutoff_peak=2900, cutoff_end=1650, attack_s=0.10, release_s=0.25, gain=0.21), rev_send=0.30)
    add_pad(17.00, synth_analog_pad([38, 50, 57, 60, 65, 69], dur_s=2.05, cutoff_start=950, cutoff_peak=2800, cutoff_end=1700, attack_s=0.10, release_s=0.25, gain=0.21), rev_send=0.30)
    add_pad(19.00, synth_analog_pad([36, 48, 55, 60, 62, 69], dur_s=1.95, cutoff_start=1050, cutoff_peak=3200, cutoff_end=1950, attack_s=0.10, release_s=0.22, gain=0.21), rev_send=0.30)

    f_arp = [65, 72, 69, 76, 65, 72, 79, 76]
    dm_arp = [62, 69, 65, 72, 62, 69, 76, 72]
    c_arp = [60, 67, 64, 74, 60, 67, 76, 74]
    for step in range(48):
        st = 15.00 + step * SIXTEENTH_S
        pat = f_arp if step < 16 else (dm_arp if step < 32 else c_arp)
        note = pat[step % 8]
        accent = 1.05 if step % 4 == 0 else 0.72
        add_music(
            st,
            synth_fm_pluck(note, dur_s=0.15, mod_ratio=3.0 if step % 2 == 0 else 2.0, mod_index=2.4, mod_decay_s=0.035, amp_decay_s=0.072, pan=-0.42 * math.cos(step * 0.7), gain=0.20 * accent),
            rev_send=0.24,
        )

    for eighth_i in range(24):
        et = 15.00 + eighth_i * 0.25
        root = 41 if eighth_i < 8 else (38 if eighth_i < 16 else 36)
        add_music(et, synth_bass_pluck(root + (12 if eighth_i % 2 == 1 else 0), dur_s=0.22, cutoff_peak=1750.0, gain=0.30), rev_send=0.06)

    for beat_i in range(12):
        bt = 15.00 + beat_i * BEAT_S
        add_stereo(drum_bus, bt, synth_kick(dur_s=0.24, punch=1.05, gain=0.56))
        kick_times.append(bt)
        if beat_i % 2 == 1:
            add_stereo(drum_bus, bt, synth_snare_snap(gain=0.34, width=0.7))
        for sub_i in range(4):
            ht = bt + sub_i * SIXTEENTH_S
            is_off = sub_i == 2
            add_stereo(drum_bus, ht, synth_hat(dur_s=0.06, decay_s=0.024 if is_off else 0.012, pan=0.48 if is_off else -0.35, gain=0.22 if is_off else 0.11))

    # 15.20s, 15.53s, 15.86s, 16.20s: 4 crisp tactile snap clicks
    for s_t, s_pan, s_freq in [(15.20, -0.48, 1950.0), (15.53, -0.16, 2180.0), (15.86, 0.16, 2420.0), (16.20, 0.48, 2700.0)]:
        add_sfx(s_t, synth_tactile_snap(pan=s_pan, freq_hz=s_freq, gain=0.52), rev_send=0.18)

    # 17.50s–19.00s: Futuristic laser scan shimmer
    add_sfx(17.50, synth_laser_scan(dur_s=1.50, gain=0.32), rev_send=0.26)

    # 19.20s–20.00s: 4 ascending verified lock chimes
    for c_t, c_midi, c_pan in [(19.20, 77, -0.36), (19.45, 81, -0.12), (19.70, 84, 0.12), (19.95, 89, 0.36)]:
        add_music(c_t, synth_fm_bell(c_midi, dur_s=0.95, pan=c_pan, gain=0.27, brightness=1.22), rev_send=0.38)

    # 20.50s–21.00s: Riser into Act 5
    add_sfx(20.50, synth_riser(0.50, f_start=480.0, f_end=7600.0, pitch_start=261.63, pitch_end=587.33, steepness=2.2, gain=0.38), rev_send=0.22)

    # =======================================================================
    # ACT 5: OBSIDIAN UI & PROFILES (21.00s – 27.00s) — Sleek hypnotic glassy pluck groove
    # =======================================================================
    add_pad(21.00, synth_analog_pad([38, 50, 57, 60, 64], dur_s=2.05, cutoff_start=560, cutoff_peak=1650, cutoff_end=920, attack_s=0.14, release_s=0.28, gain=0.18), rev_send=0.32)
    add_pad(23.00, synth_analog_pad([43, 55, 58, 62, 65], dur_s=2.05, cutoff_start=600, cutoff_peak=1750, cutoff_end=980, attack_s=0.14, release_s=0.28, gain=0.18), rev_send=0.32)
    add_pad(25.00, synth_analog_pad([45, 52, 57, 62, 64], dur_s=1.95, cutoff_start=650, cutoff_peak=2000, cutoff_end=1150, attack_s=0.14, release_s=0.25, gain=0.18), rev_send=0.32)

    pluck_offsets = [0.00, 0.375, 0.750, 1.00, 1.250, 1.625, 1.875]
    bar_notes = [
        [62, 69, 76, 72, 69, 74, 72],
        [67, 74, 77, 70, 74, 79, 74],
        [64, 69, 76, 74, 69, 76, 81],
    ]
    for bar_i in range(3):
        bar_t = 21.00 + bar_i * 2.00
        for off_t, n_midi in zip(pluck_offsets, bar_notes[bar_i]):
            pan_p = 0.45 * math.sin(off_t * 3.1 + bar_i)
            add_music(
                bar_t + off_t,
                synth_fm_pluck(n_midi, dur_s=0.36, mod_ratio=3.0, mod_index=2.1, mod_decay_s=0.04, amp_decay_s=0.14, pan=pan_p, detune_cents=5.0, gain=0.26),
                rev_send=0.32,
            )

    for bar_i, root_m in enumerate([38, 43, 45]):
        bt0 = 21.00 + bar_i * 2.00
        for sub_off in [0.0, 0.75, 1.00, 1.50]:
            add_music(bt0 + sub_off, synth_bass_pluck(root_m, dur_s=0.40, cutoff_peak=720.0, cutoff_floor=125.0, gain=0.29), rev_send=0.05)

    for beat_i in range(12):
        bt = 21.00 + beat_i * BEAT_S
        add_stereo(drum_bus, bt, synth_kick(dur_s=0.24, punch=0.92, gain=0.52))
        kick_times.append(bt)
        if beat_i % 2 == 1:
            add_stereo(drum_bus, bt, synth_snare_snap(gain=0.25, width=0.6))
        add_stereo(drum_bus, bt + 0.25, synth_hat(dur_s=0.06, decay_s=0.024, pan=0.45 if beat_i % 2 == 0 else -0.45, gain=0.19))
        add_stereo(drum_bus, bt + 0.375, synth_hat(dur_s=0.035, decay_s=0.011, pan=-0.3 if beat_i % 2 == 0 else 0.3, gain=0.09))

    # 21.80s, 22.60s, 23.40s: Crisp UI interaction clicks
    for ui_t, ui_pan, ui_f in [(21.80, -0.32, 3150.0), (22.60, 0.28, 3450.0), (23.40, -0.08, 3800.0)]:
        add_sfx(ui_t, synth_ui_click(pan=ui_pan, pitch_hz=ui_f, gain=0.52), rev_send=0.16)

    # 24.00s: Smooth wide card-fan whoosh (peaking right at 24.00s)
    add_sfx(23.80, synth_card_fan_whoosh(dur_s=0.84, peak_ratio=0.238, gain=0.48), rev_send=0.26)

    # 26.50s–27.00s: Riser into Act 6
    add_sfx(26.50, synth_riser(0.50, f_start=450.0, f_end=7800.0, pitch_start=220.0, pitch_end=587.33, steepness=2.3, gain=0.40), rev_send=0.20)

    # =======================================================================
    # ACT 6: PROOF & SHA-256 LOCK (27.00s – 33.00s)
    # =======================================================================
    add_pad(27.00, synth_analog_pad([45, 52, 57, 64], dur_s=2.73, cutoff_start=550, cutoff_peak=3400, cutoff_end=3600, attack_s=0.25, release_s=0.03, gain=0.20), rev_send=0.22)

    pulse_times = [27.00, 27.50, 28.00, 28.375, 28.75, 29.00, 29.25, 29.4375, 29.60]
    for p_idx, pt in enumerate(pulse_times):
        prog = p_idx / max(1, len(pulse_times) - 1)
        add_stereo(sub_bus, pt, synth_bass_pluck(33 + (7 if prog > 0.6 else 0), dur_s=0.24, cutoff_peak=400 + 750 * prog, cutoff_floor=95, gain=0.35 + 0.12 * prog))
        add_stereo(drum_bus, pt, synth_kick(dur_s=0.20, punch=0.85 + 0.4 * prog, gain=0.48 + 0.14 * prog))
        kick_times.append(pt)

    add_sfx(27.00, synth_hex_scrambler_stream(dur_s=2.72, gain=0.39), rev_send=0.14)
    add_sfx(27.80, synth_riser(1.94, f_start=320.0, f_end=9200.0, pitch_start=220.0, pitch_end=880.0, steepness=2.6, gain=0.40), rev_send=0.12)

    # 30.00s EXACT: Euphoric Verified Mint harmonic drop + shimmering bell/chord + deep sub punch!
    add_stereo(sub_bus, 30.00, synth_sub_drop(root_hz=midi_to_hz(29), dur_s=2.4, start_hz=150.0, gain=0.64))
    add_pad(30.00, synth_analog_pad([41, 53, 57, 60, 64, 67, 69], dur_s=1.80, cutoff_start=1350, cutoff_peak=4600, cutoff_end=2600, attack_s=0.020, release_s=0.25, gain=0.29), rev_send=0.36)
    add_pad(31.50, synth_analog_pad([43, 55, 59, 62, 67, 71], dur_s=1.50, cutoff_start=1650, cutoff_peak=4400, cutoff_end=2500, attack_s=0.05, release_s=0.22, gain=0.26), rev_send=0.34)

    for bell_midi, b_pan, b_amp in [(77, -0.55, 0.24), (81, 0.45, 0.22), (84, -0.20, 0.22), (88, 0.62, 0.18), (91, 0.0, 0.16)]:
        add_music(30.00, synth_fm_bell(bell_midi, dur_s=2.1, pan=b_pan, gain=b_amp, brightness=1.30), rev_send=0.45)

    for beat_i in range(6):
        bt = 30.00 + beat_i * BEAT_S
        add_stereo(drum_bus, bt, synth_kick(dur_s=0.25, punch=1.20, gain=0.64))
        kick_times.append(bt)
        if beat_i % 2 == 1:
            add_stereo(drum_bus, bt, synth_snare_snap(gain=0.36, width=0.75))
        for sub_i in range(4):
            ht = bt + sub_i * SIXTEENTH_S
            is_off = sub_i == 2
            add_stereo(drum_bus, ht, synth_hat(dur_s=0.06, decay_s=0.026 if is_off else 0.012, pan=-0.5 if is_off else 0.35, gain=0.22 if is_off else 0.11))

    # 30.50s, 31.00s, 31.50s: 3 crisp pop accents for 6/6, 4/4, 500/500 KPI cards
    for kpi_t, kpi_midi, kpi_pan in [(30.50, 84, -0.38), (31.00, 88, 0.0), (31.50, 91, 0.38)]:
        add_sfx(kpi_t, synth_kpi_pop(kpi_midi, pan=kpi_pan, gain=0.45), rev_send=0.26)

    # =======================================================================
    # ACT 7: CLIMAX MONTAGE (33.00s – 35.50s)
    # =======================================================================
    climax_chords = [
        (33.00, 26, [50, 57, 62, 65]),
        (33.50, 29, [53, 60, 65, 69]),
        (34.00, 31, [55, 62, 67, 70]),
        (34.50, 33, [57, 64, 69, 74]),
    ]
    for c_t, root_m, stab_midis in climax_chords:
        add_stereo(drum_bus, c_t, synth_kick(dur_s=0.26, punch=1.26, gain=0.68))
        kick_times.append(c_t)
        add_stereo(drum_bus, c_t, synth_snare_snap(gain=0.42, width=0.85))
        add_stereo(sub_bus, c_t, synth_sub_drop(root_hz=midi_to_hz(root_m), dur_s=0.46, start_hz=125.0, gain=0.50))
        add_pad(c_t, synth_analog_pad(stab_midis, dur_s=0.46, cutoff_start=2600, cutoff_peak=5200, cutoff_end=1900, attack_s=0.012, release_s=0.14, gain=0.31), rev_send=0.30)
        for s_i in range(1, 4):
            add_stereo(drum_bus, c_t + s_i * SIXTEENTH_S, synth_hat(dur_s=0.055, decay_s=0.02, pan=-0.45 if s_i % 2 else 0.45, gain=0.18))

    # 34.75s–35.50s: Steep cinematic sweep riser
    add_sfx(34.75, synth_riser(0.75, f_start=300.0, f_end=9600.0, pitch_start=146.83, pitch_end=880.0, steepness=2.7, gain=0.44), rev_send=0.20)

    # =======================================================================
    # ACT 8: FINALE & CTA (35.50s – 40.00s)
    # =======================================================================
    add_stereo(sub_bus, 35.50, synth_sub_drop(root_hz=midi_to_hz(26), dur_s=3.6, start_hz=140.0, gain=0.62))
    add_pad(
        35.50,
        synth_analog_pad([38, 50, 57, 62, 64, 66, 69], dur_s=4.30, cutoff_start=1500, cutoff_peak=3600, cutoff_end=640, attack_s=0.035, release_s=1.55, detune_cents=12.0, gain=0.20),
        rev_send=0.40,
    )

    # 35.75s, 36.15s, 36.60s, 37.15s: 4-note crystalline glass signoff motif w/ stereo ping-pong reflections
    motif_notes = [
        (35.75, 74, -0.35),
        (36.15, 76, 0.35),
        (36.60, 81, -0.22),
        (37.15, 86, 0.08),
    ]
    for m_t, m_midi, m_pan in motif_notes:
        add_music(m_t, synth_fm_bell(m_midi, dur_s=2.1, pan=m_pan, gain=0.21, brightness=1.20), rev_send=0.44)
        taps = [
            (0.25, -m_pan * 1.4 if abs(m_pan) > 0.15 else -0.65, 0.28),
            (0.50, m_pan * 1.3 if abs(m_pan) > 0.15 else 0.65, 0.15),
            (0.75, -0.58 if m_pan >= 0 else 0.58, 0.08),
        ]
        for d_off, r_pan, r_amp in taps:
            add_music(m_t + d_off, synth_fm_bell(m_midi, dur_s=1.4, pan=r_pan, gain=0.21 * r_amp, brightness=0.85), rev_send=0.34)

    # =======================================================================
    # Mixing, Sidechain, Vacuum Gate, Reverb & Mastering
    # =======================================================================
    sc_pad = build_sidechain_gain(kick_times, depth_db=-4.5, release_s=0.145)
    sc_music = build_sidechain_gain(kick_times, depth_db=-2.8, release_s=0.11)
    pad_bus *= sc_pad[:, None]
    music_bus *= sc_music[:, None]

    vac_start = int(round(29.75 * SR))
    vac_end = int(round(30.00 * SR))
    fade_pre = int(round(0.015 * SR))

    ir = build_obsidian_reverb_ir(dur_s=1.65)
    rev_pre = convolve_reverb(wet_pre_vac, ir)
    rev_post = convolve_reverb(wet_post_vac, ir)

    rev_pre[vac_start - fade_pre : vac_start] *= np.linspace(1.0, 0.0, fade_pre)[:, None]
    rev_pre[vac_start:] = 0.0

    master = sub_bus + drum_bus + pad_bus + music_bus + sfx_bus + rev_pre + rev_post

    # Exact clean vacuum [29.75s, 30.00s)
    master[vac_start - fade_pre : vac_start] *= np.linspace(1.0, 0.0, fade_pre)[:, None]
    master[vac_start:vac_end] = 0.0

    # Smooth musical tail fade cleanly to zero at 40.00s
    tail_fade_start = int(round(38.45 * SR))
    tail_fade_end = int(round(39.92 * SR))
    tail_len = tail_fade_end - tail_fade_start
    tail_win = 0.5 * (1.0 + np.cos(np.pi * np.linspace(0.0, 1.0, tail_len))) ** 1.25
    master[tail_fade_start:tail_fade_end] *= tail_win[:, None]
    master[tail_fade_end:] = 0.0

    start_fade_n = int(round(0.005 * SR))
    master[:start_fade_n] *= np.linspace(0.0, 1.0, start_fade_n)[:, None]

    # Mastering EQ Chain: 24 Hz HPF + sub discipline + low-mid cleanup + crystalline presence shelf
    master = apply_sos(master, band_sos("highpass", 24.0, order=2))
    master = apply_sos(master, biquad_eq_sos("lowshelf", 55.0, q=0.707, gain_db=-2.2))
    master = apply_sos(master, biquad_eq_sos("peaking", 230.0, q=1.0, gain_db=-1.6))
    master = apply_sos(master, biquad_eq_sos("highshelf", 2200.0, q=0.707, gain_db=2.6))
    master[vac_start:vac_end] = 0.0
    master[tail_fade_end:] = 0.0

    # Gentle analog soft-saturation glue (warmth with preserved crest factor)
    drive = 1.05
    master = np.tanh(master * drive) / math.tanh(drive)

    # Scale so tallest peaks kiss ~ +1.0 dB above -1.0 dBFS ceiling, then brickwall-limit cleanly
    cur_peak = float(np.max(np.abs(master)))
    if cur_peak > 1e-9:
        master *= (TARGET_PEAK_AMP * 1.12) / cur_peak
    master = lookahead_brickwall_limiter(master, ceiling=TARGET_PEAK_AMP, lookahead_s=0.005, release_s=0.075)

    final_peak = float(np.max(np.abs(master)))
    if final_peak > 1e-9:
        master *= TARGET_PEAK_AMP / final_peak

    master[vac_start:vac_end] = 0.0
    master[tail_fade_end:] = 0.0
    return master


def export_wav(audio: np.ndarray, out_path: Path) -> None:
    out_path.parent.mkdir(parents=True, exist_ok=True)
    scaled = audio * 32767.0
    active = np.abs(audio) > 1e-6
    dither = (RNG.uniform(-0.5, 0.5, audio.shape) + RNG.uniform(-0.5, 0.5, audio.shape)) * active
    pcm = np.clip(np.rint(scaled + dither), -32768, 32767).astype("<i2")

    with wave.open(str(out_path), "wb") as wf:
        wf.setnchannels(CHANNELS)
        wf.setsampwidth(2)
        wf.setframerate(SR)
        wf.writeframes(pcm.tobytes())


def main() -> None:
    out_path = Path(__file__).resolve().parents[1] / "public" / "assets" / "soundtrack.wav"
    audio = compose_score()
    export_wav(audio, out_path)

    peak_amp = float(np.max(np.abs(audio)))
    peak_db = 20.0 * math.log10(max(peak_amp, 1e-12))
    rms_amp = float(np.sqrt(np.mean(audio ** 2)))
    rms_db = 20.0 * math.log10(max(rms_amp, 1e-12))
    vac_slice = audio[int(round(29.75 * SR)) : int(round(30.00 * SR))]
    vac_peak = float(np.max(np.abs(vac_slice)))
    print(f"Wrote: {out_path}")
    print(f"Frames: {len(audio)} ({len(audio)/SR:.3f}s), SR: {SR}, Channels: {audio.shape[1]}")
    print(f"Peak: {peak_amp:.5f} ({peak_db:.2f} dBFS), RMS: {rms_amp:.5f} ({rms_db:.2f} dBFS)")
    print(f"Vacuum [29.75s-30.00s) max abs: {vac_peak:.8f}")


if __name__ == "__main__":
    main()
