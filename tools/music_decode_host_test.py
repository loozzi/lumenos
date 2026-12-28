#!/usr/bin/env python3
"""Decode synthetic PCM fixtures through the firmware's FLAC/WAV/MP3 file entry point."""
import base64
from pathlib import Path
import struct
import subprocess
import tempfile
import wave

ROOT = Path(__file__).resolve().parents[1]
CODEC = ROOT / "components/music_codecs"
# Three explicit stereo PCM24 frames encoded as native FLAC, with no audio recording.
STEREO_FLAC = base64.b64decode(
    "ZkxhQwAAACISABIAAAAeAAAeCsRDcAAAAAOtNZYBes/kAueumvRyR5JohAAALg0AAABM"
    "YXZmNjAuMTYuMTAwAQAAABUAAABlbmNvZGVyPUxhdmY2MC4xNi4xMDD/+GmMAAKzAgAA"
    "AP///4AAAAL////gAAAvZP4AOl0="
)

# A synthetic 8 kHz mono impulse pair encoded as MP3.
MONO_MP3 = base64.b64decode(
    "/+MYxAAL0AcnGAgAAoiIiIAAYDADB8HwfB8EAQBAEATB8HwfB8EAQBAEATB8Hwff///5QE"
    "AQOf//8uD6Ff/9trbkFBQUEgoK/+MYxAsMIAMSQAAAAwoKFBQUFBIKCgoKFBQUFBIKCgoL"
    "CCgoKCQUFBQUKCgoKKgoKCk1TEFNRTMuMTAwVVVVVVVVVVVVVVVV/+MYxBUAAANIAAAAAF"
    "VVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVV"
    "VVVVVVVV/+MYxFAAAANIAAAAAFVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVV"
    "VVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVV"
)

HARNESS = r"""
#include <assert.h>
#include <string.h>
#include "music_decode.h"

static void check(const char *file, const int32_t expected[6], unsigned rate) {
    music_decoder_t *d = music_decoder_open(file);
    assert(d && music_decoder_rate(d) == rate && music_decoder_length(d) == 3);
    int pcm[6];
    assert(music_decoder_read(d, pcm, 1) == 1);
    assert(music_decoder_read(d, pcm + 2, 2) == 2);
    assert(memcmp(pcm, expected, sizeof(pcm)) == 0);
    assert(music_decoder_read(d, pcm, 3) == 0);
    music_decoder_close(d);
}

int main(void) {
    const int32_t stereo[] = {0, 256, -256, INT32_MAX - 255, INT32_MIN, 317456 * 256};
    const int32_t mono[] = {-32768 * 65536, -32768 * 65536, 0, 0, 32767 * 65536, 32767 * 65536};
    check("stereo.FLAC", stereo, 44100);
    check("stereo.wav", stereo, 44100);
    check("mono.wav", mono, 192000);
    music_decoder_t *mp3 = music_decoder_open("impulse.mp3");
    assert(mp3 && music_decoder_rate(mp3) == 8000);
    int nonzero = 0;
    int pcm[32];
    size_t frames;
    while ((frames = music_decoder_read(mp3, pcm, 16))) {
        for (size_t i = 0; i < frames; ++i) {
            assert(pcm[2 * i] == pcm[2 * i + 1]);
            if (pcm[2 * i]) ++nonzero;
        }
    }
    assert(nonzero);
    music_decoder_close(mp3);
    assert(!music_decoder_open("surround.wav"));
    assert(!music_decoder_open("broken.flac"));
    assert(!music_decoder_open("missing.wav"));
}
"""

with tempfile.TemporaryDirectory() as directory:
    work = Path(directory)
    (work / "test.c").write_text(HARNESS)
    (work / "stereo.FLAC").write_bytes(STEREO_FLAC)
    (work / "impulse.mp3").write_bytes(MONO_MP3)
    (work / "broken.flac").write_bytes(STEREO_FLAC[:18])
    pcm24 = b"".join(x.to_bytes(3, "little", signed=True)
                     for x in (0, 1, -1, 8388607, -8388608, 317456))
    for name, channels, width, rate, pcm in [
        ("stereo.wav", 2, 3, 44100, pcm24),
        ("mono.wav", 1, 2, 192000, struct.pack("<hhh", -32768, 0, 32767)),
        ("surround.wav", 4, 2, 48000, bytes(24)),
    ]:
        with wave.open(str(work / name), "wb") as wav:
            wav.setparams((channels, width, rate, 0, "NONE", "not compressed"))
            wav.writeframes(pcm)
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-I", str(CODEC),
                    str(work / "test.c"), str(CODEC / "music_decode.c"), "-o", str(work / "test")],
                   check=True)
    subprocess.run([str(work / "test")], cwd=work, check=True)

print("Music decoder: exact 24-bit FLAC and WAV, MP3 streaming, mono expansion, invalid-file handling")
