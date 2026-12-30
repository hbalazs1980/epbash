#!/usr/bin/env python3
"""BASH.COM without mcedit, mcview, patch, sheet, top and compose, for a 720 KB floppy: tools/cut720.py build/BASH.COM build/bash.map OUT
The code banks of these (39, 41-50) go out of the file; their entries in the bank table become empty, bi_find (src/table.c) then does not know the commands."""
import re, sys
d = open(sys.argv[1], 'rb').read(); n = int.from_bytes(d[2:4], 'little')
tab = 16 + int(re.search(r'^\s+([0-9A-F]{8})\s+_banktab\b', open(sys.argv[2]).read(), re.M)[1], 16) - 0x100
ent = lambda b: (int.from_bytes(d[tab + 6 * b:tab + 6 * b + 4], 'little'), int.from_bytes(d[tab + 6 * b + 4:tab + 6 * b + 6], 'little'))
end = ent(0)[0]; CUT = {39, *range(41, 51)}; first = min(CUT)
E = {b: ent(b) for b in range(first, 51)}
assert E[50][0] + E[50][1] == end and tab + 6 * 51 <= 16 + n and all(E[b][0] <= E[b + 1][0] for b in range(first, 50))
o = bytearray(d[:E[first][0]])
for b in range(first, 51):             # the ones that stay move forward
    p, l = E[b]; e = (len(o).to_bytes(4, 'little') + (bytes(2) if b in CUT else l.to_bytes(2, 'little')))
    if b not in CUT: o += d[p:p + l]
    o[tab + 6 * b:tab + 6 * b + 6] = e
o[tab:tab + 6] = len(o).to_bytes(4, 'little') + bytes(2); o += d[end:]     # (the mark at the end of the file)
open(sys.argv[3], 'wb').write(o); print('%s: %d -> %d bytes, without mcedit, mcview, patch, sheet, top, compose' % (sys.argv[3], len(d), len(o)))
