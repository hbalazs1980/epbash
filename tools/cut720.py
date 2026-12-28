#!/usr/bin/env python3
"""BASH.COM without mcedit, mcview, patch, sheet and top, for a 720 KB floppy: tools/cut720.py build/BASH.COM build/bash.map OUT
The code banks of these (41-50) are the last ones in the file; their entries in the bank table become empty, bi_find (src/table.c) then does not know the commands."""
import re, sys
A, B = 41, 50
d = open(sys.argv[1], 'rb').read(); n = int.from_bytes(d[2:4], 'little')
tab = 16 + int(re.search(r'^\s+([0-9A-F]{8})\s+_banktab\b', open(sys.argv[2]).read(), re.M)[1], 16) - 0x100
ent = lambda b: (int.from_bytes(d[tab + 6 * b:tab + 6 * b + 4], 'little'), int.from_bytes(d[tab + 6 * b + 4:tab + 6 * b + 6], 'little'))
end = ent(0)[0]; cut = ent(A)[0]
assert ent(B)[0] + ent(B)[1] == end and tab + 6 * (B + 1) <= 16 + n
o = bytearray(d[:cut] + d[end:])
o[tab:tab + 6] = cut.to_bytes(4, 'little') + bytes(2)
for b in range(A, B + 1): o[tab + 6 * b:tab + 6 * b + 6] = cut.to_bytes(4, 'little') + bytes(2)
open(sys.argv[3], 'wb').write(o); print('%s: %d -> %d bytes, without mcedit, mcview, patch, sheet, top' % (sys.argv[3], len(d), len(o)))
