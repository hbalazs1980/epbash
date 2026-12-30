#!/usr/bin/env python3
"""The PDF manual, step one: docs/kezikonyv.md and the pages of man/ -> one HTML file (docs.sh prints it with Chrome).
mkdoc.py OUT.html [PAGES.txt]     PAGES.txt: the text of the PDF of the first run (pdftotext); from this come the page numbers of the contents.
Of Markdown it knows: # ## ###, paragraphs, - and 1. lists, tables, ``` blocks, > boxes, pictures (several in a line: beside each other),
**bold**, `code`, [text](link). A line @man puts the pages of man/bash1.txt and man/bash2.txt there,
@changes the list of the versions (the last chapter of README.md)."""
import html, os, re, sys
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

def inline(t):
    keep = []
    def code(m): keep.append('<code>%s</code>' % html.escape(m[2], False)); return '\0%d\0' % (len(keep) - 1)
    t = re.sub(r'(`+)(.+?)\1', code, t); t = html.escape(t, False)
    t = re.sub(r'\*\*(.+?)\*\*', r'<b>\1</b>', t); t = re.sub(r'\[([^]]+)\]\(([^)]+)\)', r'<a href="\2">\1</a>', t)
    return re.sub('\0(\\d+)\0', lambda m: keep[int(m[1])], t)

def cells(l): return [c.replace('\1', '|').strip() for c in l.strip().replace('\\|', '\1').strip('|').split('|')]

def line(l):                            # a long line goes on under its second column
    m = re.match(r'\S.*?\s{2,}(?=\S)', l); n = len(m[0]) if m and len(m[0]) < 25 else 2
    return '<span style="padding-left:%dch;text-indent:-%dch">%s</span>' % (n, n, html.escape(l, False) or ' ')

