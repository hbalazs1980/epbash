#!/usr/bin/env python3
"""Compiles the shell with SDCC and puts the core and the code banks into build/BASH.COM."""
import subprocess, re, os, sys, hashlib, shutil
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CORE = ['hal', 'util', 'stream', 'var', 'exec', 'main']
BANK = {1: ['parse', 'arith', 'assign'], 2: ['expand', 'table'], 3: ['b1', 'awkp'], 4: ['regex', 'txt', 'expr'], 5: ['u1'], 6: ['sed', 'u4'], 7: ['u2', 'trap'], 8: ['u3', 'hal2', 'ret'], 9: ['mc'], 10: ['ed', 'scrn', 'b0'], 11: ['awk', 'histf'], 12: ['awkn'], 13: ['mc2', 'tab', 'epsu'], 14: ['view', 'recov', 'hl'], 15: ['zip'], 16: ['tar', 'drv', 'gdat'], 17: ['games'], 18: ['zipw', 'trash', 'pack', 'memt'], 19: ['play', 'viz'], 20: ['diff'], 21: ['dsk', 'bas', 'keyt'], 22: ['bc', 'cal', 'direct', 'u4r'], 23: ['bcn', 'gpic', 'pic'], 24: ['dskc', 'loc', 'u5', 'zipn'], 25: ['mc3', 'ren'], 26: ['mus', 'sysi'], 27: ['ayz', 'wav', 'tree'], 28: ['check', 'qv'], 29: ['fatc', 'mcx'], 30: ['vdiff', 'start', 'help'], 31: ['saver', 'sync'], 32: ['asm', 'z80asm', 'z80mac'], 33: ['hexe', 'edit', 'fn'], 34: ['dasm', 'z80dis', 'mcinf', 'man'], 35: ['asmo', 'rare'], 36: ['undel', 'bench'], 37: ['paint', 'tst'], 38: ['paint2', 'exprw'], 39: ['comp'], 40: ['mcw'], 41: ['mced'], 42: ['mced2'], 43: ['mced3', 'bascg'], 44: ['mceds'], 45: ['mced4'], 46: ['mcv'], 47: ['mcv2', 'top'], 48: ['patch'], 49: ['sheet'], 50: ['sheetu'], 51: ['bascr'], 52: ['bascx', 'basc'], 53: ['bascs']}
# (126, unreachable code, is shown: SDCC 4.6.0 may be wrong about a static variable which a called function changes: make it volatile)
W = [x for n in (84, 85, 110, 154, 185, 196, 346, 357, 360) for x in ('--disable-warning', str(n))]
def run(c, **k):
    r = subprocess.run(c, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, **k)
    if r.returncode or 'error' in r.stdout.lower(): sys.exit(' '.join(c) + '\n' + r.stdout)
    return r.stdout
def newer(o, *d): return os.path.exists(o) and all(os.path.getmtime(o) > os.path.getmtime(x) for x in d)
def deps(p, seen=None):                  # the file and what it includes
    seen = seen if seen is not None else set()
    if p in seen or not os.path.exists(p): return seen
    seen.add(p)
    for m in re.findall(r'#include "([^"]+)"', open(p, encoding='utf-8', errors='replace').read()):
        q = ('src/' if not m.endswith('.inc') else 'build/') + os.path.basename(m)
        deps(q, seen)
    return seen
SD = os.path.realpath(shutil.which('sdcc') or 'sdcc')
VER = [run(['sdcc', '--version']).split('\n')[0], SD, os.path.getsize(SD) if os.path.exists(SD) else 0]      # another compiler: everything again (the one of Manjaro tells the same version as the official one, but its code is longer)
def cc(a):
    f, b = a; o = 'build/%s.rel' % f; st = 'build/%s.ok' % f
    seg = ['--codeseg', 'BANK%d' % b, '--constseg', 'BANK%d' % b] if b else []
    if b in (32, 41, 44, 46, 49, 51, 52, 53) or f in ('dasm', 'z80dis', 'patch', 'top', 'memt', 'bench', 'bascg'): seg += ['--dataseg', 'BANK%d' % b, '-DAS_MAX=255']       # its variables are in the bank, too
    if newer(st, *deps('src/%s.c' % f)) and open(st).read() == repr(seg + VER): return
    o_ = run(['sdcc', '-mz80', '-c', '--opt-code-size', *W, *seg, '-o', o, 'src/%s.c' % f])
    if o_.strip(): print(o_)
    open(st, 'w').write(repr(seg + VER))
