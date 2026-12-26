#!/bin/sh
# Build the firmware; "tools/build.sh upload" also flashes it (PORT overrides the serial port).
# Run tools/setup.sh once first.
set -e
cd "$(dirname "$0")/.."
FQBN="esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB,USBMode=hwcdc,CDCOnBoot=cdc"
FLAGS="-DLV_CONF_PATH=$PWD/knob/lv_conf.h -DPNG_MAX_BUFFERED_PIXELS=12802 -ffile-prefix-map=$HOME=."  # keep your home folder out of the binary
export ARDUINO_DIRECTORIES_USER="$PWD/.arduino"
arduino-cli compile --fqbn "$FQBN" --build-path "$PWD/.build" \
  --build-property "compiler.c.extra_flags=$FLAGS" --build-property "compiler.cpp.extra_flags=$FLAGS" knob
if [ "$1" = upload ]; then
  arduino-cli upload --fqbn "$FQBN" --input-dir "$PWD/.build" -p "${PORT:-/dev/cu.usbmodem112301}" knob
fi
