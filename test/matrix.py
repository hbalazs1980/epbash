"""matrix.py TAG RAM ini|bas Q|M uk|20|de: the way of a user on a card with 12 partitions: start, PATH, versions, the other five programs, letters in the drive list of mc, rm of the EPSUITE folder,
the BASIC and back. The shell is on Q:, the programs and EPSUITE on Q: or on M:. What the shell says goes into files on the card and is compared here. SHELL_COM = BASH.COM, CARD = an unpacked EPSUITE_x_kartya.zip, SUITE = the EPSUITE directory of EPSUITE_x.zip."""
import sys, os, subprocess, shutil, re
tag, ram, how, lay, rom = sys.argv[1:6]; ram = int(ram); E = os.environ
if rom == 'de': E.update(EP_EXOS={128: 'exos21.rom', 256: 'exos232uk.rom', 640: 'exos232uk.rom', 1600: 'exos24brd.rom'}[ram], EP_BRD='43' if ram > 640 else '04', EP_EXDOS='exdos14isdos10uk-brd.rom', KB='de')
if rom == '20': E['EP_EXOS'] = 'exos20.rom'
sys.path.insert(0, '/root/w/epsuite/test'); os.chdir('/root/w/epsuite')
from ep import *; from PIL import Image
B = E.get('SHELL_COM', '/tmp/t5/build/BASH.COM'); K = E.get('CARD', '/tmp/k16/z'); W = (6000 if ram > 700 else 2500) if rom == '20' else 1000
wd = '/tmp/mx_' + tag; shutil.rmtree(wd, ignore_errors=True); os.makedirs(wd)
def d(n, f):
    p = wd + '/' + n; os.makedirs(p)
    for a, b in f.items():
        os.makedirs(os.path.dirname(p + '/' + a), exist_ok=True)
        open(p + '/' + a, 'wb').write(b if isinstance(b, bytes) else open(b, 'rb').read())
    return n + ':31.7:' + p
D = lay.lower(); prog = {'BIN/' + x: K + '/BIN/' + x for x in os.listdir(K + '/BIN')}
prog['EPSUITE/EPSUITE.COM'] = E.get('SUITE', '/tmp/z16/z/EPSUITE') + '/EPSUITE.COM'
ver = {n: re.search(rb'(\d[\d.]*) +build \d', open(p, 'rb').read(32768))[1].decode() for n, p in
       [(x, K + '/BIN/%s.COM' % x.upper()) for x in ('epvi', 'epz80', 'epba', 'epdiag')] + [('epsuite', prog['EPSUITE/EPSUITE.COM']), ('bash', B)]}; ver['epbash'] = ver['bash']
