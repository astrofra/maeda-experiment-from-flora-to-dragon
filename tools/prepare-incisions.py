#!/usr/bin/env python3
"""Rebuild the three mono PCM8 samples from the Freesound files with FFmpeg."""
from array import array
import math
from pathlib import Path
import subprocess
import sys
import wave

AUDIO = Path(__file__).resolve().parents[1] / 'audio'
RATE = 32000
LEAD = RATE * 2 // 1000
# Start of the main metallic transient in the decoded source, in milliseconds.
# Each strike has a different lead-in. Align the strike, not the waveform peak.
STRIKES = (
    ('588276__marchelonia__unsheathe-sword-anime-like.wav', 485.5, 'unsheathe.wav'),
    ('456658__ethanchase7744__samurai-sword.mp3', 80.5, 'samurai.wav'),
    ('215033__taira-komori__katana1.mp3', 48.5, 'katana.wav'),
)


def prepare(source, attack_ms, name):
    samples = array('f')
    samples.frombytes(subprocess.check_output([
        'ffmpeg', '-v', 'error', '-i', str(AUDIO / source), '-ac', '1',
        '-af', f'highpass=f=140,aresample={RATE}', '-f', 'f32le', 'pipe:1'
    ]))
    if sys.byteorder != 'little':
        samples.byteswap()
    samples = samples[round(attack_ms * RATE / 1000) - LEAD:]
    # Match the first 10 ms of the strike while retaining peak headroom.
    attack = samples[LEAD:LEAD + RATE // 100]
    rms = math.sqrt(sum(x * x for x in attack) / len(attack))
    gain = min(.23 / rms, .85 / max(map(abs, samples)))
    for length, start, step in [(LEAD, 0, 1), (RATE // 20, -1, -1)]:
        for i in range(length):
            samples[start + step * i] *= math.sin(math.pi / 2 * i / length) ** 2
    pcm = bytes(128 + round(x * gain * 127) for x in samples)
    if len(pcm) % 2:
        pcm += b'\x80'
    with wave.open(str(AUDIO / 'pcm8' / name), 'wb') as out:
        out.setparams((1, 1, RATE, 0, 'NONE', 'not compressed'))
        out.writeframes(pcm)
    print(f'{name}  {len(pcm) / RATE:.3f} s  attack at frame {LEAD}')


if __name__ == '__main__':
    (AUDIO / 'pcm8').mkdir(exist_ok=True)
    for strike in STRIKES:
        prepare(*strike)
