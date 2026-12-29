"""Interactive wrapper around the headless ep128emu runner (test/ephx.cpp).
EPHX = the runner, ROMS = the ROM directory."""
import subprocess, os, re, shutil
EPHX = os.environ.get('EPHX', '/root/w/ephx'); ROMS = os.environ.get('ROMS', '/root/w/roms')
rows = ["n\\bcvxz", "h\x01gdfsa", "uqyrtew", "7164532", "", "8\x019-0^", "j\x01k;l:]", "", "m\x01,/.\x01 ", "i\x01o@p["]
km = {}
for r, s in enumerate(rows):
    for b, c in enumerate(s):
        if c != '\x01': km[c] = (r*8+b, False)
for c in 'abcdefghijklmnopqrstuvwxyz': km[c.upper()] = (km[c][0], True)
for k, v in {'!':'1','"':'2','#':'3','$':'4','%':'5','&':'6',"'":'7','(':'8',')':'9','_':'0',
             '=':'-','~':'^','`':'@','{':'[','+':';','*':':','}':']','<':',','>':'.','?':'/','|':'\\'}.items():
    km[k] = (km[v][0], True)
special = {'ESC':0x1F,'ENTER':0x3E,'UP':0x3B,'DOWN':0x39,'LEFT':0x3D,'RIGHT':0x3A,'ERASE':0x2E,'DEL':0x41,
           'F4':0x20,'F8':0x21,'F3':0x22,'F6':0x23,'F5':0x24,'F7':0x25,'F2':0x26,'F1':0x27,'TAB':0x17,'INS':0x47,'STOP':0x38,'SPACE':0x46}
SHIFT, CTRL = 0x07, 0x0F
class Emu:
    def __init__(s, wd, ram=1600, disk=None, fio=True):
        env = dict(os.environ, EP_RAM=str(ram))
        if disk: env['EP_DISK'] = disk
        if not fio: env['EP_NOFIO'] = '1'
        s.wd = wd; s.args = (wd, ram, disk, fio)
        s.p = subprocess.Popen([EPHX, ROMS, wd, '-'], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, cwd=wd, env=env)
    def c(s, *cmds):
        for x in cmds: s.p.stdin.write(x + '\n')
        s.p.stdin.write('sync\n'); s.p.stdin.flush()
        r = []
        while True:
            l = s.p.stdout.readline()
            if not l: raise RuntimeError('emulator died')
            l = l.rstrip('\n')
            if l == 'OK': return r
            if l: r.append(l)
    def w(s, n): s.c('wait %d' % n)
    def key(s, code, mods=(), hold=3, gap=3):
        o = ['down %02X' % m for m in mods]
        if mods: o.append('wait 2')
        o += ['down %02X' % code, 'wait %d' % hold, 'up %02X' % code]
        if mods: o.append('wait 2')
        o += ['up %02X' % m for m in mods] + ['wait %d' % gap]
        s.c(*o)
    def type(s, t, gap=3):
        for m in re.finditer(r'\{([A-Z][A-Z0-9]+|[CS]-[^}]+)\}|(.)', t, re.S):
            if m.group(1):
                tok = m.group(1); mods = []
                while tok[:2] in ('C-', 'S-'): mods.append(CTRL if tok[0] == 'C' else SHIFT); tok = tok[2:]
                if tok in special: s.key(special[tok], mods, gap=gap)
                else: s.key(km[tok][0], mods + ([SHIFT] if km[tok][1] else []), gap=gap)
            elif m.group(2) == '\n': s.key(special['ENTER'], gap=gap)
            elif m.group(2) == '#': s.key(km['3'][0], [CTRL], gap=gap)          # (since 1.20.4; SHIFT+3 is the pound sign)
            elif m.group(2) == '£': s.key(km['3'][0], [SHIFT], gap=gap)
            else:
                code, sh = km[m.group(2)]; s.key(code, [SHIFT] if sh else [], gap=gap)
    def peek(s, a, n=1): return [int(x, 16) for x in ' '.join(s.c('peek %X %X' % (a, n))).split()]
    def speek(s, seg, a, n):
        r = []
        for l in s.c('speek %X %X %X' % (seg, a, n)): r += [int(x, 16) for x in l.split(':')[1].split()]
        return r
    def shot(s, name):
        from PIL import Image
        s.c('shot /tmp/_%d.ppm' % os.getpid())
        Image.open('/tmp/_%d.ppm' % os.getpid()).crop((0, 40, 768, 560)).save(name)
        os.remove('/tmp/_%d.ppm' % os.getpid())
    def ready(s, addr, n=400):
        """wait until the line editor waits for a key (addr = _ed_on)"""
        for i in range(n):
            s.w(10)
            if s.speek(s.dseg, addr & 0x3FFF, 1) == [1]: return True
        return False
    def boot(s, prog, wait=700, sym=None):
        """starts prog from BASIC. With sym (the symbols of BASH.COM) it waits for the prompt too, and tries again at another moment when that does
        not come: the program loader of EXOS keeps its stack where the interrupt routine of EXOS has its own, so about one load of fifty crashes the machine,
        always at the same frame, before a byte of our code has run"""
        for k in range(4):
            s.w(wait + 10 * k); s.key(special['SPACE']); s.w(500 if os.environ.get('EP_BRD') else 150)
            s.type('load "%s"\n' % prog)
            if not sym: return True
            for _ in range(500):
                s.w(10); s.dseg = s.peek(sym['_dseg'])[0]
                if s.dseg and s.speek(s.dseg, sym['_ed_on'] & 0x3FFF, 1) == [1]: return True
            print('(start %d failed)' % (k + 1), flush=True); s.close(); s.__init__(*s.args)
        return False
    def close(s):
        try: s.p.stdin.close(); s.p.wait(5)
        except Exception: s.p.kill()
