# WiiM circular remote

![The remote: clock and weather, album art, and controls](images/hero.jpg)

A WiiM remote for the Elecrow CrowPanel 2.1" rotary display (ESP32-S3).
**[Read the guide: what to buy, loading it and using it](index.md).**

## Controls

The screen has three levels:

- **Track** (playing): album art, progress round the rim, title, artist, album.
- **Home** (nothing playing for 10 s, or an input with no track details): date, time, weather.
- **Controls** (after a tap; hides after 10 s): WiiM name, input, previous / play / next, Favourites.

| Do this | Result |
| --- | --- |
| Turn the knob | volume |
| Press / double press the knob | play or pause / next track |
| Tap the screen | show the controls |
| Controls: tap the name | choose a WiiM (the only way to switch) |
| Controls: tap the input | choose an input |
| Controls: tap Favourites | the WiiM's presets |
| Swipe left / right / up / down | next / previous / favourites / inputs |

Progress only shows for tracks with a known length (not live streams).
Weather comes from Open-Meteo for Dublin unless you change the city on the setup page.

"Favourites" are the presets saved on the WiiM. The WiiM app's own favourites were
not available from the device.

With no Wi-Fi saved, the screen shows a QR code for the `Knob-Setup` hotspot and
its setup page. The WiiM list also has "Wi-Fi setup".

## Build

    brew install arduino-cli
    tools/setup.sh
    tools/build.sh upload

`tools/knob.py` simulates knob turns and presses over USB and saves screenshots.
Logic tests: `clang++ -std=c++17 tests/test_logic.cpp -o /tmp/t && /tmp/t`

## Hardware: Elecrow CrowPanel 2.1" rotary display

Read from the connected board: ESP32-S3 (rev 0.2), 16 MB flash, 8 MB PSRAM,
2.4 GHz Wi-Fi, BLE 5, native USB.

From Elecrow's wiki and example code:

| Part | Detail |
| --- | --- |
| Screen | 480x480 round, ST7701, 16-bit RGB bus; CS 16, SCK 2, SDA 1; DE 40, VSYNC 7, HSYNC 15, PCLK 41 |
| Touch | CST826, I2C 0x15 (SDA 38, SCL 39) |
| Knob | encoder A 42, B 4; push button on PCF8574 expander (0x21) pin P5 |
| Backlight | GPIO 6, PWM |

- https://www.elecrow.com/wiki/CrowPanel_2.1inch-HMI_ESP32_Rotary_Display_480_IPS_Round_Touch_Knob_Screen.html
- https://www.espboards.dev/esp32/elecrow-crowpanel-rotary-2-1/

Back up the factory firmware before flashing:
`esptool --port PORT read-flash 0 0x1000000 factory-16MB.bin`, and restore it with
`esptool --port PORT write-flash 0 factory-16MB.bin`.

## Licence

An independent project, not affiliated with WiiM, Linkplay or Elecrow. MIT licence; see [third-party notices](THIRD_PARTY.md).
