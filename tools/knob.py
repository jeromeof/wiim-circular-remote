#!/usr/bin/env python3
"""Drive the knob over USB:  knob.py [wait:SECONDS] ["turn 3"] [press] [shot:name.png] ...

Needs pyserial and Pillow. PORT overrides the serial port."""
import os
import sys
import time

import serial

port = serial.Serial()
port.port = os.environ.get("PORT", "/dev/cu.usbmodem112301")
port.baudrate, port.timeout, port.write_timeout = 115200, 0.2, 2
port.dtr, port.rts = True, False  # do not reset the board on opening
port.open()


def drain(seconds):
    end = time.time() + seconds
    while time.time() < end:
        line = port.readline().decode("utf-8", "replace").rstrip()
        if line:
            print(line[:250], flush=True)


def shot(name):
    from PIL import Image
    port.reset_input_buffer()
    port.write(b"shot\n")
    end = time.time() + 20
    while time.time() < end:
        line = port.readline()
        if line.startswith(b"SHOT "):
            size, data = int(line.split()[1]), b""
            while len(data) < size and time.time() < end:
                data += port.read(size - len(data))
            if len(data) != size:
                print("got", len(data), "of", size, "bytes")
                break
            Image.frombytes("RGB", (480, 480), data, "raw", "RGB;16").save(name)  # red and blue are swapped in the framebuffer
            print("saved", name)
            return True
    print("screenshot failed")
    return False


for step in sys.argv[1:]:
    kind, _, value = step.partition(":")
    if kind == "wait":
        drain(float(value))
    elif kind == "now":  # send without waiting, to catch short-lived screens
        port.write(value.encode() + b"\n")
    elif kind == "shot":
        shot(value) or shot(value)  # the first one after a restart can be lost
    else:
        port.write(step.encode() + b"\n")
        drain(1.5)
