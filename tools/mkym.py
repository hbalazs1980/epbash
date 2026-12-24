#!/usr/bin/env python3
"""Makes demo/CSENDES.YM, a sample tune for the play command: Silent Night (F. X. Gruber, 1818) as the registers of an AY chip (YM6).
  tools/mkym.py OUT.YM"""
import struct, sys
NAMES = {n: i for i, n in enumerate(['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'])}
per = lambda s: round(2000000 / 16 / (16.352 * 2 ** (NAMES[s[:-1]] / 12 + int(s[-1]))))
# (note, eighths); 6 eighths in a bar
A = 'G4 3,A4 1,G4 2,E4 6,'; B = 'A4 4,A4 2,C5 3,B4 1,A4 2,'
LINE = A * 2 + 'D5 4,D5 2,B4 6,C5 4,C5 2,G4 6,' + (B + A) * 2 + 'D5 4,D5 2,F5 3,D5 1,B4 2,C5 6,E5 6,C5 3,G4 1,E4 2,G4 3,F4 1,D4 2,C4 12'
CH = 'C C C C G G C C F F C C F F C C G G C C C G C C'.split()
TONES = {'C': ('C3', 'G3', 'C4', 'E4'), 'F': ('F2', 'A3', 'C4', 'F4'), 'G': ('G2', 'G3', 'B3', 'F4')}
STEP = 16                                               # frames for an eighth
mel = [x.split() for x in LINE.split(',')]; fr = []
for s, n in mel:
    n = int(n) * STEP
    for f in range(n):
        v = 15 - min(f // 14, 5); v = v if f < n - 3 else 5
        p = per(s) + (((0, 1, 2, 1, 0, -1, -2, -1)[f // 2 % 8]) if f > 18 else 0)      # a little vibrato
        fr.append([p, v])
out = []
for i, (p, v) in enumerate(fr):
    e = i // STEP; k = i % STEP; c = TONES[CH[min(e // 6, len(CH) - 1)]]; b = i % (6 * STEP)
    q = per(c[(1, 2, 3, 2, 3, 2)[e % 6]]); w = per(c[0]); r = [0] * 16
    for j, x in enumerate((p, q, w)): r[j * 2], r[j * 2 + 1] = x & 255, x >> 8
    r[7] = 0x38; r[8] = v; r[9] = max(10 - k // 2, 3); r[10] = max(13 - b // 9, 4); r[13] = 255; out.append(r)
d = b'YM6!LeOnArD!' + struct.pack('>IIHIHIH', len(out), 1, 0, 2000000, 50, 0, 0) + b'Csendes ej\0F. X. Gruber\0EPBASH\0'
d += bytes(r[i] for i in range(16) for r in out) + b'End!'
open(sys.argv[1], 'wb').write(d); print(sys.argv[1], len(out) / 50, 's', len(d), 'bytes', 'eighths', sum(int(n) for _, n in mel), len(CH) * 6)
