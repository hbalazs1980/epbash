#!/usr/bin/env python3
"""Makes demo/SAIL.PT3, the own tune of EPBASH for the play command (a ProTracker 3 module, written by this program).
  tools/mktune.py OUT.PT3          demo/SAIL.PT3
  tools/mktune.py OUT.PT3 2        demo/HARBOUR.PT3"""
import struct, sys

NAMES = {n: i for i, n in enumerate(['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'])}
def note(s): return NAMES[s[:-1]] + 12 * (int(s[-1]) - 1)

# a sample: loop, then (volume, tone, noise, noise value, change of the period, volume slide, envelope)
def smp(loop, rows):
    b = bytes([loop, len(rows)])
    for r in rows:
        v, tone, noise, nv, dt, sl, env = (list(r) + [1, 0, 0, 0, 0, 0][len(r) - 1:])[:7]
        b0 = (0 if env else 1) | (nv & 31) << 1 | (0x80 if sl else 0) | (0x40 if sl > 0 else 0)
        b1 = v | (0 if tone else 0x10) | (0 if noise else 0x80)
        b += bytes([b0, b1]) + struct.pack('<h', dt)
    return b
S = {
    1: smp(4, [(15,), (14,), (13,), (12,), (11, 1, 0, 0, 1), (11, 1, 0, 0, 2), (11, 1, 0, 0, 1), (11,), (11, 1, 0, 0, -1), (11, 1, 0, 0, -2), (11, 1, 0, 0, -1), (11,)]),   # lead with vibrato
    2: smp(9, [(13,), (12,), (11,), (10,), (9,), (8,), (7,), (6,), (5,), (4,)]),               # plucked arpeggio
    3: smp(5, [(15,), (15,), (14,), (13,), (12,), (11,)]),                                       # bass
    4: smp(6, [(15, 1, 0, 0, 200), (15, 1, 0, 0, 500), (14, 1, 0, 0, 900), (12, 1, 0, 0, 1400), (9, 1, 0, 0, 1900), (5, 1, 0, 0, 2400), (0,)]),   # bass drum
    5: smp(7, [(15, 1, 1, 6, 100), (14, 0, 1, 8), (12, 0, 1, 9), (10, 0, 1, 10), (7, 0, 1, 11), (4, 0, 1, 12), (2, 0, 1, 12), (0, 0)]),     # snare
    6: smp(3, [(9, 0, 1, 1), (5, 0, 1, 1), (2, 0, 1, 1), (0, 0)]),                             # hi-hat
    7: smp(0, [(15, 1, 0, 0, 0, 0, 1)]),                                                         # the envelope of the AY
}
O = {0: (0, [0]), 1: (0, [0, 4, 7]), 2: (0, [0, 3, 7]), 3: (0, [0, 12])}

def channel(ev, rows):                                  # ev: {row: bytes of the line}
    out, keys = b'', sorted(ev)
    if keys[0]: out += b'\xb1' + bytes([keys[0]]) + b'\xd0'
    last = keys[0]
    for i, k in enumerate(keys):
        gap = (keys[i + 1] if i + 1 < len(keys) else rows) - k
        if gap != last or i == 0: out += b'\xb1' + bytes([gap])
        out += ev[k]; last = gap
    return out
N = lambda n, s=None, o=None, v=None: (b'' if s is None else bytes([0xD0 + s])) + (b'' if o is None else bytes([0x40 + o])) + (b'' if v is None else bytes([0xC0 + v])) + bytes([0x50 + note(n)])
E = lambda n, form: bytes([0xB1 + form]) + struct.pack('>H', max(1, round(PER(note(n)) / 16))) + bytes([0xD0 + 7]) + bytes([0x50 + note(n)])
PER = lambda i: 1773400 / 16 / (32.703 * 2 ** (i / 12))
off = b'\xc0'

