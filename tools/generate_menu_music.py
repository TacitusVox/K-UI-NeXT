#!/usr/bin/env python3
"""Generate the menu rotation's PCM recordings.

These are the five independently authored original K-UI loops and Harbor
Lights, K-UI NeXT's own one-minute piece. --adpcm and --ogg encode directly
from the original recordings.
"""
# SPDX-License-Identifier: GPL-3.0-only
import argparse
import hashlib
import importlib.util
from pathlib import Path
import shutil
import struct
import subprocess
import wave

ROOT = Path(__file__).resolve().parents[1]
# Pinned encoder settings for the committed resources/music/*.ogg. Bitexact
# output omits version strings and uses a fixed stream serial, so the same
# FFmpeg/libvorbis build reproduces the recorded bytes.
OGG_QUALITY = 5
OGG_OPTIONS = ("-map_metadata", "-1", "-fflags", "+bitexact", "-flags:a", "+bitexact",
               "-c:a", "libvorbis", "-q:a", str(OGG_QUALITY))


def encode_ogg(wav, ogg):
    ffmpeg = shutil.which("ffmpeg")
    if not ffmpeg:
        raise SystemExit("--ogg requires ffmpeg built with libvorbis")
    subprocess.run([ffmpeg, "-v", "error", "-y", "-i", str(wav), *OGG_OPTIONS, str(ogg)], check=True)
    data = ogg.read_bytes()
    print(f"{ogg}: Ogg Vorbis q{OGG_QUALITY}, {len(data):,} bytes, sha256 {hashlib.sha256(data).hexdigest()}")


def aica_loop(pcm):
    """Encode signed little-endian PCM16 for continuous Yamaha ADPCM playback."""
    # Two samples per byte. Drop one trailing sample on odd recordings.
    frames = len(pcm) // 4 * 2
    if frames < 1024:
        raise ValueError("Recording is too short for the loop fades")
    output = bytearray(frames // 2)
    history, step = 0, 127
    scale = (230, 230, 230, 230, 307, 409, 512, 614)
    # Fade in and out, then give the predictor 64 silent samples to settle.
    for i, (sample,) in enumerate(struct.iter_unpack('<h', memoryview(pcm)[:2 * (frames - 64)])):
        if i < 128 or i >= frames - 256:
            gain = min(i, max(0, frames - 128 - i))
            magnitude = abs(sample) * gain // 128
            sample = -magnitude if sample < 0 else magnitude
        error = sample - history
        level = min(7, abs(error) * 4 // step)
        # Avoid differences between decoders that clip the delta and those
        # that clip only the reconstructed sample.
        while (delta := (2 * level + 1) * step // 8) > 32767:
            level -= 1
        history = max(-32768, min(32767, history + (-delta if error < 0 else delta)))
        step = max(127, min(24576, scale[level] * step // 256))
        code = level | (8 if error < 0 else 0)
        output[i // 2] |= code << (4 * (i % 2))  # Earlier sample is low.

    # The AICA keeps prediction state across a loop. At step 127, nibbles
    # A,4,1,B contribute -79,+142,+57,-119 and restore the step. Reverse
    # their signs for -1. Fill the rest with zero-sum pairs.
    if step != 127 or abs(history) > 16:
        raise ValueError("ADPCM predictor did not settle at the loop boundary")
    correction = b'\xc2\x39' if history > 0 else b'\x4a\xb1'
    output[-32:] = (correction * abs(history)).ljust(32, b'\x80')
    return output


def encode_adpcm(wav, destination):
    with wave.open(str(wav), 'rb') as source:
        if source.getparams()[:3] != (1, 2, 22050):
            raise ValueError(f"{wav}: expected mono 22050 Hz PCM16")
        payload = aica_loop(source.readframes(source.getnframes()))
    size = len(payload)
    padding = b'\0' * (size % 2)
    header = (struct.pack('<4sI4s', b'RIFF', 50 + size + len(padding), b'WAVE')
              + struct.pack('<4sIHHIIHHH', b'fmt ', 18, 0x20, 1, 22050, 11025, 1, 4, 0)
              + struct.pack('<4sII', b'fact', 4, size * 2)
              + struct.pack('<4sI', b'data', size))
    data = header + payload + padding
    destination.write_bytes(data)
    print(f"{destination}: Yamaha ADPCM, {len(data):,} bytes, sha256 {hashlib.sha256(data).hexdigest()}")


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--directory', type=Path, default=ROOT / 'resources/music')
    parser.add_argument('--ogg', action='store_true',
                        help='also write the legacy .ogg beside each WAV (needs ffmpeg/libvorbis)')
    parser.add_argument('--adpcm', action='store_true',
                        help='also write the bundled Yamaha ADPCM recordings as *-aica.wav')
    args = parser.parse_args()
    module = load('original_kui_music', ROOT / 'resources/music/original_generator.py')
    demo = load('kui_music_demo', ROOT / 'tools/generate_music_demo.py')
    paths = []
    for index, name in enumerate(module.TRACKS):
        pcm = module.compose() if index == 0 else module.synthwave(index - 1)
        module.write_track(args.directory / name, pcm)
        paths.append(args.directory / name)
    # Harbor Lights joined the rotation after 1.5, as the sixth song.
    paths.append(demo.write_wav(args.directory / demo.FILENAME))
    print(f'{paths[-1]}: {demo.SECONDS}s, mono PCM16, {demo.RATE}Hz, {paths[-1].stat().st_size:,} bytes')
    if args.adpcm:
        for path in paths:
            encode_adpcm(path, path.with_name(path.stem + '-aica.wav'))
    if args.ogg:
        for path in paths:
            encode_ogg(path, path.with_suffix('.ogg'))

if __name__ == '__main__':
    main()
