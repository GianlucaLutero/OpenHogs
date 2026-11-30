#!/usr/bin/env python3
"""Extracts the PlayStation executable and its packed code modules from your disc image.

Hogs of War's PS1 executable (SLES_010.41) is only a loader: about 110 KB of
code (boot, CD, graphics and sound libraries, the outer game loop). The game
itself lives in three files on the disc, packed with the loader's own
compressor (the routine at 0x800190B4) and unpacked into RAM when needed:

    TIMS/GAMETIM2.MAD   -> 0x8005B3A0  code shared by the menus and the game
    FE/ALLMOD.MAD       -> 0x80080678  the front end (menus, campaign screens)
    AUDIO/E3SOUNDS.BIN  -> 0x80080678  the game: turns, hogs, weapons, AI, camera

Despite their names none of them holds pictures or sound. This script reads
the user's own disc image (track 1, Mode 2/2352), unpacks the modules and
writes two memory images ready for Ghidra (base 0x80010000, MIPS little
endian): game_image.bin (loader + shared code + game) and fe_image.bin
(loader + shared code + front end).

The output is derived from the game: keep it on your own computer, never
commit it (see tools/ps1/README.md).

Usage: extract_modules.py "<Hogs of War (Europe) (Track 1).bin>" <output-dir>
"""
import os
import struct
import sys

SECTOR = 2352          # raw Mode 2 sector
USER_DATA = 24         # sync (12) + header (4) + subheader (8)
LOAD_ADDRESS = 0x80010000
IMAGE_END = 0x800F8000  # end of the PS-X EXE's text segment (0x80010000 + 0xE7800)

MODULES = {
    'TIMS/GAMETIM2.MAD': 0x8005B3A0,
    'FE/ALLMOD.MAD': 0x80080678,
    'AUDIO/E3SOUNDS.BIN': 0x80080678,
}


class Disc:
    """Reads files from an ISO 9660 file system stored as raw 2352-byte sectors."""

    def __init__(self, path):
        self.file = open(path, 'rb')

    def sectors(self, lba, size):
        data = bytearray()
        for i in range((size + 2047) // 2048):
            self.file.seek((lba + i) * SECTOR + USER_DATA)
            data += self.file.read(2048)
        return bytes(data[:size])

    def directory(self, lba, size):
        """Returns {name: (lba, size, is_directory)} for one directory."""
        data = self.sectors(lba, size)
        entries, i = {}, 0
        while i < len(data):
            length = data[i]
            if length == 0:                     # records never cross a sector
                i = (i // 2048 + 1) * 2048
                continue
            record = data[i:i + length]
            name = record[33:33 + record[32]].decode('latin1').split(';')[0]
            if name not in ('\x00', '\x01'):
                entries[name] = (struct.unpack_from('<I', record, 2)[0],
                                 struct.unpack_from('<I', record, 10)[0],
                                 bool(record[25] & 2))
            i += length
        return entries

    def read(self, path):
        pvd = self.sectors(16, 2048)
        lba, size = struct.unpack_from('<I', pvd, 156 + 2)[0], struct.unpack_from('<I', pvd, 156 + 10)[0]
        for part in path.split('/'):
            lba, size, _ = self.directory(lba, size)[part]
        return self.sectors(lba, size)


def unpack(src):
    """The loader's decompressor (0x800190B4), byte for byte.

    The top nibble of each command byte selects the operation:
      0x00-0x3F  copy the next (b & 0x3F) bytes; 0 ends the stream
      0x4_       continue a byte ramp:  (b & 15) + 3 bytes
      0x5_       continue a 16-bit ramp: (b & 15) + 2 words
      0x6_       repeat the last byte (b & 15) + 3 times
      0x7_       repeat the last 16-bit word (b & 15) + 2 times
      0x80-0xBF  copy 3 bytes from (b & 0x3F) + 3 back
      0xC_-0xD_  copy ((b >> 2) & 7) + 4 bytes from ((b & 3) << 8 | next) + 3 back
      0xE_-0xF_  copy next2 + 5 bytes from ((b << 8 | next1) & 0x1FFF) + 3 back
    """
    out = bytearray()
    i = 0
    while True:
        b = src[i]
        top = b & 0xF0
        if top < 0x40:
            if b == 0:
                return bytes(out)
            count = b & 0x3F
            out += src[i + 1:i + 1 + count]
            i += 1 + count
        elif top == 0x40:
            value, step = out[-1], (out[-1] - out[-2]) & 0xFF
            for _ in range((b & 15) + 3):
                value = (value + step) & 0xFF
                out.append(value)
            i += 1
        elif top == 0x50:
            value = out[-2] | out[-1] << 8
            step = value - (out[-4] | out[-3] << 8)
            for _ in range((b & 15) + 2):
                value = (value + step) & 0xFFFF
                out += bytes((value & 0xFF, value >> 8))
            i += 1
        elif top == 0x60:
            out += bytes([out[-1]]) * ((b & 15) + 3)
            i += 1
        elif top == 0x70:
            out += bytes(out[-2:]) * ((b & 15) + 2)
            i += 1
        else:
            if top < 0xC0:
                count, distance, used = 3, (b & 0x3F) + 3, 1
            elif top < 0xE0:
                count, distance, used = ((b >> 2) & 7) + 4, ((b & 3) << 8 | src[i + 1]) + 3, 2
            else:
                count, distance, used = src[i + 2] + 5, ((b << 8 | src[i + 1]) & 0x1FFF) + 3, 3
            start = len(out) - distance
            for j in range(count):          # byte by byte: the source may overlap the output
                out.append(out[start + j])
            i += used


def place(image, address, data):
    offset = address - LOAD_ADDRESS
    image[offset:offset + len(data)] = data


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    disc, out_dir = Disc(sys.argv[1]), sys.argv[2]
    os.makedirs(out_dir, exist_ok=True)

    exe = disc.read('SLES_010.41')
    if exe[:8] != b'PS-X EXE':
        sys.exit('SLES_010.41 is not a PS-X executable')
    body = exe[0x800:]
    open(os.path.join(out_dir, 'SLES_010.41'), 'wb').write(exe)

    unpacked = {}
    for path, address in MODULES.items():
        unpacked[path] = unpack(disc.read(path))
        name = os.path.basename(path) + '.unpacked'
        open(os.path.join(out_dir, name), 'wb').write(unpacked[path])
        print('%-20s %7d bytes -> 0x%08X-0x%08X' % (path, len(unpacked[path]), address,
                                                     address + len(unpacked[path])))

    base = bytearray(body.ljust(IMAGE_END - LOAD_ADDRESS, b'\0'))
    place(base, MODULES['TIMS/GAMETIM2.MAD'], unpacked['TIMS/GAMETIM2.MAD'])
    for image_name, module in (('game_image.bin', 'AUDIO/E3SOUNDS.BIN'), ('fe_image.bin', 'FE/ALLMOD.MAD')):
        image = bytearray(base)
        place(image, MODULES[module], unpacked[module])
        open(os.path.join(out_dir, image_name), 'wb').write(image)
        print('wrote', image_name)


if __name__ == '__main__':
    main()