TWO = len(sys.argv) > 2 and sys.argv[2] == '2'
chords = [('D', 2), ('C', 1), ('A#', 1), ('A', 1), ('D', 2), ('C', 1), ('F', 1), ('A', 1)] if TWO else [('A', 2), ('F', 1), ('C', 1), ('G', 1), ('A', 2), ('F', 1), ('D', 2), ('E', 1)]
def bass(buzz):
    ev = {}
    for i, (c, _) in enumerate(chords):
        r = i * 8
        ev[r] = N('C3', 4, 0, 15); n = c + '2'
        for k, up in ((2, 0), (3, 0), (5, 1), (6, 0)):
            m = c + ('3' if up else '2'); ev[r + k] = E(m, 8) if buzz else b'\xb0' + N(m, 3, 0, 14)
        if buzz: ev[r] = b'\xb0' + ev[r]
        ev[r + 4] = b'\xb0' + N('C4', 5, 0, 14)
    return ev
def arp(vol=11):
    ev = {}
    for i, (c, o) in enumerate(chords):
        for k in range(4): ev[i * 8 + k * 2] = N(c + ('4' if k & 1 else '5'), 2, o, vol)
    return ev
def lead(txt, first=b''):
    ev, r = {}, 0
    for w in txt.split():
        n, d = w.split(':'); slide = n.startswith('~'); n = n.lstrip('~')
        if n == '-': ev[r] = off
        elif slide: ev[r] = b'\x02' + bytes([0x50 + note(n)]) + b'\x01\x00\x00' + struct.pack('<h', 12)     # glides there from the last note
        else: ev[r] = N(n, 1, 0, 14)
        r += int(d)
    assert r == 64, r
    return ev
A = 'E5:6 D5:2 A5:6 G5:2 F5:4 E5:4 G5:6 E5:2 D5:4 B4:4 C5:6 B4:2 D5:6 F5:2 E5:4 -:4'
B = 'A5:6 B5:2 C6:4 A5:4 G5:6 E5:2 D5:8 A5:4 C6:4 ~A5:6 G5:2 F5:6 A5:2 G#5:4 ~B5:4'
if TWO:
    A = 'D5:4 F5:2 A5:2 G5:4 E5:4 F5:4 D5:2 F5:2 E5:6 C#5:2 F5:4 A5:4 G5:2 A5:2 G5:4 F5:4 C6:4 A5:6 -:2'
    B = 'D6:4 A5:4 C6:4 G5:4 A#5:4 F5:4 ~A5:8 D6:2 C6:2 A5:4 G5:4 C6:4 A5:4 F5:4 E5:4 C#5:4'
empty = {0: off}
pats = [(arp(9), bass(0), empty), (arp(), bass(0), lead(A)), (arp(), bass(1), lead(B)), (arp(9), bass(1), empty)]
order, loop = [0, 1, 1, 2, 1, 2, 3, 0], 1

def module():
    pos = bytes(p * 3 for p in order) + b'\xff'
    base = 201 + len(pos); table, body = b'', b''
    pp = base + len(pats) * 6
    for p in pats:                                       # every channel of a pattern ends with a zero
        for c in p: table += struct.pack('<H', pp + len(body)); body += channel(c, 64) + b'\0'
    at = pp + len(body); sp, op = [0] * 32, [0] * 16
    for k, s in S.items(): sp[k] = at; body += s; at += len(s)
    sp[0] = sp[1]
    for k, (l, r) in O.items(): op[k] = at; s = bytes([l, len(r)]) + bytes(r); body += s; at += len(s)
    op = [x or op[0] for x in op]; sp = [x or sp[1] for x in sp]
    head = b'ProTracker 3.5 compilation of ' + (b'Harbour Dance' if TWO else b'Sailing Home').ljust(32) + b' by ' + b'EPBASH'.ljust(32) + b' ' + bytes([0, 5 if TWO else 6, len(order), loop]) + struct.pack('<H', base)
    assert len(head) == 105, len(head)
    return head + struct.pack('<32H', *sp) + struct.pack('<16H', *op) + pos + table + body

if __name__ == '__main__':
    m = module(); open(sys.argv[1], 'wb').write(m); print(sys.argv[1], len(m), 'bytes')
