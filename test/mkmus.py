#!/usr/bin/env python3
"""The musics of play that are records or programs, made by this script from a little tune of our own, and what the registers must be.
  mkmus.py DIR     writes DIR/t*.ym, .vtx, .stc, .ay and DIR/*.txt (the registers of every frame, as the host version of play prints them)"""
import sys, os, struct, heapq, random
from collections import Counter
D = sys.argv[1]; os.makedirs(D, exist_ok=True)
PER = [round(110837.5 / (440 * 2 ** ((n - 69) / 12)) ) for n in range(24, 120)]      # 1773400 / 16
# ---- LHA -lh5-
class Bits:
    def __init__(s): s.b = []
    def put(s, v, n):
        for i in range(n - 1, -1, -1): s.b.append(v >> i & 1)
    def out(s):
        b = s.b + [0] * (-len(s.b) % 8); return bytes(int(''.join(map(str, b[i:i + 8])), 2) for i in range(0, len(b), 8))
def lengths(cnt, n, mx=16):
    c = {k: v for k, v in cnt.items() if v}
    if len(c) < 2: return None
    while 1:
        h = [(v, i, (k,)) for i, (k, v) in enumerate(c.items())]; heapq.heapify(h); L = Counter(); t = len(h)
        while len(h) > 1:
            a, b = heapq.heappop(h), heapq.heappop(h)
            for k in a[2] + b[2]: L[k] += 1
            t += 1; heapq.heappush(h, (a[0] + b[0], t, a[2] + b[2]))
        if max(L.values()) <= mx: return [L.get(i, 0) for i in range(n)]
        c = {k: v // 2 + 1 for k, v in c.items()}
def codes(L):
    c = 0; r = {}
    for b in range(1, 17):
        for i, l in enumerate(L):
            if l == b: r[i] = (c, b); c += 1
        c <<= 1
    return r
def putpt(w, L, nn, nbit, sp):
    n = nn
    while n and not L[n - 1]: n -= 1
    w.put(n, nbit); i = 0
    while i < n:
        k = L[i]; i += 1
        if k <= 6: w.put(k, 3)
        else: w.put((1 << (k - 3)) - 2, k - 3)
        if i == sp:
            while i < 6 and not L[i]: i += 1
            w.put(i - 3 & 3, 2)
def lh5(data, blk=4000):
    tok = []; i = 0; idx = {}
    while i < len(data):
        best = 0; k = data[i:i + 3]
        for j in reversed(idx.get(k, [])[-40:]):
            if i - j > 8192: break
            l = 3
            while l < 256 and i + l < len(data) and data[j + l] == data[i + l]: l += 1
            if l > best: best, bd = l, i - j
        n = best if best >= 3 else 1
        tok.append((best + 253, bd - 1) if best >= 3 else (data[i], None))
        for q in range(i, i + n): idx.setdefault(data[q:q + 3], []).append(q)
        i += n
    w = Bits()
    for o in range(0, len(tok), blk):
        t = tok[o:o + blk]; w.put(len(t), 16)
        cc = Counter(a for a, _ in t); pc = Counter(d.bit_length() for a, d in t if d is not None)
        CL = lengths(cc, 510); PL = lengths(pc, 14)
        if CL:
            n = 510
            while not CL[n - 1]: n -= 1
            seq = []; i = 0
            while i < n:
                if CL[i]: seq.append((CL[i] + 2, 0, 0)); i += 1; continue
                r = 0
                while i < n and not CL[i]: r += 1; i += 1
                while r:
                    if r < 3: seq.append((0, 0, 0)); r -= 1
                    elif r < 20: q = min(r, 18); seq.append((1, q - 3, 4)); r -= q
                    else: q = min(r, 531); seq.append((2, q - 20, 9)); r -= q
            TL = lengths(Counter(a for a, _, _ in seq), 19)
            if TL: putpt(w, TL, 19, 5, 3); T = codes(TL)
            else: w.put(0, 5); w.put(seq[0][0], 5); T = {seq[0][0]: (0, 0)}
            w.put(n, 9)
            for a, v, b in seq: w.put(*T[a]); w.put(v, b)
            C = codes(CL)
        else: w.put(0, 5); w.put(0, 5); w.put(0, 9); w.put(t[0][0], 9); C = {t[0][0]: (0, 0)}
        if PL: putpt(w, PL, 14, 4, -1); P = codes(PL)
        else: k = next(iter(pc), 0); w.put(0, 4); w.put(k, 4); P = {k: (0, 0)}
        for a, d in t:
            w.put(*C[a])
            if d is not None:
                b = d.bit_length(); w.put(*P[b])
                if b > 1: w.put(d - (1 << b - 1), b - 1)
    return w.out()
def lha(data, name=b'TUNE.BIN', lev=0):
    p = lh5(data); crc = 0
    for x in data:
        crc ^= x
        for _ in range(8): crc = crc >> 1 ^ (0xA001 if crc & 1 else 0)
    if lev == 0:
        h = b'-lh5-' + struct.pack('<IIIBBB', len(p), len(data), 0, 32, 0, len(name)) + name + struct.pack('<H', crc)
        return bytes([len(h), sum(h) & 255]) + h + p + b'\0'
    e = b'\x05\0\x01ab' [:5]
    h = b'-lh5-' + struct.pack('<IIIBBB', len(p) + 5, len(data), 0, 32, 1, len(name)) + name + struct.pack('<H', crc) + b'U' + struct.pack('<H', 5)
    return bytes([len(h), sum(h) & 255]) + h + b'\x01ab' + b'\0\0' + p + b'\0'
# ---- the tune: chords, a bass and a drum
def tune(n):
    fr = []; ch = [(57, 60, 64), (53, 57, 60), (48, 52, 55), (55, 59, 62)]
    for f in range(n):
        c = ch[f // 96 % 4]; r = [0] * 14; k = f % 12; b = f % 24; e = 255
        p = [PER[c[k // 2 % 3] + 12 - 24], PER[c[0] - 12 - 24], PER[c[(f // 24) % 3] + 24 - 24]]
        for i in range(3): r[i * 2], r[i * 2 + 1] = p[i] & 255, p[i] >> 8
        r[8] = 13 - k // 3; r[9] = 14 - b // 4; r[10] = 12 - b // 3; r[7] = 0x38
        if b < 5: r[7] = 0x28; r[6] = 4 + b * 3; r[9] = 15 - b
        if f // 96 % 8 == 7: r[9] = 16; r[11] = p[1] // 16; r[12] = 0; e = 12 if f % 96 == 0 else 255
        r[13] = e; fr.append(r)
    return fr
def want(fr, k=256, mask=True):
    o = []; env = 0
    for r in fr:
        r = list(r); q = 0
        if r[13] != 255: env = r[13] & 15; q = 1
        r[13] = env
        if k != 256:
            for i in (0, 2, 4): v = min((r[i] | r[i + 1] << 8) * k >> 8, 4095); r[i], r[i + 1] = v & 255, v >> 8
            if (r[8] | r[9] | r[10]) & 16: v = min((r[11] | r[12] << 8) * k >> 8, 65535); r[11], r[12] = v & 255, v >> 8
            if r[7] & 0x38 != 0x38: r[6] = min((r[6] * k >> 8) & 255, 31)
        o.append(bytes(r + [q]).hex())
    return o
def put(n, d, w=None):
    open(D + '/' + n, 'wb').write(d)
    if w is not None: open(D + '/' + n + '.txt', 'w').write('\n'.join(w) + '\n')
F = tune(1700)
inter = lambda fr: bytes(r[i] for i in range(len(fr[0])) for r in fr)
kst = 453990400 // 2000000
put('t3.ym', b'YM3!' + inter(F), ['|'] + want(F, kst))
put('t3b.ym', lha(b'YM3b' + inter(F) + struct.pack('>I', 96)), ['|'] + want(F, kst))
F16 = [r + [0, 0] for r in F]
def ym6(fr, il, drums=0, clock=2000000, rate=50):
    d = [bytes(range(i, i + 40)) for i in range(drums)]
    return (b'YM6!LeOnArD!' + struct.pack('>IIHIHIH', len(fr), il, drums, clock, rate, 0, 3) + b'xyz' + b''.join(struct.pack('>I', len(x)) + x for x in d) +
            b'Little tune\0Nobody\0made by mkmus.py\0' + (inter(fr) if il else b''.join(bytes(r) for r in fr)) + b'End!')
T = ['Little tune|Nobody']
put('t6.ym', lha(ym6(F16, 1, 2)), T + want(F, kst))
put('t6n.ym', lha(ym6(F16, 0), lev=1), T + want(F, kst))
put('t6z.ym', lha(ym6(F16, 1, clock=1773400)), T + want(F))
put('t6c.ym', ym6(F16, 1, clock=1000000), T + want(F, 453))
put('t6s.ym', lha(ym6(F16, 1, clock=1773400, rate=100)), T + want([[*a[:13], b[13]] if 0 else a for a, b in zip(F[1::2], F[1::2])]))
L = tune(9000); random.seed(3)
for r in L[4000:4600]:
    for i in (0, 2, 4, 6, 11): r[i] = random.randrange(256) if i != 6 else random.randrange(32)
def vtx(fr): return b'ay' + b'\1' + struct.pack('<HIBHI', 0, 1773400, 50, 2026, len(fr) * 14) + b'Long\0Nobody\0\0mkmus\0hello\0' + lh5(inter(fr))
put('long.vtx', vtx(L), ['Long|Nobody'] + want(L))
put('t.vtx', vtx(F), ['Long|Nobody'] + want(F))
# ---- Sound Tracker: own data, and a second player of it
def stc():
    smp = {}
    for n, f in ((1, lambda i: (max(15 - i // 2, 0), 1, 0, 0, i % 3)), (2, lambda i: (15 - i // 3, 1, 0, 0, 0)), (3, lambda i: (max(14 - i, 0), 0, 1, i & 31, 0))):
        rows = []
        for i in range(32):
            v, tone, noise, nv, dt = f(i); rows.append((v, (0 if noise else 0x80) | (0 if tone else 0x40) | 0x20 * (i & 1) | nv, dt))
        smp[n] = (rows, 0 if n == 3 else 21, 6)
    orn = {0: [0] * 32, 1: [0, 4, 7] * 10 + [0, 4], 2: [0, 3, 7] * 10 + [12, 0], 5: [0, 0xFF] * 16}
    A = bytes([0x61, 0x71, 0xA1 + 3, 24, 28, 31, 36, 0x72, 24, 27, 0x82, 31, 0x80] + [0x81] * 7 + [0xFF])
    B = bytes([0x62, 0xA1 + 7, 12, 0x8C, 40, 12, 0x82, 19, 0x75, 7, 9, 0x8A, 30, 12, 12, 0x80, 0xFF])
    C = bytes([0xA1 + 1] + [0x63, 40, 0x81] * 15 + [0xA1 + 3, 50, 0xFF])
    pats = {1: (A, B, C), 2: (B, A, C)}; poss = [(1, 0), (2, 5), (1, 0xFE), (2, 80)]
    o = 27 + 99 * len(smp); d = b''.join(bytes([n]) + b''.join(bytes([v | (t >> 4 & 0xF0), f, t & 255]) for v, f, t in r) + bytes([rp, rl]) for n, (r, rp, rl) in smp.items())
    pp = o; d += bytes([len(poss) - 1]) + b''.join(bytes(x) for x in poss)
    po = 27 + len(d); d += b''.join(bytes([n] + v) for n, v in orn.items())
    pt = 27 + len(d); a = pt + 7 * len(pats) + 1; t = body = b''
    for n, cs in pats.items():
        t += bytes([n])
        for x in cs: t += struct.pack('<H', a + len(body)); body += x
    d += t + b'\xff' + body
    f = bytes([5]) + struct.pack('<HHH', pp, po, pt) + b'SONG BY EPBASH    ' + struct.pack('<H', 27 + len(d)) + d
    # the player
    class C_: pass
    c = [C_() for _ in range(3)]; fr = []; R = [0] * 14; R[13] = 0; envp = 0
    for x in c: x.on = x.env = x.orn = x.pos = x.cnt = x.skip = x.nskip = x.note = 0; x.smp = 1
    T1 = [3832, 3600, 3424, 3200, 3032, 2856, 2696, 2544, 2400, 2272, 2136, 2016]
    from re import search, S
    NT = [int(x) for x in search(r'nt1\[96\] = \{.*?\*/(.*?)\}', open(os.path.dirname(os.path.abspath(__file__)) + '/../src/mus.c').read(), S).group(1).split(',')]
    assert NT[:12] == T1
    for pn, tr in poss:
        ptr = [0, 0, 0]; stop = 0; line = 0
        for x in c: x.skip = 0
        while 1:
            if c[0].skip == 0 and pats[pn][0][ptr[0]] == 255: break
            q = 0
            for i, x in enumerate(c):
                if x.skip: x.skip -= 1; continue
                while 1:
                    b = pats[pn][i][ptr[i]]
                    if b == 255: break
                    ptr[i] += 1
                    if b < 0x60: x.note, x.pos, x.cnt, x.on = b, 0, 32, 1; break
                    if b < 0x70: x.smp = b & 15
                    elif b < 0x80: x.orn = b & 15; x.env = 0
                    elif b == 0x80: x.on = 0; break
                    elif b == 0x81: break
                    elif b == 0x82: x.orn = x.env = 0
                    elif b < 0x8F: R[13] = b & 15; q = 1; envp = pats[pn][i][ptr[i]]; ptr[i] += 1; x.env = 1; x.orn = 0
                    else: x.nskip = b - 0xA1
                x.skip = x.nskip
            for k in range(5):
                m = 0; R[11] = envp
                for i, x in enumerate(c):
                    R[8 + i] = 0
                    if x.on:
                        rows, rp, rl = smp[x.smp]; x.cnt -= 1
                        if x.cnt == 0:
                            if rp: x.pos = rp - 1; x.cnt = rl + 1
                            else: x.on = 0
                    if not x.on: m |= 9 << i & 0x3F | 8 << i; m |= 1 << i; continue
                    v, fl, dt = rows[x.pos]; j = (x.note + tr + orn[x.orn][x.pos]) & 255
                    j = j if j < 96 else 95 if j < 176 else 0
                    p = (NT[j] + dt if fl & 0x20 else NT[j] - dt) & 4095
                    R[i * 2], R[i * 2 + 1] = p & 255, p >> 8
                    if fl & 0x80: m |= 8 << i
                    else: R[6] = fl & 31
                    if fl & 0x40: m |= 1 << i
                    R[8 + i] = v & 15 | 16 * x.env; x.pos = x.pos + 1 & 31
                R[7] = m; fr.append(bytes(R + [q if k == 0 else 0]).hex())
    return f, fr
f, w = stc(); put('t.stc', f, ['|'] + w)
# ---- .ay: a player of our own in Z80 code; it plays the records, packed as "changed registers"
def ay():
    org = 0x8000; c = bytearray()
    data = org + 0x100; st = bytearray()
    for r in F[:960]:
        ch = [i for i in range(14) if not (i == 13 and r[13] == 255) and (i == 13 or r[i] != prev[i])] if len(st) else [i for i in range(14) if i != 13 or r[13] != 255]
        prev = list(r); st.append(len(ch))
        for i in ch: st += bytes([i, r[i]])
    st.append(255)
    init = org; var = org + 0xF0
    c += bytes([0x21]) + struct.pack('<H', data) + bytes([0x22]) + struct.pack('<H', var) + b'\xc9'          # LD HL,data; LD (var),HL; RET
    play = org + len(c)
    c += bytes([0x2A]) + struct.pack('<H', var)                                                               # LD HL,(var)
    c += bytes([0x7E, 0x3C, 0x20, 4, 0x21]) + struct.pack('<H', data) + bytes([0x7E, 0x3C, 0x3D, 0x23])       # A=(HL); if 255 start again
    c = c[:-4] + bytes([0x7E, 0xB7, 0x23, 0x28, 16])                                                          # LD A,(HL); OR A; INC HL; JR Z,end
    c[c.index(b'\x20\x04') + 1] = 3
    c += bytes([0x47, 0xC5, 0x01, 0xFD, 0xFF, 0x7E, 0x23, 0xED, 0x79, 0x5E, 0x23, 0x06, 0xBF, 0xED, 0x59, 0xC1])  # LD B,A; l: PUSH BC; LD BC,FFFD; .. OUT (C),A; LD E,(HL); .. OUT (C),E; POP BC
    c += bytes([0x10, 0x100 - 17]); c[-3 - 16:-18] = c[-3 - 16:-18]
    c[c.index(b'\x28\x10') + 1] = 18
    c += bytes([0x22]) + struct.pack('<H', var) + bytes([0xD3, 0xFE, 0xFB, 0xC9])                             # LD (var),HL; OUT (FE),A; EI; RET
    img = bytes(c).ljust(0x100, b'\0') + bytes(st)
    h = bytearray(b'ZXAYEMUL' + bytes([0, 3]) + bytes(6 + 2 + 2)); 
    b = bytearray(h[:20])
    def word(v): b.extend(struct.pack('>H', v & 0xFFFF))
    def fix(at, to): b[at:at + 2] = struct.pack('>H', to - at & 0xFFFF)
    fix(12, len(b)); b += b'Nobody\0'; fix(14, len(b)); b += b'\0'; b[16] = 0; b[17] = 0
    fix(18, len(b)); s = len(b); b += bytes(4)
    fix(s, len(b)); b += b'Machine code\0'
    fix(s + 2, len(b)); d = len(b); b += bytes([0, 1, 2, 3]) + struct.pack('>HH', 960, 0) + bytes([0, 0]) + bytes(4)
    fix(d + 10, len(b)); word(0xF000); word(init); word(play)
    fix(d + 12, len(b)); a = len(b); word(org); word(len(img)); word(0); word(0); fix(a + 4, len(b)); b += img
    return bytes(b), bytes(c)
put('t.ay', ay()[0])
g = bytearray(b'PSG\x1a' + bytes(12)); p = [None] * 14
for r in F:
    g.append(255)
    for i in range(14):
        if i == 13 and r[13] != 255 or i != 13 and r[i] != p[i]: g += bytes([i, r[i]])
    p = r
put('t.psg', bytes(g))
