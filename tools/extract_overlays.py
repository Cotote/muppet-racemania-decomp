#!/usr/bin/env python3
"""Pull the program files out of a raw disc image of the game (.bin with 2352-byte sectors; turn a .chd into one with
`chdman extractcd`): SLUS_012.37 and the two code files the game loads later, overlays/memory.bin and overlays/fmv.bin.

usage: extract_overlays.py DISC.bin"""
import hashlib, os, struct, sys
if len(sys.argv) != 2:
    sys.exit(__doc__)
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
f = open(sys.argv[1], 'rb')
WANT = {'/SLUS_012.37': ('SLUS_012.37', 'e90c03b2'), '/BITS/MEMORY.BIN': ('overlays/memory.bin', '8e57f817'),
        '/FMV/FMV.BIN': ('overlays/fmv.bin', '59fa845f')}


def read(sector, size):
    out = b''
    while len(out) < size:
        f.seek(sector * 2352 + 24)
        out += f.read(2048)
        sector += 1
    return out[:size]


def walk(sector, size, path):
    d = read(sector, size)
    i = 0
    while i < len(d):
        if d[i] == 0:
            i = (i // 2048 + 1) * 2048
            continue
        e = d[i:i + d[i]]
        i += d[i]
        name = e[33:33 + e[32]].decode('latin1').split(';')[0]
        if name in ('\0', '\1'):
            continue
        loc, length = struct.unpack('<I', e[2:6])[0], struct.unpack('<I', e[10:14])[0]
        if e[25] & 2:
            walk(loc, length, path + '/' + name)
        elif path + '/' + name in WANT:
            out, sha = WANT[path + '/' + name]
            b = read(loc, length)
            h = hashlib.sha1(b).hexdigest()
            open(os.path.join(R, out), 'wb').write(b)
            print(out, length, 'bytes', 'ok' if h.startswith(sha) else 'DIFFERENT VERSION: sha1 ' + h)


root = read(16, 2048)[156:190]
walk(struct.unpack('<I', root[2:6])[0], struct.unpack('<I', root[10:14])[0], '')