t = 'O=q:/o\r\npwd > $O/1\r\necho $PATH >> $O/1\r\nwhich epvi epz80 epba epdiag epsuite >> $O/1\r\nfor p in epvi epz80 epba epdiag epsuite bash epbash; do\r\n  echo $p $($p -v) $($p --version) $? >> $O/2\r\ndone\r\nepsuite --all-versions > $O/3\r\necho $? >> $O/3\r\n'
q = {'BASH.COM': B, 'BASH.RC': b'PATH=".;%s:/bin;%s:/epsuite"\r\nalias qq="echo RCOK"\r\n' % (D.encode(), D.encode()), 'O/X': b'x', 'T.SH': t.encode()}
for x in ('BASH.MAN', 'MC.MNU', 'MC.EXT', 'GAMES.DAT'): q[x] = K + '/' + x
m = {'A/B/B.BAS': b'10 PRINT 5\r\n20 END\r\n', 'G.TXT': b'm'}
(q if lay == 'Q' else m).update(prog)
u = {'G.TXT': b'f'}
if how == 'ini': u['EXDOS.INI'] = b'Q:\r\nLOAD BASH.COM\r\n'
parts = [d('UTIL', u)] + ['P%d:16' % i for i in range(1, 7)] + [d('DEMO1', m), 'DEMO2:16', 'MEDIA1:16', 'MEDIA2:16', d('FREE', q)]
class C: pass
c = C(); c.wd = wd; c.img = wd + '/card.img'; subprocess.run([sys.executable, '/root/w/bash/test/mksd.py', c.img] + parts, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
e = T(c, ram=ram); k = 3 if ram < 200 else 1; P = []; e.w(W); e.key(eprun.special['SPACE'])
def s(): e.shot(wd + '/s.png'); P.append(Image.open(wd + '/s.png').convert('RGB'))
def t(x, w): e.type(x); e.w(w * k); s()
if how == 'bas': e.w(1000 + W); e.type('load "q:bash.com"\n')
e.w(1800 + 2 * W); s()
t('cd m:/a/b;bash q:/t.sh\n', 2600); t('qq > q:/o/4;pwd >> q:/o/4\n', 100)
t('epvi q:/o/uj.txt\n', 700); t('iszia{ESC}:wq\n', 900); t('pwd >> q:/o/4\n', 80)
t('epz80\n', 1100)       # (128 KB: a message, its lessons do not fit any more)
if k == 1: t('\n', 300); t('{ESC}', 500); t('{ESC}', 1000)
t('pwd >> q:/o/4\n', 100)
t('epba b.bas\n', 1200); t('\n', 300); t('{ESC}', 500); t('{ESC}', 1000); t('pwd >> q:/o/4\n', 100)
t('epdiag q:/o/diag.txt\n', 4000 if ram < 200 else 9500); t('pwd >> q:/o/4\n', 100)
t('mc\n', 700)
for i, x in enumerate('fmpq'): e.type('{C-l}'); e.w(60); e.type(x); e.w(250 * k); t('pwd >> q:/o/5\n', 200); t(' ', 250)      # (a key after a command in mc)
t('{C-l}', 200); t('m', 250); t('epvi g.txt\n', 1100); t(':q\n', 1300); t('pwd >> q:/o/5\n', 200); t(' ', 250)
t('epdiag -v >> q:/o/5\n', 200); t(' ', 250); t('{C-o}', 200); t('pwd >> q:/o/5\n', 100); t('{C-o}', 300); t('exit\n', 300)
t('rm -r %s:/epsuite\n' % D, 200); t('epdiag q:/o/diag2.txt\n', 4000 if ram < 200 else 9500); t('echo $PATH > q:/o/6;epsuite --all-versions >> q:/o/6 2>&1;epvi -v >> q:/o/6\n', 300)
t('exit\n', 1300); t('print 6*7\n', 60); t(':bash\n', 1800 + W); t('qq > q:/o/7;epvi --version >> q:/o/7;pwd >> q:/o/7\n', 200); e.w(100); e.close()
sys.path.insert(0, '/root/w/bash/test'); import fatcheck
O = offs(c.img); G = {}; bad = []
for i, (o, n) in enumerate(O):
    b, f, _ = fatcheck.check(c.img, o); bad += ['FAT %d: %s' % (i, x) for x in b]
    if i == 11: G = {a.upper().lstrip('/'): v.decode('latin1').replace('\r', '') for a, v in f.items() if '/O/' in ('/' + a.upper().lstrip('/'))}
def want(n, w):
    g = G.get('O/' + n, '<none>')
    if g != w: bad.append('%s:\n got  %r\n want %r' % (n, g, w))
pre = 'm:/a/b\n'
want('1', pre + '.;%s:/bin;%s:/epsuite\n' % (D, D) + ''.join('%s:/bin/%s.com\n' % (D, x) for x in ('epvi', 'epz80', 'epba', 'epdiag')) + D + ':/epsuite/epsuite.com\n')
want('2', ''.join('%s %s %s 0\n' % (x, ver[x], ver[x]) for x in ('epvi', 'epz80', 'epba', 'epdiag', 'epsuite', 'bash', 'epbash')))
want('3', ''.join('%-9s%-9s%s\n' % (a.upper(), ver[a if a != 'epbash' else 'bash'], b) for a, b in [('epbash', 'q:/bash.com')] + [(x, '%s:/bin/%s.com' % (D, x)) for x in ('epvi', 'epz80', 'epba', 'epdiag')] + [('epsuite', D + ':/epsuite/epsuite.com')]) + '0\n')
want('UJ.TXT', 'szia\n'); want('4', 'RCOK\n' + pre * 5); want('5', 'f:/\nm:/a/b\np:/\nq:/\n' + pre + ver['epdiag'] + '\n' + pre)
want('6', '.;%s:/bin\nbash: epsuite: command not found\n%s\n' % (D, ver['epvi'])); want('7', 'RCOK\n%s\n' % ver['epvi'] + 'q:/\n')
for x in ('DIAG.TXT', 'DIAG2.TXT'):
    if len(G.get('O/' + x, '')) < 400: bad.append(x + ' missing or short')
n = 7; o = Image.new('RGB', (n * 384, 262 * -(-len(P) // n)))
for i, p in enumerate(P): o.paste(p.resize((382, 260), Image.LANCZOS), (i % n * 384, i // n * 262))
o.save('/tmp/mx_%s.png' % tag); os.remove(c.img); print('matrix', *sys.argv[1:6], 'BAD' if bad else 'OK'); print('\n'.join(bad))
