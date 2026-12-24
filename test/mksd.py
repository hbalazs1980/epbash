#!/usr/bin/env python3
"""An image of an SD card with several FAT partitions: mksd.py out.img  LABEL:MB[:directory]  ...
EXDOS reads FAT12 only: at most 4084 clusters of 8 KB (31.7 MB); a bigger one becomes FAT16, which EXDOS leaves out. The first two are primary partitions, the others are logical drives (as on Balazs's card). The size is a multiple of 128 MB."""
import sys, os, struct, subprocess, glob
out = sys.argv[1]; parts = []; pos = 2048
for i, a in enumerate(sys.argv[2:]):
    l, mb, *d = a.split(':'); n = int(float(mb) * 2048)
    if i >= 2: ebr = pos; pos += 2048
    parts.append((l, pos, n, d[0] if d else None, ebr if i >= 2 else None)); pos += n
total = -(-pos // 262144) * 262144
if os.path.exists(out): os.remove(out)
with open(out, 'wb') as f: f.truncate(total * 512)
def ty(p): return 1 if p[2] <= 65000 else 6
def ent(t, start, n): return struct.pack('<B3sB3sII', 0, b'\xfe\xff\xff', t, b'\xfe\xff\xff', start, n) if n else bytes(16)
def put(sec, es):
    with open(out, 'r+b') as f: f.seek(sec * 512 + 446); f.write(b''.join(es + [bytes(16)] * (4 - len(es))) + b'\x55\xaa')
ext = [p for p in parts if p[4]]; e0 = ext[0][4] if ext else 0
put(0, [ent(ty(p), p[1], p[2]) for p in parts if not p[4]] + ([ent(5, e0, pos - e0)] if ext else []))
for i, p in enumerate(ext): put(p[4], [ent(ty(p), p[1] - p[4], p[2])] + ([ent(5, ext[i + 1][4] - e0, ext[i + 1][2] + 2048)] if i + 1 < len(ext) else []))
for l, s, n, d, _ in parts:
    im = '%s@@%d' % (out, s * 512)
    c = next(k for k in (4, 8, 16, 32, 64, 128) if n // k < 65000) if n > 65000 else 16 if n > 32600 else 8 if n > 16300 else 4
    subprocess.run(['mkfs.fat', '--offset', str(s), '-F', '16' if n > 65000 else '12', '-s', str(c), '-n', l, '-h', str(s), '-R', '1', '-r', '512', out, str(n // 2)], check=True, stdout=subprocess.DEVNULL)
    if d: subprocess.run(['mcopy', '-s', '-n', '-i', im] + sorted(glob.glob(d + '/*')) + ['::/'], check=True)
    print(l, s, n)
