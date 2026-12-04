#!/bin/sh
# Build the host tools in vocoder/bin with the gcc in PATH (on Windows WinLibs MinGW-w64, used first if unpacked
# in toolchain/winlibs; not in git). On Windows the programs get .exe, are linked -static and the library is .dll;
# elsewhere no suffix and .so (macOS .dylib), linked against the system's libraries:
#   pesq_nb       narrow-band PESQ of two raw files (c/pesq_main.c + the ITU P.862 code of the "pesq" package,
#                 fetched into ref/pesq by fetch_refs.sh; research and evaluation use only)
set -e
cd "$(dirname "$0")/.."
export PATH="$(pwd)/../toolchain/winlibs/mingw64/bin:$PATH"
EXE= LIB=.so STATIC= SHARED="-shared -fPIC"
if [ "$OS" = Windows_NT ]; then
	EXE=.exe LIB=.dll STATIC=-static SHARED="-shared -static-libgcc"
elif [ "$(uname -s)" = Darwin ]; then
	LIB=.dylib
fi
mkdir -p bin
P=ref/pesq/pesq-0.0.4/pesq
gcc -O2 -w $STATIC -I$P -o bin/pesq_nb$EXE c/pesq_main.c $P/dsp.c $P/pesqdsp.c $P/pesqmod.c -lm
echo "built bin/pesq_nb$EXE"
#   vocoder_c     speed-ups for the Python (c/analysis.c: the encoder's harmonic fit), loaded with ctypes
gcc -O2 $SHARED -o bin/vocoder_c$LIB c/analysis.c -lm
echo "built bin/vocoder_c$LIB"
#   ambe_cli      our C vocoder (c/ambe) on the PC: encode / decode files (c/test/ambe_cli.c)
gcc -O2 -Wall -Wextra $STATIC -o bin/ambe_cli$EXE -Ic/ambe c/test/ambe_cli.c c/ambe/ambe_frame.c c/ambe/ambe_parms.c \
    c/ambe/ambe_dec.c c/ambe/ambe_enc.c c/ambe/ambe_tables.c -lm
echo "built bin/ambe_cli$EXE"
#   dstar_cli     the same decoder on D-STAR's AMBE 3600x2400 (c/test/dstar_cli.c)
gcc -O2 -Wall -Wextra $STATIC -o bin/dstar_cli$EXE -Ic/ambe c/test/dstar_cli.c c/ambe/ambe_frame.c c/ambe/ambe_parms.c \
    c/ambe/ambe_dec.c c/ambe/ambe_enc.c c/ambe/ambe_tables.c -lm
echo "built bin/dstar_cli$EXE"
#   dstar_mbelib  mbelib's D-STAR decoder (ref/mbelib, ref/dsd's interleave) to compare with (py/dstar_check.py)
M=ref/mbelib
gcc -O2 -w $STATIC -I$M -Iref/dsd/include -o bin/dstar_mbelib$EXE c/test/dstar_mbelib.c $M/mbelib.c \
    $M/ambe3600x2400.c $M/ambe3600x2450.c $M/ecc.c $M/imbe7200x4400.c $M/imbe7100x4400.c -lm
echo "built bin/dstar_mbelib$EXE"
#   ambe_ref      the double reference (c/ref, bit-exact with the Python), the same command line
gcc -O2 -Wall -Wextra $STATIC -o bin/ambe_ref$EXE -Ic/ref c/test/ambe_cli.c c/ref/ambe_frame.c c/ref/ambe_parms.c \
    c/ref/ambe_dec.c c/ref/ambe_enc.c c/ref/ambe_tables.c -lm
echo "built bin/ambe_ref$EXE"
