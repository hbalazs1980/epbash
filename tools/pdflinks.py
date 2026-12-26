#!/usr/bin/env python3
"""pdflinks.py file.pdf: Chrome writes the links inside a document as names (/Dest /h12), and many viewers, mostly on phones, do nothing
with those. This puts the page and the place itself into every link, as an update at the end of the file (PDF 1.4, plain xref table)."""
import re, sys
f = sys.argv[1]; b = open(f, 'rb').read()
m = re.search(rb'/Dests (\d+) 0 R', b); t = re.findall(rb'trailer\s*<<(.*?)>>\s*startxref\s*(\d+)', b, re.S)
if not m or not t: sys.exit('pdflinks.py: no named links in ' + f)
d = re.search(rb'(?:^|\n)%s 0 obj\s*<<(.*?)>>\s*endobj' % m[1], b, re.S)[1]
to = dict(re.findall(rb'/([^\s/\[\]<>]+) *(\[[^\]]*\])', d))
out = bytearray(b); x = []; lost = 0
for o in re.finditer(rb'(?:^|\n)(\d+) 0 obj\s*(<<(?:(?!endobj).)*?/Subtype /Link(?:(?!endobj).)*?>>)\s*endobj', b, re.S):
    n = re.search(rb'/Dest /([^\s/\[\]<>]+)', o[2])
    if not n: continue
    if n[1] not in to: lost += 1; continue
    x.append((int(o[1]), len(out))); out += o[1] + b' 0 obj\n' + o[2][:n.start()] + b'/Dest ' + to[n[1]] + o[2][n.end():] + b'\nendobj\n'
at = len(out); out += b'xref\n'
for n, p in sorted(x): out += b'%d 1\n%010d 00000 n \n' % (n, p)
out += b'trailer\n<<' + t[-1][0].strip() + b'\n/Prev ' + t[-1][1] + b'>>\nstartxref\n%d\n%%%%EOF\n' % at
if x: open(f, 'wb').write(out)
print('links: %d%s' % (len(x), ', without a place: %d' % lost if lost else ''))
