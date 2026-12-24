#!/usr/bin/env python3
"""dasm and asm there and back: the bytes must be the same. dasmfuzz.py HOSTBASH [N] file.com ...  : the files, then N random programs (raw bytes and mixtures of real code)"""
import subprocess, sys, os, random, tempfile
hb = os.path.abspath(sys.argv[1]); N = int(sys.argv[2]); D = tempfile.mkdtemp(); bad = 0
files = [os.path.abspath(f) for f in sys.argv[3:]]
def rt(b, args='', back='', tag=''):
    global bad
    open(D + '/p.com', 'wb').write(b)
    r = subprocess.run([hb, '-c', f'dasm -f -o q.asm {args} p.com && asm -q {back} -o r.com q.asm'], cwd=D, capture_output=True, text=True)
    c = open(D + '/r.com', 'rb').read() if os.path.exists(D + '/r.com') else b''
    want = b if back or b[:2] != b'\0\5' else b[:16 + int.from_bytes(b[2:4], 'little')]
    if want[:2] == b'\0\5' and not back: c, want = c[16:], want[16:]
    if r.returncode or c != want:
        bad += 1; k = next((i for i in range(min(len(c), len(want))) if c[i] != want[i]), -1)
        print('BAD', tag, args, len(b), r.returncode, 'at', k, (r.stdout + r.stderr)[-300:]); open('/tmp/das_bad%d.com' % bad, 'wb').write(b)
    if os.path.exists(D + '/r.com'): os.remove(D + '/r.com')
    return r.stdout.strip()
code = []
for f in files:
    b = open(f, 'rb').read(); print(os.path.basename(f), rt(b, tag=f)); code.append(b[16:20000])
R = random.Random(N)
for i in range(N):
    n = R.choice([1, 2, 3, 40, 127, 128, 129, 500, 1023, 1024, 1025, 3000])
    k = R.randrange(4)
    if k == 0 or not code: b = R.randbytes(n)
    elif k == 1: c = R.choice(code); o = R.randrange(max(1, len(c) - n)); b = c[o:o + n]
    elif k == 2: b = b''.join(R.choice([R.randbytes(3), bytes([R.choice([0xC3, 0xCD, 0x21, 0x3A, 0x22, 0x32, 0x11]), R.randrange(256), 1 + R.randrange(n // 256 + 1)]), b'Hello "world"', bytes(R.randrange(30)), b'\xff' * R.randrange(40), bytes([0x18, R.randrange(256)])]) for _ in range(n // 6 + 1))
    else: b = bytes(R.choice([0, 1, 0x18, 0x20, 0xC3, 0xCD, 0xDD, 0xFD, 0xED, 0xCB, 0x3E, 0x21]) for _ in range(n))
    b = b or b'\x07'
    if R.randrange(2): rt(bytes([0, 5]) + len(b).to_bytes(2, 'little') + bytes(12) + b, tag=k)
    else: rt(b, R.choice(['-b -a 100', '-a 8000', '-a 0', '-l -a C000', '-a 100 -c 110,120']), '-b', tag=k)
print(N, 'random programs,', bad, 'bad'); sys.exit(bad != 0)
