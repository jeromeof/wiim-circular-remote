#!/bin/sh
# Make the single-file download from the last build: dist/wiim-knob.bin, to be written at address 0x0.
set -e
cd "$(dirname "$0")/.."
CORE=$(ls -d "${ARDUINO15:-$HOME/Library/Arduino15}"/packages/esp32/hardware/esp32/3.3.* | tail -1)
ESPTOOL=$(ls -d "${ARDUINO15:-$HOME/Library/Arduino15}"/packages/esp32/tools/esptool_py/*/esptool | tail -1)
mkdir -p dist
"$ESPTOOL" --chip esp32s3 merge-bin -o dist/wiim-knob.bin 0x0 .build/knob.ino.bootloader.bin \
  0x8000 .build/knob.ino.partitions.bin 0xe000 "$CORE/tools/partitions/boot_app0.bin" 0x10000 .build/knob.ino.bin