class Doc:
    def __init__(s): s.out = []; s.toc = []; s.n = [0, 0]; s.app = s.cover = 0
    def head(s, lev, t):
        plain = re.sub(r'[`*]', '', t)
        if s.cover: s.out.append('<h1>%s</h1>' % inline(t)); return
        if lev == 1:
            s.app = bool(re.match(r'[A-Z]\. függelék', t))
            if not s.app: s.n[0] += 1; t = '%d. %s' % (s.n[0], t); plain = '%d. %s' % (s.n[0], plain)
            s.n[1] = 0
        elif lev == 2 and not s.app:
            s.n[1] += 1; p = '%d.%d. ' % tuple(s.n); t = p + t; plain = p + plain
        i = 'h%d' % len(s.toc)
        if lev < 3: s.toc.append((lev, plain, i))
        s.out.append('<h%d id="%s">%s</h%d>' % (lev, i if lev < 3 else '', inline(t), lev))
    def md(s, text):
        L = text.split('\n') + ['']; i = 0
        while i < len(L):
            l = L[i]
            if not l.strip(): i += 1; continue
            m = re.match(r'(#{1,3}) (.*)', l)
            if m: s.head(len(m[1]), m[2]); i += 1; continue
            if l == '@man': s.man(); i += 1; continue
            if l == '@changes': s.changes(); i += 1; continue
            if l.startswith('```'):
                i += 1; b = []
                while not L[i].startswith('```'): b.append(L[i]); i += 1
                s.out.append('<pre>%s</pre>' % html.escape('\n'.join(b), False)); i += 1; continue
            if l.startswith('!['):
                f = re.findall(r'!\[([^]]*)\]\(([^)]+)\)', l)
                s.out.append('<div class="figs n%d">%s</div>' % (len(f), ''.join('<figure><img src="file://%s"><figcaption>%s</figcaption></figure>' % (os.path.join(H, p), inline(c)) for c, p in f)))
                for c, p in f:
                    if not os.path.exists(os.path.join(H, p)): sys.exit('mkdoc.py: no picture: ' + p)
                i += 1; continue
            if l.startswith('|'):
                b = []
                while L[i].startswith('|'): b.append(cells(L[i])); i += 1
                hd = '<tr>%s</tr>' % ''.join('<th>%s</th>' % inline(c) for c in b[0]) if any(b[0]) else ''
                s.out.append('<table class="c%d%s"><thead>%s</thead><tbody>%s</tbody></table>' % (len(b[0]), ' short' if len(b) < 13 else '', hd, ''.join('<tr>%s</tr>' % ''.join('<td>%s</td>' % inline(c) for c in r) for r in b[2:]))); continue
            if l.startswith('> '):
                b = []
                while L[i].startswith('>'): b.append(L[i][1:].strip()); i += 1
                s.out.append('<div class="box">%s</div>' % inline(' '.join(b))); continue
            m = re.match(r'(- |\d+\. )', l)
            if m:
                tag = 'ul' if m[1] == '- ' else 'ol'; it = []; st = '' if m[1] in ('- ', '1. ') else ' start="%d"' % int(m[1][:-2])
                while re.match(r'(- |\d+\. |  +\S)', L[i]):
                    if L[i][0] == ' ': it[-1] += ' ' + L[i].strip()
                    else: it.append(re.sub(r'^(- |\d+\. )', '', L[i]))
                    i += 1
                s.out.append('<%s%s>%s</%s>' % (tag, st, ''.join('<li>%s</li>' % inline(x) for x in it), tag)); continue
            b = []
            while L[i].strip() and not re.match(r'(#{1,3} |```|!\[|\||> |- |\d+\. |@man|@changes)', L[i]): b.append(L[i].strip()); i += 1
            s.out.append('<p>%s</p>' % inline(' '.join(b)))
    def changes(s):                     # every version is a heading without a number: 1.18 (2026-12-26)
        t = re.split(r'(?m)^## \d+\. Változások\n', open(H + '/README.md', encoding='utf8').read())[1]; t = re.split(r'(?m)^## ', t)[0]
        t = re.sub(r' \(\d+\. fejezet\)', '', t)     # (those are chapters of the README)
        t = re.sub(r'(?m)^\*\*(\d[\d.]*)\*\* \(([^)]*)\):? *(.*)$', lambda m: '\n## %s (%s)\n\n%s\n' % (m[1], m[2], m[3][:1].upper() + m[3][1:]), t)
        t = re.sub(r'(?m)^ +(?=- |\|)', '', t)       # (md knows no lists and tables in lists)
        a = s.app; s.app = True; s.md(t); s.app = a
    def man(s):
        P = []
        for f in ('bash1.txt', 'bash2.txt'):
            for p in re.split(r'(?m)^@ ', open(H + '/man/' + f, encoding='utf8').read())[1:]:
                k, b = p.split('\n', 1); P.append((f, k, b.strip('\n').split('\n')))
        for f, t in (('bash1.txt', 'Általános témák'), ('bash2.txt', 'Parancsok')):
            s.head(2, t); s.out.append('<div class="man">')
            for g, k, L in P:
                if g != f: continue
                a, _, d = L[0].partition(' - '); o = ['<h3>%s</h3><p class="what">%s</p>' % (html.escape(a), html.escape(d))]; b = []
                def pre():
                    if b: o.append('<pre>%s</pre>' % ''.join(line(x[2:]) for x in b)); b.clear()
                for l in L[1:]:
                    if l.startswith('  '): b.append(l); continue
                    pre()
                    if l.startswith('#'): o.append('<h4>%s</h4>' % html.escape(l[1:]))
                    elif l.strip(): o.append('<p>%s</p>' % html.escape(l))
                pre(); s.out.append('<section>%s</section>' % ''.join(o))
            s.out.append('</div>')

def main():
    src = open(H + '/docs/kezikonyv.md', encoding='utf8').read(); cover, body = src.split('\n---\n', 1)
    ver = re.search(r'EPBASH (\d[\d.]*)', open(H + '/build.sh').read())[1]
    d = Doc(); d.md(body.replace('@VER@', ver)); pg = {}
    if len(sys.argv) > 2:
        T = [re.sub(r'\s+', ' ', p) for p in open(sys.argv[2], encoding='utf8').read().split('\f')]; at = 0
        first = next(i for i, p in enumerate(T) if d.toc[0][1] in p and 'Tartalom' not in p and d.toc[-1][1] not in p)
        at = first
        for _, t, i in d.toc:
            for k in range(at, len(T)):
                if t in T[k]: pg[i] = k + 1; at = k; break
    toc = ''.join('<a class="t%d" href="#%s"><span>%s</span><i></i><b>%s</b></a>' % (l, i, html.escape(t), pg.get(i, '')) for l, t, i in d.toc)
    c = Doc(); c.cover = 1; c.md(cover.replace('@VER@', ver)); cv = ''.join(c.out) + '<div class="logo">' + open(H + '/docs/logo.svg', encoding='utf8').read() + '</div>'
    css = open(H + '/docs/kezikonyv.css', encoding='utf8').read()
    open(sys.argv[1], 'w', encoding='utf8').write('<!DOCTYPE html><html lang="hu"><head><meta charset="utf-8"><title>EPBASH %s kézikönyv</title><style>%s</style></head><body><div class="cover">%s</div><div class="toc"><h2 class="nonum">Tartalom</h2>%s</div>%s</body></html>' % (ver, css, cv, toc, '\n'.join(d.out)))
main()
