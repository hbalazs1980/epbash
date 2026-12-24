#!/usr/bin/env python3
"""A strict check of a FAT12/16 file system, independent of the shell's own `check`: fatcheck.py image[@@offset] ...
check(image, offset) gives (list of problems, {path: content}, {directories}); lost clusters come as problems that begin with "lost"."""
import sys, struct
def check(fn, off=0):
    f = open(fn, 'rb'); f.seek(off); b = f.read(512); n = struct.unpack('<H', b[19:21])[0] or struct.unpack('<I', b[32:36])[0]; f.seek(off); b = f.read(n * 512)
    bad = []; files = {}; dirs = set()
    bps, spc, res, nf, re_, ts, md, spf = struct.unpack('<HBHBHHBH', b[11:24]); ts = ts or struct.unpack('<I', b[32:36])[0]
    if bps != 512 or not spc or not spf: return ['boot sector'], files, dirs
    root = (res + nf * spf) * 512; data = root + re_ * 32; ncl = (ts - data // 512) // spc; F16 = ncl > 4084; cs = spc * 512
    fats = [b[(res + i * spf) * 512:(res + (i + 1) * spf) * 512] for i in range(nf)]
    if any(f != fats[0] for f in fats): bad.append('the copies of the FAT differ')
    fat = fats[0]
    def nx(n): return struct.unpack_from('<H', fat, n * 2)[0] if F16 else ((fat[n * 3 // 2] | fat[n * 3 // 2 + 1] << 8) >> (4 if n & 1 else 0)) & 0xFFF
    end = 0xFFF8 if F16 else 0xFF8
    if nx(0) & 0xFF != md: bad.append('FAT entry 0 is %x, media %x' % (nx(0), md))
    used = {}
    def chain(c, who):
        r = []
        while True:
            if not 2 <= c < ncl + 2: bad.append('%s: cluster %x in the chain (after %d)' % (who, c, len(r))); break
            if c in used: bad.append('%s: cluster %d belongs to %s too' % (who, c, used[c])); break
            used[c] = who; r.append(c); c = nx(c)
            if c >= end: break
        return r
    get = lambda r: b''.join(b[data + (c - 2) * cs:data + (c - 1) * cs] for c in r)
    def walk(raw, path, me, up):
        seen = set(); ended = False
        for i in range(0, len(raw), 32):
            e = raw[i:i + 32]
            if len(e) < 32: break
            if e[0] == 0: ended = True; continue
            if ended: bad.append('%s: an entry behind the end of the directory' % (path or '/')); break
            if e[0] == 0xE5 or e[11] == 15 or e[11] & 8: continue
            nm = e[:8].decode('cp437').rstrip(); x = e[8:11].decode('cp437').rstrip(); nm = (nm + '.' + x if x else nm).lower()
            c, sz = struct.unpack('<HI', e[26:32]); p = path + '/' + nm
            if any(k < 32 or k in b'"*+,/:;<=>?[\\]|' for k in e[:11]) : bad.append('%s: a bad name %r' % (path, e[:11])); continue
            if e[0] == 0x2E:
                want = me if nm == '.' else up
                if c != want: bad.append('%s: the cluster is %d instead of %d' % (p, c, want))
                if not e[11] & 16: bad.append(p + ' is no directory')
                continue
            if nm in seen: bad.append(p + ' is there twice')
            seen.add(nm)
            if e[11] & 16:
                if sz: bad.append('%s: a directory with a size' % p)
                r = chain(c, p); q = get(r); dirs.add(p)
                if q[:1] != b'.' or q[32:34] != b'..': bad.append('%s: . and .. are missing' % p)
                if r and len(p) < 200: walk(q, p, c, me)
            else:
                if not c:
                    if sz: bad.append('%s: %d bytes without a cluster' % (p, sz))
                    files[p] = b''; continue
                r = chain(c, p); n = -(-sz // cs)
                if len(r) != max(n, 1) and not (not sz and not r): bad.append('%s: %d bytes but %d clusters' % (p, sz, len(r)))
                elif not sz: bad.append('lost: %s is empty but has a cluster' % p)
                files[p] = get(r)[:sz]
    walk(b[root:data], '', 0, 0)
    lost = [c for c in range(2, ncl + 2) if nx(c) and c not in used and nx(c) != (0xFFF7 if F16 else 0xFF7)]
    if lost: bad.append('lost: %d clusters (%d ...)' % (len(lost), lost[0]))
    return bad, files, dirs
if __name__ == '__main__':
    r = 0
    for a in sys.argv[1:]:
        f, _, o = a.partition('@@'); b, fl, d = check(f, int(o or 0)); r |= bool(b)
        print('%s: %d files, %d directories, %s' % (a, len(fl), len(d), 'good' if not b else '\n  ' + '\n  '.join(b)))
    sys.exit(r)
