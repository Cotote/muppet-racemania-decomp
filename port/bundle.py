#!/usr/bin/env python3
"""Puts a disc image on the end of the program, so there is one file to run.  port/bundle.py DISC.chd OUT.exe
The result has the whole game in it: it is for the owner of the disc, not for sharing."""
import os, shutil, struct, sys
exe = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'out', 'MuppetRaceMania.exe')
disc, out = sys.argv[1:3]
with open(out, 'wb') as o:
    for p in (exe, disc):
        with open(p, 'rb') as f: shutil.copyfileobj(f, o, 1 << 20)
    o.write(struct.pack('<8sII', b'MRMDISC1', os.path.getsize(disc), 0))
