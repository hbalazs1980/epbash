#!/usr/bin/env python3
"""man/*.txt -> build/BASH.MAN: an index (names|offset|length|title), an empty line, the pages.
A page begins with "@ name other_names ..."; its first line is the title; "#" starts a heading, "  $ " an example."""
import glob, os
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ix, body, seen = [], b'', {}
for f in sorted(glob.glob('man/*.txt')):
    for pg in ('\n' + open(f, encoding='utf-8').read()).split('\n@ ')[1:]:
        names, text = pg.split('\n', 1)
        text = text.strip('\n') + '\n'; t = text.encode()
        for n in names.split():
            if n in seen: raise SystemExit('man: ketszer: ' + n)
            seen[n] = 1
        ix.append((names, len(body), len(t), text.split('\n')[0])); body += t
ix.sort(key=lambda e: e[0])
open('build/BASH.MAN', 'wb').write(''.join('%s|%d|%d|%s\n' % e for e in ix).encode() + b'\n' + body)
print('BASH.MAN: %d pages, %d bytes' % (len(ix), os.path.getsize('build/BASH.MAN')))
