# WiiM circular remote

![The remote: clock and weather, album art, and controls](images/hero.jpg)

A round knob for your WiiM streamer: album art and track details, volume on the ring, favourites,
inputs, and the time and weather when nothing is playing. No phone, hub or cloud account.

| <img src="images/photo-track.jpg" width="240" alt="The knob in the hand, showing album art"> | <img src="images/photo-controls.jpg" width="240" alt="Controls on the knob"> | <img src="images/photo-favourites.jpg" width="240" alt="Favourites on the knob"> |
| --- | --- | --- |
| <img src="images/photo-inputs.jpg" width="240" alt="Input list on the knob"> | <img src="images/photo-choose-wiim.jpg" width="240" alt="Choosing a WiiM"> | |

- [What to buy](#what-to-buy)
- [Load the firmware](#load-the-firmware)
- [Pairing](#pairing-wi-fi-and-your-wiim)
- [Using it](#using-it)

Prefer a square desk display? See [WiiM Presto remote](https://github.com/jeromeof/wiim-presto-remote).

## What to buy

- [Elecrow CrowPanel 2.1" rotary display](https://www.elecrow.com/crowpanel-2-1inch-hmi-esp32-rotary-display-480-480-ips-round-touch-knob-screen.html):
  2.1" round 480x480 touch screen in a ring you turn and press. About US$35 to $40 (December 2026).
- A USB data cable, and afterwards any USB charger of 1 A or more.
- A WiiM on the same network, and 2.4 GHz Wi-Fi.

## Load the firmware

The first install is over USB. It replaces Elecrow's demo. To keep a copy of that first
(with [esptool](https://docs.espressif.com/projects/esptool/): `pip install esptool`):

```sh
esptool --port PORT read-flash 0 0x1000000 factory-16MB.bin
```

`PORT` is something like `/dev/cu.usbmodem1101` on a Mac, `/dev/ttyACM0` on Linux or `COM5` on Windows.

**Ready-made firmware.** Download `wiim-knob.bin` from
[Releases](https://github.com/jeromeof/wiim-circular-remote/releases), then:

```sh
esptool --port PORT write-flash 0 wiim-knob.bin
```

This also clears any saved settings.

**Or build it yourself** (Mac or Linux, with [arduino-cli](https://arduino.github.io/arduino-cli/)):

```sh
git clone https://github.com/jeromeof/wiim-circular-remote
cd wiim-circular-remote
tools/setup.sh
PORT=/dev/cu.usbmodem1101 tools/build.sh upload
```

## Pairing: Wi-Fi and your WiiM

With no Wi-Fi saved, the screen shows a QR code. Scan it with your phone (or join the
hotspot with the password on screen), then fill in your network.

| On the remote | On your phone |
| --- | --- |
| <img src="images/knob-pairing.png" width="240" alt="Setup screen with QR code"> | <img src="images/knob-phone-setup.png" width="240" alt="Phone setup page"> |

After restarting it searches your network for WiiMs. There is nothing to type: no IP addresses.
If a WiiM's address changes later, the remote finds it again. Speakers that belong to another
WiiM's group, such as surrounds, are hidden.

<img src="images/knob-choose-wiim.png" width="240" alt="List of WiiMs">

## Using it

**Now playing** is the normal view: album art, track, artist and album, with progress round the rim.
**Tap** for the controls. They hide again after 10 seconds. When nothing has played for 10 seconds you get the clock.

| Now playing | Controls | Clock and weather |
| --- | --- | --- |
| <img src="images/knob-track.png" width="240" alt="Album art with progress ring"> | <img src="images/knob-controls.png" width="240" alt="Controls over the album art"> | <img src="images/knob-home.png" width="240" alt="Time, date and weather"> |

| Volume: turn the knob | Favourites | Switch input |
| --- | --- | --- |
| <img src="images/knob-volume.png" width="240" alt="Volume dial"> | <img src="images/knob-favourites.png" width="240" alt="Favourites list"> | <img src="images/knob-inputs.png" width="240" alt="Input list"> |

| Do this | Result |
| --- | --- |
| Turn | volume |
| Press / double press | play or pause / next track |
| Controls: tap the WiiM's name | choose another WiiM |
| Controls: tap the input, e.g. Wi-Fi or HDMI | switch input |
| Controls: tap Favourites | your presets; turn and press to start one |
| Swipe left / right | next / previous track |

"Favourites" are the presets saved on the WiiM. Save something as a preset in the WiiM app to see it here.
Live streams have no track length, so they show no progress ring.

## Weather and time

Weather comes from [Open-Meteo](https://open-meteo.com/) for the city you enter at setup
(Dublin if you leave it). Wi-Fi details are stored unencrypted on the device.
