#!/usr/bin/env python3
"""Prints the differences between the PC and PlayStation copies of the game's data tables.

The tables are the ones described in docs/formats/executable.md (PC) and
docs/formats/executable-ps1.md (PS1). Where a PS1 row is wider than the PC
row (the PS1 stores some byte flags as whole words) the fields are lined up
by meaning before comparing.

Usage: compare_tables.py <warhogs_.exe> <game_image.bin>
(game_image.bin comes from extract_modules.py.)
"""
import struct
import sys

PS1_BASE = 0x80010000


def pc_offset(va):
    """warhogs_.exe v1.2b: .text/.rdata at VA - 0x400C00, .data (from 0x4C0000) at VA - 0x401200."""
    return va - 0x401200 if va >= 0x4C0000 else va - 0x400C00


def words(data, offset, count):
    return list(struct.unpack_from('<%di' % count, data, offset))


def compare(title, rows, pc_row, ps1_row, names):
    """pc_row(r) and ps1_row(r) return lists of the same fields, named by names."""
    print('== %s' % title)
    differing = 0
    for r in range(rows):
        a, b = pc_row(r), ps1_row(r)
        changes = ['%s %d -> %d' % (names[i], a[i], b[i]) for i in range(len(names)) if a[i] != b[i]]
        if changes:
            differing += 1
            print('  row %2d: %s' % (r, ', '.join(changes)))
    print('  %d of %d rows differ' % (differing, rows))


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    pc = open(sys.argv[1], 'rb').read()
    ps1 = open(sys.argv[2], 'rb').read()
    PC = lambda va, n: words(pc, pc_offset(va), n)
    PS = lambda address, n: words(ps1, address - PS1_BASE, n)

    compare('mission order (26 levels)', 1, lambda r: PC(0x4D17F0, 26), lambda r: PS(0x80028154, 26),
            ['mission %d' % i for i in range(26)])
    compare('turn times (26 missions, seconds)', 1, lambda r: PC(0x4D1860, 26), lambda r: PS(0x800F34C4, 26),
            ['mission %d' % i for i in range(26)])
    compare('level properties (53 levels x 15 words)', 53,
            lambda r: PC(0x4D5210 + 60 * r, 15), lambda r: PS(0x800284C0 + 60 * r, 15),
            ['sky', 'desaturation', 'brightness', 'tint %', 'tint colour', 'ambient',
             'light 1', 'w7', 'light 2', 'w9', 'light 3', 'w11', 'colour 1', 'colour 2', 'colour 3'])

    def pc_weapon(r):
        row = PC(0x4D7300 + 80 * r, 20)
        flags_a, flags_b = struct.pack('<i', row[5]), struct.pack('<i', row[7])
        return row[0:4] + [flags_a[0], flags_a[1], row[6], flags_b[0], flags_b[1]] + row[8:20]

    def ps1_weapon(r):
        row = PS(0x800F57F8 + 88 * r, 22)
        return row[0:4] + row[5:22]

    compare('weapons (row = text entry - 96; ammunition ids aside)', 40, pc_weapon, ps1_weapon,
            ['next aim anim', 'next out anim', 'w2', 'model', 'thrown', 'aim pose', 'w6', 'b1c', 'b1d',
             'use anim'] + ['w%d' % i for i in range(9, 20)])
    print('  ammunition object ids: PS1 = PC - %d' % (PC(0x4D7300 + 16, 1)[0] - PS(0x800F57F8 + 16, 1)[0]))

    def pc_ammo(r):
        row = PC(0x4C2030 + 40 * r, 8)
        row[7] &= 0xFF          # the PC packs two more byte flags above the motion byte
        return row

    compare('ammunition (40-byte PC rows, 56-byte PS1 rows)', 55,
            pc_ammo, lambda r: PS(0x800F4B08 + 56 * r, 8),
            ['speed', 'effect size', 'radius', 'damage', 'kind', 'timer', 'fuse', 'motion'])


if __name__ == '__main__':
    main()
