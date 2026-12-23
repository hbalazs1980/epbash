#!/usr/bin/env python3
"""GAMES.DAT, the list of known games for `games`, from ZXDB (https://github.com/zxdb/ZXDB, open data, ODbL 1.0).
Usage: python3 tools/mkgames.py ZXDB_mysql.sql kiadas/GAMES.DAT
The file: header 16 (EPGAMEDB, number of records u16, records in a block u16, blocks u16, 0 u16), the first key of every block (8 each), zeros up to 64 bytes,
then 64-byte records sorted by the key: key 8 (the first letters and digits of the title), title 30, publisher 18, year 2, kind 1, players 1, rank 1, control 1, 2 zeros.
control: 1 keyboard, 2 joystick too, 0 not known. rank: 255 = there is an Enterprise version, else by the number of votes. One record for every key: the best known game."""
import sys, re, struct, unicodedata
src, out = sys.argv[1:3]
want = {'entries', 'releases', 'publishers', 'labels', 'scores', 'ports', 'aliases', 'members'}; T = {t: [] for t in want}; cur = None
VAL = re.compile(r"\s*(?:'((?:[^'\\]|\\.|'')*)'|([^,']+))(?:,|$)")
for l in open(src, encoding='utf8'):
    if l.startswith('INSERT INTO `'): cur = l.split('`')[1]; cur = cur if cur in want else None; continue
    if cur is None: continue
    if not l.startswith('\t('): cur = None; continue
    r = []
    for m in VAL.finditer(l.rstrip()[2:-2]): r.append(re.sub(r"\\(.)|''", lambda k: k.group(1) or "'", m.group(1)) if m.group(1) is not None else None if m.group(2).strip() == 'NULL' else m.group(2).strip())
    T[cur].append(r)
def plain(s): return ''.join(c for c in unicodedata.normalize('NFKD', s) if 32 <= ord(c) < 127)
def cut(s, n):                         # at a word
    s = plain(s).strip()
    if len(s) <= n: return s
    t = s[:n + 1].rsplit(' ', 1)[0].rstrip(' :,-(&/')
    return t if len(t) > n / 2 else s[:n]
def house(s):
    if s == 'Ultimate Play The Game': return 'Ultimate'
    return cut(re.sub(r'(,? (Ltd|Limited|Inc|plc|S\.?A|GmbH))\.?$', '', plain(s)), 17)
ACC = 'áéíóöőúüűÁÉÍÓÖŐÚÜŰ'                # the shell shows these as 80h ...
def key(s): return re.sub('[^a-z0-9]', '', plain(s).lower())
KIND = {}          # ZXDB genretype -> kind (the names are in drv.c)
for k, ids in enumerate(((), (7,), (8, 1, 2, 4, 5, 6), (13,), (15, 16), (9, 10), (11,), (14,), (12, 17, 27, 28, 29, 31, 32, 30, 20, 21), (18,), (19, 33), (26, 24, 25), (22, 23))):
    for i in ids: KIND[i] = k
lab = {r[0]: r[1] for r in T['labels']}
year = {}; pub = {}
for r in T['releases']:
    if r[1] == '0' and r[2]: year[r[0]] = int(r[2])
for r in T['publishers']:
    if r[1] == '0' and r[3] == '1': pub[r[0]] = lab.get(r[2], '')
votes = {}
for r in T['scores']: votes[r[1]] = max(votes.get(r[1], 0), int(r[3] or 0))
ctl = {}
for r in T['members']:
    t = int(r[0])
    if 9000 < t < 9010: ctl[r[1]] = max(ctl.get(r[1], 1), 1 if t == 9005 else 2)
ep = {r[2] for r in T['ports'] if r[3] == '13'}
alias = {}
for r in T['aliases']:
    if r[2] == 'en': alias.setdefault(r[0], []).append(r[3])
best = {}
def add(k, rec, rank):
    if len(k) < 3: return
    k = k[:8]
    if k not in best or best[k][0] < rank: best[k] = (rank, rec)
OWN = [('hami', 'Hami', '', 2026, 3, 1), ('thedeep', 'THE DEEP', '', 2026, 10, 1), ('aradas', 'ÁRADÁS', '', 2026, 2, 1)]
n = 0
for r in T['entries']:
    i, title, mt, pl, g = r[0], r[1], r[3], r[4], int(r[5] or 0)
    if not (1 <= g <= 33) or g in (3,): continue
    v = votes.get(i, 0); e = i in ep
    if v < 8 and not e: continue
    n += 1; rank = 100000 + v if e else v
    rec = (title, pub.get(i, '') or '', year.get(i, 0), KIND.get(g, 0), int(pl or 1), ctl.get(i, 0))
    ks = {key(title)}
    for a in [title] + alias.get(i, []):
        a = a.split(': ')[0] if a != title else a
        ks.add(key(a)); m = re.match(r'(?i)(the|a) (.*)', a)
        if m: ks.add(key(m.group(2)))
    m = re.match(r'(.*), (The|A)$', title)
    if m: ks |= {key(m.group(1)), key(m.group(2) + m.group(1))}; rec = (m.group(2) + ' ' + m.group(1),) + rec[1:]
    for k in ks: add(k, rec, rank)
for k, t, p, y, g, pl in OWN: best[k] = (10 ** 6, (t, p, y, g, pl, 0))
BL = 32; K = sorted(best); ix = K[::BL]
with open(out, 'wb') as f:
    h = struct.pack('<8sHHHH', b'EPGAMEDB', len(K), BL, len(ix), 0) + b''.join(k.encode().ljust(8, b'\0') for k in ix); f.write(h + bytes(-len(h) % 64))
    for k in K:
        rank, (t, p, y, g, pl, c) = best[k]; rb = 255 if rank >= 100000 else min(254, rank)
        f.write(struct.pack('<8s30s18sHBBBB2x', k.encode(), bytes(0x80 + ACC.index(c) if c in ACC else ord(c) for c in t) if rank == 10 ** 6 else cut(t, 29).encode(), house(p).encode(), y, g, min(pl, 255), rb, c))
print(len(T['entries']), 'entries,', n, 'games,', len(ep), 'with an Enterprise version,', len(best), 'records')