run(['python3', 'tools/mkrt.py'])           # the library of basc
jobs = [(f, 0) for f in CORE] + [(f, b) for b in BANK for f in BANK[b]]
with ThreadPoolExecutor(os.cpu_count()) as ex: list(ex.map(cc, jobs))
# SDCC 4.6.0 may spoil HL inside of a 16-bit subtraction from a variable (x->a = b - c;): not without a word
for f, _ in jobs:
    if re.search(r'ld\tl, a\n\tpush\thl\n\tinc\thl\n\tld\ta, [^\n]*\n\tsbc\ta, \(hl\)', open('build/%s.asm' % f, errors='replace').read()): sys.exit('src/%s.c: wrong code by the compiler (see tools/link.py), write that line in another way' % f)
# the thunks: every banked function which is called by its plain name
defs = {}
for b in BANK:
    for f in BANK[b]:
        for m in re.finditer(r'^S _b_(\w+) Def', open('build/%s.rel' % f).read(), re.M): defs[m.group(1)] = b
want = set()
for f, _ in jobs: want |= set(re.findall(r'^S _(\w+) Ref', open('build/%s.rel' % f).read(), re.M))
with open('build/thunk.s', 'w') as t:
    t.write('\t.module thunk\n\t.globl bsw\n\t.area _THUNK\n')
    for n in sorted(want & set(defs)): t.write('\t.globl _b_%s\n_%s::\n\tcall bsw\n\t.db %d\n\t.dw _b_%s\n' % (n, n, defs[n], n))
for s, o in (('src/crt.s', 'crt'), ('build/thunk.s', 'thunk')): run(['sdasz80', '-plosgff', 'build/%s.rel' % o, s])
opt = ['-Wl-b_BANK%d=0x%X8000' % (b, b) for b in BANK]
run(['sdcc', '-mz80', '--no-std-crt0', '--code-loc', '0x100', '--data-loc', '0xC000', *opt, '-o', 'build/bash.ihx',
     'build/crt.rel', 'build/thunk.rel'] + ['build/%s.rel' % f for f, _ in jobs])
mem = {}; base = 0
for l in open('build/bash.ihx'):
    n, a, t = int(l[1:3], 16), int(l[3:7], 16), int(l[7:9], 16); d = bytes.fromhex(l[9:9 + 2 * n])
    if t == 4: base = int.from_bytes(d, 'big') << 16
    elif t == 0:
        for i, x in enumerate(d): mem[base + a + i] = x
sym = {}
for l in open('build/bash.map'):
    m = re.match(r'\s+([0-9A-F]{8})\s+(\S+)', l)
    if m: sym[m.group(2)] = int(m.group(1), 16)
def img(lo, hi):
    k = [a for a in mem if lo <= a < hi]
    return bytearray(mem.get(a, 0) for a in range(lo, max(k) + 1)) if k else bytearray()
