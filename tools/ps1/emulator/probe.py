#!/usr/bin/env python3
"""Sends commands to the OpenHogs probe running in PCSX-Redux and waits for them.

The probe (openhogs_probe.lua) reads <out>/cmd.txt and logs each command it
runs to <out>/log.txt. This helper appends commands, waits until the log
shows them done, and turns screenshots into PNG files.

Usage:
  probe.py <out-dir> run "press START 4" "wait 50" "shot title"
  probe.py <out-dir> png <name>          # <name>.shot -> <name>.png (needs Pillow)
  probe.py <out-dir> status
"""
import os
import struct
import sys
import time


def run(out, commands, timeout=600):
    """Appends the commands and returns when the last one appears in the log."""
    marker = 'wait 1 #%d' % int(time.time() * 1000)   # a unique last command
    log_path = os.path.join(out, 'log.txt')
    with open(os.path.join(out, 'cmd.txt'), 'a') as f:
        for command in list(commands) + [marker]:
            f.write(command + '\n')
    deadline = time.time() + timeout
    while time.time() < deadline:
        if os.path.exists(log_path) and marker in open(log_path, errors='replace').read():
            return True
        time.sleep(0.5)
    return False


def to_png(out, name):
    from PIL import Image
    data = open(os.path.join(out, name + '.shot'), 'rb').read()
    width, height = struct.unpack_from('<HH', data)
    pixels = data[5:]
    if data[4]:                                        # 24-bit display
        image = Image.frombytes('RGB', (width, height), pixels[:width * height * 3])
    else:                                              # 15-bit: R in the low bits
        image = Image.new('RGB', (width, height))
        put = image.load()
        for y in range(height):
            for x in range(width):
                v = pixels[2 * (y * width + x)] | pixels[2 * (y * width + x) + 1] << 8
                put[x, y] = ((v & 31) << 3, (v >> 5 & 31) << 3, (v >> 10 & 31) << 3)
    image.save(os.path.join(out, name + '.png'))


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    out, action, rest = sys.argv[1], sys.argv[2], sys.argv[3:]
    if action == 'run':
        sys.exit(0 if run(out, rest) else 'timed out: is the emulator running?')
    elif action == 'png':
        for name in rest:
            to_png(out, name)
    elif action == 'status':
        print(open(os.path.join(out, 'status.txt')).read())
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
