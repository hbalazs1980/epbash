#!/usr/bin/env python3
"""PC pictures (jpg, png, gif, bmp ...) to .pic files for the pic command of EPBASH (the uncompressed format of IVIEW).

  tools/kep.py photo.jpg                  photo.pic: 16 colours of 256 in every line, 160 x 240
  tools/kep.py -m 4 drawing.png           4 colours of 256 in every line, 320 x 240: for drawings and texts
  tools/kep.py -m 8 -s 320x200 shot.png   8 colours of 256 in every line, 2 of them in 8 pixels, 320 wide: for the screens of games
  tools/kep.py -o /run/media/me/MEDIA/KEPEK *.jpg

  -m 4|8|16   the number of the colours in a line (16)
  -s WxH      the size: W 8..368, H 8..288 (320x240)
  -f          fill the whole size, the edges of the picture may be cut off
  -n          no dithering
  -o DIR|FILE where the files go
  -p          a preview for the PC too (NAME_ep.png)
Needs python-pillow and python-numpy."""
import argparse, os, re, sys
import numpy as np
from PIL import Image, ImageOps

E = np.arange(256)
b = lambda n: E >> n & 1
RGB = np.stack([(b(0) << 2 | b(3) << 1 | b(6)) / 7, (b(1) << 2 | b(4) << 1 | b(7)) / 7, (b(2) << 1 | b(5)) / 3], 1).astype(np.float32) * 255
WG = np.array([.55, .77, .33], np.float32)          # how much the eye minds red, green, blue

def dist(px):                                       # 256 colours x pixels
    d = (RGB[:, None, :] - px[None, :, :]) * WG
    return (d * d).sum(2)

def choose(d, n, fixed=()):                         # the n best colours for these pixels beside the fixed ones
    cur = d[list(fixed)].min(0) if len(fixed) else np.full(d.shape[1], 1e9, np.float32)
    got = []
    for _ in range(n):
        got.append(int(np.maximum(cur - d, 0).sum(1).argmax())); cur = np.minimum(cur, d[got[-1]])
    for _ in range(2):                              # each once more, knowing the others
        for i in range(n):
            o = list(fixed) + got[:i] + got[i + 1:]; cur = d[o].min(0)
            got[i] = int(np.maximum(cur - d, 0).sum(1).argmax())
    return got

