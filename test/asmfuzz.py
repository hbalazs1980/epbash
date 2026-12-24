#!/usr/bin/env python3
"""two versions of asm on the PC (hostbash) must do the same with the same sources, good and broken ones: bytes, listing, messages.
asmfuzz.py OLD_HOSTBASH NEW_HOSTBASH SEED N"""
import subprocess, sys, os, random, re, tempfile
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); old, new = sys.argv[1:3]; s0, n = int(sys.argv[3]), int(sys.argv[4])
t = open(H + '/test/asmtest.py').read(); g = {}; exec(t[t.index("r8='b c"):t.index("random.seed(5)")].replace('L=[]; add=L.append', 'L=[]; add=L.append'), g); L = g['L']
W = 'ld jp jr djnz call ret rst inc dec push pop ex add adc sub sbc and xor or cp nop halt exx rlca neg ldir rlc bit res set in out im exos org equ db dw ds end defl if else endif ifdef ifndef macro endm rept include incbin'.split()
O = "a b c d e h l i r f m af af' bc de hl sp ix iy ixh hx xh ixl lx yl iyh (hl) (ix) (ix+5) (iy-3) (bc) (de) (sp) (c) (lab) (n8) lab later n8 undef $ $+3 5 0x12 12h 101b 17q 0ffh $ff #1f %101 'a' \"ab\" 'it''s' -1 300 65535 nz z nc c po pe p m .x .y (1+2)*3 ( ) , ;x : = 1bh 9b 0xg 12z".split()
def line(R):
    k = R.random(); lb = R.choice(['', '', '', 'l%d: ' % R.randrange(40), '.%s: ' % R.choice('xyz'), 'n%d ' % R.randrange(40)]) or ' '
    if k < .55: return lb + R.choice(L)
    if k < .75: return lb + R.choice(W) + ' ' + ','.join(R.choice(O) for _ in range(R.choice([0, 1, 1, 2, 2, 3])))
    if k < .85:
        x = list(lb + R.choice(L)); i = R.randrange(len(x) + 1)
        if R.random() < .5 and x: x.pop(min(i, len(x) - 1))
        else: x.insert(i, R.choice(" ,();:'\"+-xh0$.\t"))
        return ''.join(x)
    if k < .9: return '%s jr %s' % (lb, R.choice(['l%d' % R.randrange(40), '.x', '.y', 'later', '$-2']))
    if k < .93: return 'M%d MACRO p\n ld a,p\n.x djnz .x\n jr z,.e\n ld hl,later+p\n.e nop\n ENDM\n M%d 4\n M%d n8' % ((R.randrange(6),) * 3)
    if k < .95: return 'v defl v2\nv2 defl 5\n rept %d\n dw v2,later+v2\n.x jr .y\nv2 defl v2+1\n.y nop\n endm' % R.randrange(4) if R.random() < .5 else 'w%d defl %d\n dw later+w%d' % ((R.randrange(3), R.randrange(9)) + (R.randrange(3),))
    if k < .97: return R.choice([' if n8\n dw later\n else\n foo\n endif', ' ifdef later\n nop\n else\n halt\n endif', ' org $+%d' % R.randrange(400), ' ds %d,%s' % (R.randrange(500), R.choice(['1', 'later', '0xff'])), ' exos 1', ' include "i.inc"', ' incbin "b.bin"'])
    return R.choice(['; text', '', ' db ' + ','.join(str(R.randrange(256)) for _ in range(70)), ' ld a,(hl) ; ' + 'long ' * 60])
def src(seed):
    R = random.Random(seed); good = seed % 3
    r = [' org 100h' if R.random() < .8 else '', 'n8 equ 3', 'lab:']
    if good:                              # only right lines: labels are unique
        for i in range(R.choice([3, 30, 200])):
            x = R.choice(L); k = R.random()
            if k < .9: r.append(('g%d: ' % i if i % 4 == 0 else ' ') + x)
            else: r += [y for y in line(random.Random(R.random())).split('\n')] if 0 else [R.choice([' jp g0', ' ld hl,(later+1)', ' dw later,lab,$', '.x jr .y\n.y djnz .x\nu%d: nop' % i, ' ds %d,later&255' % R.randrange(9), ' ds 30', ' incbin "b.bin"', ' org $+7'])]
            if good == 2 and k > .97: r.append('Q%d MACRO p\n ld a,p\n.x djnz .x\n jr z,.e\n ld hl,later+p\n.e nop\n ENDM\n Q%d 4\n Q%d n8\n rept 3\n Q%d 1\n call later\n endm' % (i, i, i, i))
        r = [x for x in r if 'jr z,$' not in x or 1]
    else: r += [line(R) for _ in range(R.choice([5, 40, 150]))]
    return '\n'.join(r) + '\nlater: nop\n'
def one(seed):
    s = src(seed); res = []; d = tempfile.mkdtemp()
    for b, o in ((old, ''), (new, ''), (old, '-l k.lst '), (new, '-l k.lst ')):
        w = '%s/%d' % (d, len(res)); os.makedirs(w); open(w + '/k.asm', 'w').write(s); open(w + '/i.inc', 'w').write(' ld bc,later\ni1 nop\n'); open(w + '/b.bin', 'wb').write(bytes(range(256)) * 3)
        r = subprocess.run([b, '-c', 'asm -e %sk.asm; echo $? "$ASMERR"' % o], cwd=w, capture_output=True); f = lambda q: open(w + '/' + q, 'rb').read() if os.path.exists(w + '/' + q) else None
        res.append((r.stdout, r.stderr[:3000], f('k.com'), f('errors.err'), f('k.lst') if o else 0))
    subprocess.run(['rm', '-r', d])
    ok = res[0] == res[1] and res[2] == res[3] and res[0][2] == res[2][2]
    if not ok: open('/tmp/asmfuzz_%d.asm' % seed, 'w').write(s); print('seed', seed, 'DIFFERENT', [(a[0][-200:], a[1][-200:], len(a[2] or b'')) for a in res[:2]], flush=True)
    return ok, res[0][2] is not None
with ThreadPoolExecutor(4) as ex: r = list(ex.map(one, range(s0, s0 + n)))
print('bad', sum(not a for a, _ in r), 'of', n, '(%d good programs)' % sum(b for _, b in r)); sys.exit(any(not a for a, _ in r))
