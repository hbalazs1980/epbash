#!/usr/bin/env python3
"""man/*.txt -> build/BASH.MAN (Hungarian), man/en/*.txt -> build/BASHEN.MAN (English):
an index (names|offset|length|title), an empty line, the pages.
A page begins with "@ name other_names ..."; its first line is the title; "#" starts a heading, "  $ " an example.
Both must have the same pages, and the English ones must know every Hungarian name."""
import glob, os
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
def make(src, out, skip=()):
    ix, body, seen = [], b'', {}
    for f in sorted(glob.glob(src)):
        for pg in ('\n' + open(f, encoding='utf-8').read()).split('\n@ ')[1:]:
            names, text = pg.split('\n', 1)
            if set(names.split()) & set(skip): continue
            text = text.strip('\n') + '\n'; t = text.encode()
            for n in names.split():
                if n in seen: raise SystemExit(out + ': twice: ' + n)
                seen[n] = len(ix)
            ix.append((names, len(body), len(t), text.split('\n')[0])); body += t
    s = sorted(ix, key=lambda e: e[0])
    open(out, 'wb').write(''.join('%s|%d|%d|%s\n' % e for e in s).encode() + b'\n' + body)
    print('%s: %d pages, %d bytes' % (os.path.basename(out), len(ix), os.path.getsize(out)))
    return ix, seen
hu, a = make('man/*.txt', 'build/BASH.MAN')
en, b = make('man/en/*.txt', 'build/BASHEN.MAN')
if len(hu) != len(en): raise SystemExit('man: %d Hungarian pages, %d English ones' % (len(hu), len(en)))
for n in a:
    if b.get(n) != a[n]: raise SystemExit('man: the English page is missing or is in another place: ' + n)
os.makedirs('build/720', exist_ok=True)         # the 720 KB floppy: without the pages of the commands that are not on it (cut720.py), so there is room for the user's files
make('man/*.txt', 'build/720/BASH.MAN', ('mcedit', 'mcview', 'patch', 'sheet', 'top', 'basc', 'compose'))
