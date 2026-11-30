#!/usr/bin/env python3
"""Pairs PlayStation functions with the PC functions that do the same job.

The PC game was ported from the PlayStation code, and both keep the same
debug messages ("New turn starting", "Can't jump from this tile type"...).
Both decompiled listings are made with tools/ghidra/export_decompiled.py,
which writes the strings a function uses above it. Two functions sharing
most of their strings are the same function. The pairs found this way are
then extended along the call graph: when a pair calls the same number of
distinct functions, in the same order and of similar size, those callees
are paired too.

On the PS1 image Ghidra does not always record the string references that
export_decompiled.py lists, but the decompiled code still names the string
labels (s_New_turn_starting_800838cc). Given the memory image, the script
reads those strings from it too.

Usage: map_functions.py <ps1_decompiled.c> <game_image.bin> <pc_decompiled.c> [pairs.tsv]
Prints one line per pair: PS1 function, PC function, how it was found.
"""
import collections
import re
import sys

HEADER = re.compile(r'^/\* ==== (\S+) @ ')
STRING = re.compile(r'/\* string: (.*?)(?:\*/|\n)')
LABEL = re.compile(r'\bs_\w*?_(80[0-9a-f]{6})\b')
CALL = re.compile(r'\b(FUN_[0-9a-f]{8})\s*\(')


def read_functions(path, image=None):
    """Returns {name: (strings, body)} from an export_decompiled.py listing.

    With a PS1 memory image (loaded at 0x80010000), string labels in the
    code are looked up in it as well.
    """

    def label_text(address):
        offset = int(address, 16) - 0x80010000
        if not 0 <= offset < len(image):
            return ''
        end = image.find(b'\0', offset)
        return image[offset:end].decode('latin1').strip()

    functions, current, lines = {}, None, []

    def close():
        if current:
            body = ''.join(lines)
            strings = {s.strip() for s in STRING.findall(body)}
            if image is not None:
                strings |= {label_text(a) for a in LABEL.findall(body)}
            strings = {s for s in strings if len(s) >= 6}
            functions[current] = (strings, body)

    for line in open(path, errors='replace'):
        match = HEADER.match(line)
        if match:
            close()
            current, lines = match.group(1), []
        else:
            lines.append(line)
    close()
    return functions


def callees(name, body):
    """Distinct functions called by a body, in order of first call."""
    seen = []
    for callee in CALL.findall(body):
        if callee != name and callee not in seen:
            seen.append(callee)
    return seen


def pair_by_strings(ps1, pc):
    holders = collections.defaultdict(set)
    for name, (strings, _) in pc.items():
        for s in strings:
            holders[s].add(name)
    pairs = {}
    for name, (strings, _) in ps1.items():
        votes = collections.Counter(g for s in strings for g in holders.get(s, ()))
        if votes:
            best, count = votes.most_common(1)[0]
            pairs[name] = (best, 'strings %d/%d' % (count, len(strings)))
    return pairs


def extend_by_calls(ps1, pc, pairs):
    taken = {pc_name for pc_name, _ in pairs.values()}
    changed = True
    while changed:
        changed = False
        for name, (pc_name, _) in list(pairs.items()):
            ours, theirs = callees(name, ps1[name][1]), callees(pc_name, pc[pc_name][1])
            if not ours or len(ours) != len(theirs):
                continue
            for a, b in zip(ours, theirs):
                if a in pairs or b in taken or a not in ps1 or b not in pc:
                    continue
                size_a, size_b = ps1[a][1].count('\n'), pc[b][1].count('\n')
                if min(size_a, size_b) * 3 < max(size_a, size_b):
                    continue            # too different in size to trust the position
                pairs[a] = (b, 'called by %s' % name)
                taken.add(b)
                changed = True
    return pairs


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    image = open(sys.argv[2], 'rb').read()
    ps1, pc = read_functions(sys.argv[1], image), read_functions(sys.argv[3])
    pairs = extend_by_calls(ps1, pc, pair_by_strings(ps1, pc))
    lines = ['%s\t%s\t%s' % (a, b, how) for a, (b, how) in sorted(pairs.items())]
    print('\n'.join(lines))
    print('%d pairs' % len(pairs), file=sys.stderr)
    if len(sys.argv) > 4:
        open(sys.argv[4], 'w').write('\n'.join(lines) + '\n')


if __name__ == '__main__':
    main()
