"""Mix the seven recorded Turkish lines into the original stereo score."""

import json
from pathlib import Path
import tempfile

import numpy as np
from scipy import ndimage, signal
from scipy.io import wavfile

from launch_score import DURATION, RATE, render_score


VOICE = Path(__file__).resolve().parent / "voice"


def mix(soundtrack_path):
    with tempfile.TemporaryDirectory(prefix="reliquary-synth-") as tmp:
        music_path = Path(tmp) / "music.wav"
        render_score(music_path)
        rate, pcm = wavfile.read(music_path)
    if rate != RATE or pcm.shape != (DURATION * RATE, 2):
        raise ValueError("Unexpected instrumental master format")
    music = pcm.astype(np.float64) / 32768
    narration = np.zeros(len(music))
    duck = np.zeros(len(music))
    highpass = signal.butter(2, 72, btype="highpass", fs=RATE, output="sos")
    for cue in json.loads((VOICE / "cues.json").read_text(encoding="utf-8")):
        rate, pcm = wavfile.read(VOICE / cue["file"])
        if rate != RATE or pcm.ndim != 1 or pcm.dtype != np.int16:
            raise ValueError(f'Unexpected narration format in {cue["file"]}')
        voice = signal.sosfilt(highpass, pcm.astype(np.float64) / 32768)
        power = np.maximum(1e-10, ndimage.uniform_filter1d(voice**2, RATE//40))
        voice *= np.minimum(1, (np.sqrt(power) / .15)**-.53)
        active = power > power.max() * .015
        voice *= .167 / np.sqrt(np.mean(voice[active]**2))
        start = round(cue["start"] * RATE)
        end = start + len(voice)
        narration[start:end] += voice
        # Lower the centre for the whole phrase. The sides and the sub-bass
        # carry the hook through the gaps between words without pumping.
        lead, tail = min(start, round(.12*RATE)), min(len(duck)-end, round(.34*RATE))
        env = np.r_[np.sin(np.linspace(0, np.pi/2, lead))**2, np.ones(len(voice)),
                    np.cos(np.linspace(0, np.pi/2, tail))**2]
        region = slice(start-lead,end+tail)
        duck[region] = np.maximum(duck[region],env)
    mid = music.mean(axis=1)
    side = (music[:,0]-music[:,1])*.5
    presence = signal.sosfiltfilt(
        signal.butter(2,(420,4800),btype="bandpass",fs=RATE,output="sos"),mid)
    mid = mid * 10**(-4.6/20*duck) - .18*duck*presence
    side *= 10**(-2.2/20*duck)
    stereo = np.column_stack([mid+side+narration,mid-side+narration])
    # A linked peak limiter preserves stereo position at coincident drum/voice transients.
    peak = ndimage.maximum_filter1d(np.abs(stereo).max(axis=1),round(.008*RATE))
    gain = np.minimum(1,.845/np.maximum(peak,1e-8))
    gain = np.minimum(gain, ndimage.gaussian_filter1d(gain[::96],5).repeat(96)[:len(gain)])
    stereo *= gain[:,None] * .92
    wavfile.write(soundtrack_path,RATE,np.rint(stereo * 32767).astype("<i2"))


if __name__ == "__main__":
    import argparse

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    mix(parser.parse_args().output)