core = img(0x100, 0x10000)
# The EXOS 2.x starts a .COM with the interrupts on; one in the wrong 0.1 ms hangs the machine, and the length of the file decides the moment.
# So this fills the core up to a length that has been tried (test/indit.py; crt.s: first). After a change of it: all RAM sizes, German ROMs too.
PAD = int(os.environ.get('PAD', '0'))
core += bytes(max(0, PAD - len(core))); top = 0x100 + len(core)
if top > 0x8000: print('CORE TOO BIG by', top - 0x8000)
def guard():                      # src/guard.s as a relocatable module (EXOS type 7): made for two addresses, the words that differ are relocated
    def asm(b):
        run(['sdasz80', '-plosgff', 'build/guard%d.rel' % b, 'src/guard.s']); run(['sdcc', '-mz80', '--no-std-crt0', '--code-loc', '0x%X' % (0x4000 + b), '-o', 'build/guard%d.ihx' % b, 'build/guard%d.rel' % b]); m = {}
        for l in open('build/guard%d.ihx' % b):
            n, a = int(l[1:3], 16), int(l[3:7], 16)
            if l[7:9] == '00': m.update((a + i - b - 0x4000, x) for i, x in enumerate(bytes.fromhex(l[9:9 + 2 * n])))
        return m
    r, q = asm(0), asm(0x1111); s = ''; i = 0; n = max(r) + 1
    while i < n:                  # bits: 0 byte; 100 word (+ its address); 110 end
        if r[i] == q[i]: s += '0' + format(r[i], '08b'); i += 1
        else: v = ((r[i] | r[i + 1] << 8) - 0x4000 - i) & 0xFFFF; s += '100' + format(v & 255, '08b') + format(v >> 8, '08b'); i += 2
    s += '110'; s += '0' * (-len(s) % 8)
    return bytes([0, 7]) + n.to_bytes(2, 'little') + bytes(10) + (16 + len(s) // 8).to_bytes(2, 'little') + bytes(int(s[k:k + 8], 2) for k in range(0, len(s), 8))      # 14-15: where the program begins, for the loader of EPBASH
G = guard()
out = bytearray(); tab = []
for b in BANK:
    d = img((b << 16) + 0x8000, (b << 16) + 0x10000)
    lim = 0x3B80 if b == 10 else 0x3C00 if b in (19, 26) else 0x3F40 if b == 27 else 0x3A00 if b == 31 else 0x4000          # (scrn.c keeps the character set behind the code)
    if len(d) > lim: print('BANK %d TOO BIG by %d' % (b, len(d) - lim))
    tab.append((len(G) + 16 + len(core) + len(out), len(d))); out += d
end = len(G) + 16 + len(core) + len(out)
bid = hashlib.md5(core + out).digest()[:8]
o = sym['_banktab'] - 0x100
for off, n in [(end, 0)] + tab: core[o:o + 6] = off.to_bytes(4, 'little') + n.to_bytes(2, 'little'); o += 6
o = sym['_buildid'] - 0x100; core[o:o + 8] = bid
# the resident part: assembled for two addresses, the words that differ need relocation
def asm(base):
    run(['sdasz80', '-plosgff', 'build/ret%d.rel' % base, 'src/ret.s'])
    run(['sdcc', '-mz80', '--no-std-crt0', '--code-loc', '0x%X' % (0x4000 + base), '-o', 'build/ret%d.ihx' % base, 'build/ret%d.rel' % base])
    m = {}
    for l in open('build/ret%d.ihx' % base):
        n, a, t = int(l[1:3], 16), int(l[3:7], 16), int(l[7:9], 16)
        if t == 0:
            for i, x in enumerate(bytes.fromhex(l[9:9 + 2 * n])): m[a + i - base - 0x4000] = x
    return m
r0, r1 = asm(0), asm(0x1111)
rn = max(r0) + 1; RET = rn + 6139               # the code and the empty store
assert RET <= 0x4000 - 0x2400, 'ret.s + STORE too big: at 128 KB EPZ80 keeps its texts in 0000-23FF of this segment, below the resident part'
bits = ''; i = 0
while i < rn:                                   # 0 byte; 100 word (+ its address)
    w = r0[i] | r0.get(i + 1, 0) << 8
    if r0[i] != r1[i]:
        assert (r1[i] | r1[i + 1] << 8) - w == 0x1111
        v = (w - 0x4000 - i) & 0xFFFF; bits += '100' + format(v & 255, '08b') + format(v >> 8, '08b'); i += 2
    else: bits += '0' + format(r0[i], '08b'); i += 1
bits += '110'; bits += '0' * (-len(bits) % 8)
ret = bytes([0, 7]) + RET.to_bytes(2, 'little') + bytes(12) + bytes(int(bits[k:k + 8], 2) for k in range(0, len(bits), 8)) + bytes([0, 10]) + bytes(14)
open('build/ret.ext', 'wb').write(ret)
open('build/BASH.COM', 'wb').write(G + bytes([0, 5]) + len(core).to_bytes(2, 'little') + bytes(12) + core + out + bid + ret)
print('core ends at %04X; fixed page 0 part %04X; heap from %04X; banks: %s; file %d' % (top, sym['fstk'] if 'fstk' in sym else 0, sym['_heap_beg'], ' '.join(str(n) for _, n in tab), end + 8 + len(ret)))
if sym['_heap_beg'] > 0xC7C0: print('DATA TOO BIG')
if sym['_heap_beg'] > 0xC7C0 or top > 0x8000 or any(n > 0x4000 for _, n in tab) or sym['fstk'] > 0x4000: sys.exit(3)      # (build.sh: too big)
