#!/usr/bin/env python3
"""A write protected disk: every command that writes must tell it and leave the disk alone.  wprot.py ram   (as root: chattr +i makes the image read only)"""
import subprocess, sys, os, re, shutil, tempfile
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, H + '/test')
from ep import Emu
RAM = int(sys.argv[1]); d = tempfile.mkdtemp(); A, B = d + '/a.img', d + '/b.img'
sym = {m[2]: int(m[1], 16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)', open(H + '/build/bash.map').read(), re.M)}
sh = lambda *x: subprocess.run(x, check=True, stdout=subprocess.DEVNULL)
CM = ['rm x.txt', 'rm -r d', 'rmdir e', 'mv x.txt y.txt', 'mv x.txt d', 'touch x.txt', 'touch new', 'mkdir n', 'cp x.txt z', 'echo a >x.txt', 'echo a >>x.txt', 'chmod -w x.txt', 'trash x.txt', 'sed -i s/x/y/ x.txt', 'split -l 1 x.txt',
      'mv x.txt a:/', 'sort -o x.txt x.txt', 'zip q.zip x.txt', 'tar -cf t.tar x.txt', 'tee k <x.txt', 'patch x.txt a:/p', 'unzip -o a:/z.zip', 'tar -xf a:/z.tar', 'cp -r d g', 'cp a:/x2 x.txt', 'mv a:/x2 x.txt', 'cat x.txt >>new2', 'chmod +w x.txt', 'dsk new i.img']
sh('mformat', '-C', '-i', A, '-f', '1440', '::'); sh('mformat', '-C', '-i', B, '-f', '720', '::'); sh('mcopy', '-i', A, H + '/build/BASH.COM', '::')
open(d + '/x.txt', 'w').write('x\nz\n'); sh('mcopy', '-i', B, d + '/x.txt', '::'); sh('mmd', '-i', B, '::d', '::e'); sh('mcopy', '-i', B, d + '/x.txt', '::d/f.txt')
open(d + '/s.sh', 'w').write('cp b:/x.txt x2; echo q >>x2; diff b:/x.txt x2 >p; cp x2 x.txt; zip z.zip x.txt >/dev/null; tar -cf z.tar x.txt; rm x.txt; cd b:/\nexec 3>a:/log\nt() { echo "@ $1" >&3; eval "$1" >a:/o 2>&1; echo "= $?" >&3; cat a:/o >&3; }\n'
  + ''.join("t '%s'\n" % c for c in CM) + 'ls >&3; ls d e >&3; cat x.txt >&3; echo END >&3; exec 3>&-\n')
sh('mcopy', '-i', A, d + '/s.sh', '::'); was = open(B, 'rb').read(); bad = 0
sh('chattr', '+i', B)
try:
    os.environ['EP_DISKB'] = B; e = Emu(d, RAM, disk=A, fio=False); e.boot('bash.com', wait=2500 if RAM < 200 else 3500, sym=sym); e.w(200); e.dseg = e.peek(sym['_dseg'])[0]; e.ready(sym['_ed_on'])
    e.type('. ./s.sh\n'); e.w(60)
    for _ in range(9000):
        e.dseg = e.peek(sym['_dseg'])[0]
        if e.ready(sym['_ed_on'], 1): break
    e.w(100); e.shot(d + '/end.png'); e.close()
finally: sh('chattr', '-i', B)
log = subprocess.run(['mtype', '-i', A, '::log'], capture_output=True).stdout.decode('latin-1').replace('\r', '')
if '-v' in sys.argv: print(log)
for c in CM:
    m = re.search(r'@ ' + re.escape(c) + r'\n(.*?)= (\d+)\n(.*?)(?=@ |END|\nb:|\Z)', log, re.S)
    if not m or m[2] == '0' or 'protect' not in m[3].lower(): bad += 1; print('BAD', c, m and (m[2], m[3][:150]))
if open(B, 'rb').read() != was: bad += 1; print('BAD the disk has changed')
if 'END' not in log: bad += 1; print('BAD did not finish', d)
print(RAM, bad, 'bad', d); sys.exit(bad > 0)
