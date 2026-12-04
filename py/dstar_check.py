"""Our D-STAR (AMBE 3600x2400) decoder against mbelib's, on a file of D-STAR voice frames.

There are no DVSI test vectors for D-STAR's rate (none of hdk3000_tv.zip's 72-bit rates decodes as D-STAR), so the
check is against mbelib (which differs from DVSI in its synthesis anyway): the frames' Golay corrections and the
per-frame energy (our phases are not mbelib's, so not the samples). Writes both decodings as WAV next to the input.

  python py/dstar_check.py en_GB.ambe     (an ircDDBGateway announcement file: "AMBE" + 9-byte frames)

Needs bin/dstar_cli and bin/dstar_mbelib (c/build.sh).
"""
import os
import subprocess
import sys
import wave

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
BIN = os.path.join(HERE, "..", "bin")
EXE = ".exe" if os.name == "nt" else ""  # the names c/build.sh gives


def run(exe, src, out):
    r = subprocess.run([os.path.join(BIN, exe + EXE), src, out], capture_output=True, text=True, check=True)
    return r.stdout.strip()


def frame_db(x):
    n = len(x) // 160
    return 10 * np.log10(np.mean(x[:n * 160].reshape(n, 160).astype(float) ** 2, axis=1) + 1)


def to_wav(raw, path):
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(8000)
        w.writeframes(raw.astype("<i2").tobytes())


def main():
    src = sys.argv[1]
    base = os.path.splitext(src)[0]
    print("ours:  ", run("dstar_cli", src, base + "_ours.raw"))
    print("mbelib:", run("dstar_mbelib", src, base + "_mbelib.raw"))
    a = np.fromfile(base + "_ours.raw", "<i2")
    b = np.fromfile(base + "_mbelib.raw", "<i2")
    fa, fb = frame_db(a), frame_db(b)
    loud = fb > fb.max() - 40
    print("frame energy correlation %.3f; level ours - mbelib %.1f dB (frames within 40 dB of the loudest)"
          % (np.corrcoef(fa, fb)[0, 1], np.mean(fa[loud] - fb[loud])))
    to_wav(a, base + "_ours.wav")
    to_wav(b, base + "_mbelib.wav")


if __name__ == "__main__":
    main()
