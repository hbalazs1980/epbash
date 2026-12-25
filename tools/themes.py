#!/usr/bin/env python3
"""build/themes.inc: the colours of mc. A colour: red 0-7, green 0-7, blue 0-3 -> the byte of the Nick"""
def c(s): r, g, b = (int(x) for x in s); return (r & 4) >> 2 | (r & 2) << 2 | (r & 1) << 6 | (g & 4) >> 1 | (g & 2) << 3 | (g & 1) << 7 | (b & 2) << 1 | (b & 1) << 5
T = [('Night', '000 553 000 762 122 773 000 361'), ('Green monitor', '000 050 000 271 040 000 000 373'), ('Amber monitor', '000 740 000 771 630 000 000 763'),
     ('Paper', '773 000 773 500 012 773 773 030'), ('Sea', '011 673 011 771 053 000 011 372'), ('Plum', '201 763 201 751 523 000 201 473'), ('Forest', '020 673 020 771 361 000 020 372'), ('High contrast', '000 773 000 770 773 000 000 273')]
import os; os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
t = '  { "Blue", { 4, 255, 4, 219, 182, 0, 4, 146 } },\n' + ''.join('  { "%s", { %s } },\n' % (n, ', '.join(str(c(x)) for x in p.split())) for n, p in T)
if not os.path.exists('build/themes.inc') or open('build/themes.inc').read() != t: open('build/themes.inc', 'w').write(t)
