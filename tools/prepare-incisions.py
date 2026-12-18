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
# Source, first contact (ms), reference impact for level matching (ms), output.
# The unsheathing starts with a scrape before the louder metallic impact.
STRIKES = (
    ('588276__marchelonia__unsheathe-sword-anime-like.wav', 394.75, 485.5, 'unsheathe.wav'),
    ('456658__ethanchase7744__samurai-sword.mp3', 80.5, 80.5, 'samurai.wav'),
    ('215033__taira-komori__katana1.mp3', 48.5, 48.5, 'katana.wav'),
)


def prepare(source, contact_ms, impact_ms, name):
    samples = array('f')
    samples.frombytes(subprocess.check_output([
        'ffmpeg', '-v', 'error', '-i', str(AUDIO / source), '-ac', '1',
        '-af', f'highpass=f=140,aresample={RATE}', '-f', 'f32le', 'pipe:1'
    ]))
    if sys.byteorder != 'little':
        samples.byteswap()
    trim = round(contact_ms * RATE / 1000) - LEAD
    impact = round(impact_ms * RATE / 1000) - trim
    samples = samples[trim:]
    # Keep gain tied to the 10 ms impact even when restoring earlier sound.
    attack = samples[impact:impact + RATE // 100]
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
    print(f'{name}  {len(pcm) / RATE:.3f} s  contact at frame {LEAD}, impact at {impact}')


if __name__ == '__main__':
    (AUDIO / 'pcm8').mkdir(exist_ok=True)
    for strike in STRIKES:
        prepare(*strike)