def convert(im, colours, cw, h, dither):
    w = cw * (4 if colours == 16 else 8)
    a = np.asarray(im.resize((w, h), Image.LANCZOS), np.float32).copy()
    fixed, bias = [], 0
    if colours == 16:                               # the colours 8-15 are 8 neighbours in the palette of the Nick, the same in all the lines
        d = dist(a[::max(1, h // 40), ::4].reshape(-1, 3)); best = None
        for k in range(32):
            f = list(range(k * 8, k * 8 + 8)); e = np.minimum(d[f].min(0), d[choose(d, 6, f)].min(0)).sum()
            if best is None or e < best: best, bias = e, k
        fixed = list(range(bias * 8, bias * 8 + 8))
    pals, idx = [], np.zeros((h, w), np.uint8)
    n = 8 if colours == 16 else 4
    err = np.zeros((h + 1, w + 2, 3), np.float32)
    for y in range(h):
        near = np.concatenate([a[y] + err[y, 1:-1] * .5, a[min(y + 1, h - 1)]])
        pal = choose(dist(near), n, fixed); pals.append(pal)
        full = np.array(pal + fixed); q = RGB[full]; qw = q * WG
        if not dither: idx[y] = dist(a[y])[full].argmin(0); continue
        step = 1 if y & 1 == 0 else -1; carry = np.zeros(3, np.float32)
        line = a[y] + err[y, 1:-1]
        for x in (range(w) if step == 1 else range(w - 1, -1, -1)):
            p = np.clip(line[x] + carry, -40, 295); t = qw - p * WG; i = int((t * t).sum(1).argmin())
            idx[y, x] = i; e = (p - q[i]) * .9
            carry = e * (7 / 16)
            err[y + 1, x + 1 - step] += e * (3 / 16); err[y + 1, x + 1] += e * (5 / 16); err[y + 1, x + 1 + step] += e * (1 / 16)
    if colours == 16:
        l, r = idx[:, 0::2], idx[:, 1::2]
        two = lambda v, s: (v & 1) << s | (v >> 1 & 1) << (s - 4) | (v >> 2 & 1) << (s - 2) | (v >> 3 & 1) << (s - 6)
        data = two(l, 7) | two(r, 6)
    else:
        data = np.zeros((h, w // 4), np.uint8)
        for i in range(4): v = idx[:, i::4]; data |= (v & 1) << (7 - i) | (v >> 1) << (3 - i)
    head = bytes([0, 0x49, 0, 0, 1, 0, h & 255, h >> 8, cw, 0, 0, 1, 0, 0, 0, 0, 0x52 if colours == 16 else 0x32])
    if colours == 16: head += bytes([bias])
    out = head + bytes(np.array(pals, np.uint8).tobytes()) + data.astype(np.uint8).tobytes()
    allp = np.array([p + fixed for p in pals])
    shown = RGB[allp[np.arange(h)[:, None], idx]].round().astype(np.uint8)
    return out, Image.fromarray(shown).resize((cw * 8 * 2, h * 2), Image.NEAREST)

def cells(im, cw, h):                                # the attribute mode: exact if the picture was made for it
    a = np.asarray(im.resize((cw * 8, h), Image.LANCZOS) if im.size != (cw * 8, h) else im, np.float32)
    pairs = [(i, j) for i in range(8) for j in range(i, 8)]; out = [bytearray(), bytearray(), bytearray()]; view = np.zeros((h, cw * 8, 3), np.uint8)
    for y in range(h):
        d = dist(a[y]); pal = choose(d, 8); e = d[pal].reshape(8, cw, 8); out[0] += bytes(pal)
        best = np.stack([np.minimum(e[i], e[j]).sum(1) for i, j in pairs]).argmin(0)
        for x in range(cw):
            i, j = pairs[best[x]]; on = e[i, x] < e[j, x]
            out[1].append(j << 4 | i); out[2].append(int(np.packbits(on)[0]))
            view[y, x * 8:x * 8 + 8] = RGB[np.where(on, pal[i], pal[j])].round()
    head = bytes([0, 0x49, 0, 0, 1, 0, h & 255, h >> 8, cw, 0, 0, 1, 0, 0, 0, 0, 0x14, 0])
    return head + bytes(out[0] + out[1] + out[2]), Image.fromarray(view).resize((cw * 16, h * 2), Image.NEAREST)

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('-m', type=int, choices=(4, 8, 16), default=16); ap.add_argument('-s', default='320x240')
    ap.add_argument('-f', action='store_true'); ap.add_argument('-n', action='store_true')
    ap.add_argument('-o'); ap.add_argument('-p', action='store_true'); ap.add_argument('files', nargs='+')
    o = ap.parse_args(); m = re.fullmatch(r'(\d+)x(\d+)', o.s)
    if not m: ap.error('-s: 320x240 for example')
    W, H = int(m[1]), int(m[2])
    if not (8 <= W <= 368 and 8 <= H <= 288): ap.error('-s: 8..368 x 8..288')
    todir = o.o and (os.path.isdir(o.o) or len(o.files) > 1 or o.o.endswith('/'))
    if todir: os.makedirs(o.o, exist_ok=True)
    used, bad = set(), 0
    for f in o.files:
        try: im = ImageOps.exif_transpose(Image.open(f))
        except (OSError, ValueError, Image.DecompressionBombError) as e: print(f'{f}: {e}', file=sys.stderr); bad = 1; continue
        if im.mode in ('RGBA', 'LA', 'PA') or 'transparency' in im.info:
            im = im.convert('RGBA'); im = Image.alpha_composite(Image.new('RGBA', im.size, (0, 0, 0, 255)), im)
        im = im.convert('RGB'); cw, h = W // 8, H   # a pixel of the 320 wide picture is nearly a square
        if o.f: im = ImageOps.fit(im, (cw * 8, h), Image.LANCZOS)
        else:
            k = min(cw * 8 / im.width, h / im.height); cw = max(1, min(cw, round(im.width * k / 8))); h = max(1, min(h, round(im.height * k)))
        data, view = cells(im, cw, h) if o.m == 8 else convert(im, o.m, cw, h, not o.n)
        if o.o and not todir: name = o.o
        else:                                       # names of 8 letters
            s = re.sub(r'[^A-Z0-9_-]', '', os.path.splitext(os.path.basename(f))[0].upper())[:8] or 'KEP'; t, i = s, 1
            while t in used: t = s[:7 - len(str(i))] + '-' + str(i); i += 1
            used.add(t); name = os.path.join(o.o if todir else os.path.dirname(f), t + '.PIC')
        with open(name, 'wb') as g: g.write(data)
        if o.p: view.save(os.path.splitext(name)[0] + '_ep.png')
        print(f'{name}: {cw * 8}x{h}, {o.m} colours, {len(data)} bytes')
    return bad

if __name__ == '__main__': sys.exit(main())
