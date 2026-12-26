#!/bin/sh
# One-off: install the ESP32 tools and the libraries the firmware needs. Needs arduino-cli.
set -e
cd "$(dirname "$0")/.."
INDEX=https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
arduino-cli core update-index --additional-urls $INDEX
arduino-cli core install esp32:esp32@3.3.13 --additional-urls $INDEX   # 4.x does not build the screen library
export ARDUINO_DIRECTORIES_USER="$PWD/.arduino"
arduino-cli lib update-index
arduino-cli lib install lvgl@9.1.0 "GFX Library for Arduino@1.6.7" ArduinoJson@7.4.3 JPEGDEC@1.8.5 PNGdec@1.1.6
find .arduino/libraries/lvgl/src -name "*.S" -delete   # ARM-only assembly that breaks the ESP32 build
