#!/usr/bin/env python3
"""BASH.COM without mcedit, mcview, patch, sheet, top, basc and compose, for a 720 KB floppy: tools/cut720.py build/BASH.COM build/bash.map OUT
The code banks of these (39, 41-53) go out of the file; their entries in the bank table become empty, bi_find (src/table.c) then does not know the commands."""
import re, sys
d = open(sys.argv[1], 'rb').read(); G = int.from_bytes(d[14:16], 'little') if d[1] == 7 else 0; n = int.from_bytes(d[G + 2:G + 4], 'little')       # the guard comes first (link.py)
tab = G + 16 + int(re.search(r'^\s+([0-9A-F]{8})\s+_banktab\b', open(sys.argv[2]).read(), re.M)[1], 16) - 0x100
ent = lambda b: (int.from_bytes(d[tab + 6 * b:tab + 6 * b + 4], 'little'), int.from_bytes(d[tab + 6 * b + 4:tab + 6 * b + 6], 'little'))
end = ent(0)[0]; CUT = {39, *range(41, 54)}; first = min(CUT)
E = {b: ent(b) for b in range(first, 54)}
assert E[53][0] + E[53][1] == end and tab + 6 * 54 <= G + 16 + n and all(E[b][0] <= E[b + 1][0] for b in range(first, 53))
o = bytearray(d[:E[first][0]])
for b in range(first, 54):             # the ones that stay move forward
    p, l = E[b]; e = (len(o).to_bytes(4, 'little') + (bytes(2) if b in CUT else l.to_bytes(2, 'little')))
    if b not in CUT: o += d[p:p + l]
    o[tab + 6 * b:tab + 6 * b + 6] = e
o[tab:tab + 6] = len(o).to_bytes(4, 'little') + bytes(2); o += d[end:]     # (the mark at the end of the file)
open(sys.argv[3], 'wb').write(o); print('%s: %d -> %d bytes, without mcedit, mcview, patch, sheet, top, basc, compose' % (sys.argv[3], len(d), len(o)))
