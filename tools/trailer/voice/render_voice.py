"""Regenerate the seven Turkish narration cues on CPU using EMA Lightning 1.1.2."""

import json
import wave
from pathlib import Path

import numpy as np
import torch
from ema_lightning.api import EMA
from ema_lightning.decoder import load_decoder
from ema_lightning.frontend import Frontend
from ema_lightning.model import load_acoustic
from huggingface_hub import hf_hub_download
from scipy.signal import butter, sosfiltfilt


HERE = Path(__file__).resolve().parent
RATE = 48_000
REVISION = "e7c96f2fc0ba843cd0f86e02786655bb56f50df8"
SPEEDS = (0.85, 0.87, 0.89, 0.84, 0.93, 0.89, 0.86)


def weights(name):
    return hf_hub_download("canberkkkkkk/ema-lightning", name, revision=REVISION, token=False)


def take(synth, phrase, speed):
    raw = synth.say(phrase, speed=speed, seed=24).audio.astype(np.float64)
    active = np.flatnonzero(np.abs(raw) > 0.003)
    audio = raw[max(0, active[0] - 1000):min(len(raw), active[-1] + 1700)]
    audio = sosfiltfilt(butter(2, 65, fs=RATE, btype="highpass", output="sos"), audio)
    audio[:120] *= np.linspace(0, 1, 120)
    audio[-320:] *= np.linspace(1, 0, 320)
    return audio


def main():
    torch.set_num_threads(3)
    torch.set_num_interop_threads(1)
    device = torch.device("cpu")
    acoustic = load_acoustic(weights("ema.pt"), device)
    decoder = load_decoder(weights("decoder.pt"), device)
    synth = EMA._from_parts(acoustic, decoder, Frontend(acoustic.vocab), device)
    cues = json.loads((HERE / "cues.json").read_text(encoding="utf-8"))
    for cue, speed in zip(cues, SPEEDS, strict=True):
        # Spell the platform name as spoken by a Turkish narrator.
        text = cue["text"].replace("YouTube", "Yutup")
        phrases = text.replace(". ", ".|").split("|")
        pause = 0.36 if cue["file"] == "07.wav" else 0.18
        parts = []
        for phrase in phrases:
            if parts:
                parts.append(np.zeros(round(pause * RATE)))
            parts.append(take(synth, phrase, speed))
        audio = np.concatenate(parts)
        audio *= 0.82 / np.max(np.abs(audio))
        with wave.open(str(HERE / cue["file"]), "wb") as output:
            output.setparams((1, 2, RATE, 0, "NONE", ""))
            output.writeframes(np.rint(audio * 32767).astype("<i2").tobytes())


if __name__ == "__main__":
    main()
