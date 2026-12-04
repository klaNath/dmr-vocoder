#!/bin/bash
# Run md380-emu (tools/build_md380emu.sh, in ~/md380tools) on files; py/md380emu.py calls it, from Windows as
#   wsl -u root -- bash /mnt/e/exam/OpenDMR/vocoder/tools/md380emu.sh enc|dec IN OUT
# enc: 8 kHz 16-bit mono raw PCM -> .amb (DSD: ".amb", then 8 bytes a frame: status, 49 bits MSB first, the last
# bit as the LSB of byte 8). dec: .amb -> raw PCM.
set -e
EMU="$HOME/md380tools/emulator/md380-emu"
QEMU=$(command -v qemu-arm-static || command -v qemu-arm || echo qemu-arm-static)  # Ubuntu 25.10+: qemu-arm only
case "$1" in
	enc) exec "$QEMU" "$EMU" -e -i "$2" -o "$3" ;;
	dec) exec "$QEMU" "$EMU" -d -i "$2" -o "$3" ;;
	*) echo "usage: $0 enc|dec IN OUT" >&2; exit 2 ;;
esac
