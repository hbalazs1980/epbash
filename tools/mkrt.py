#!/usr/bin/env python3
"""The runtime library of basc (src/rt/basrt.s): build/basrt.bin and build/rt.inc (the addresses for basc.c)."""
import subprocess, re, os, sys
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); os.makedirs('build', exist_ok=True)
S = 'src/rt/basrt.s'
if all(os.path.exists(o) and os.path.getmtime(o) > max(os.path.getmtime(S), os.path.getmtime(__file__)) for o in ('build/basrt.inc', 'build/rt.inc')): sys.exit()
def run(*c):
    r = subprocess.run(c, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if r.returncode or 'rror' in r.stdout: sys.exit(r.stdout)
run('sdasz80', '-plosgff', 'build/basrt.rel', S)
run('sdcc', '-mz80', '--no-std-crt0', '--code-loc', '0x100', '-o', 'build/basrt.ihx', 'build/basrt.rel')
m = {}
for l in open('build/basrt.ihx'):
    n, a, t = int(l[1:3], 16), int(l[3:7], 16), int(l[7:9], 16)
    if t == 0:
        for i, x in enumerate(bytes.fromhex(l[9:9 + 2 * n])): m[a + i] = x
b = bytes(m.get(a, 0) for a in range(0x100, max(m) + 1))
sym = {}
for l in open('build/basrt.map'):
    k = re.match(r'\s+([0-9A-F]{8})\s+(\w+)', l)
    if k: sym[k.group(2)] = int(k.group(1), 16)
end = sym['rtend']; b = b[:end - 0x100].ljust(end - 0x100, b'\0')
open('build/basrt.bin', 'wb').write(b)
open('build/basrt.inc', 'w').write(','.join(str(x) for x in b))
with open('build/rt.inc', 'w') as f:
    f.write('/* made by tools/mkrt.py */\n#define RT_SIZE %d\n' % len(b))
    for n, v in re.findall(r'^(\w+)\t= (?:RV|hstk)\+(\d+)', open(S).read(), re.M): f.write('#define V_%s 0x%04X\n' % (n, 0xFC00 + int(v)))
    for n in re.findall(r'^(\w+)::', open(S).read(), re.M): f.write('#define R_%s 0x%04X\n' % (n, sym[n]))
