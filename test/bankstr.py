#!/usr/bin/env python3
"""Finds string literals which are passed to a function of another code bank (they are not mapped there).
Also compares the banks in table.h with the real ones.
Usage: python3 test/bankstr.py   (after ./build.sh; reads tools/link.py and src/*.c)"""
import re, ast, sys
bad = 0
src = open('tools/link.py').read()
BANK = ast.literal_eval(re.search(r'^BANK = (.*)$', src, re.M).group(1))
where = {f: b for b in BANK for f in BANK[b]}
text = {f: re.sub(r'/\*.*?\*/', lambda m: re.sub(r'[^\n]', ' ', m.group()), open('src/%s.c' % f).read(), flags=re.S) for f in where}
fn = {}
for f in where:
    for m in re.finditer(r'^S _b_(\w+) Def', open('build/%s.rel' % f).read(), re.M): fn[m.group(1)] = where[f]
TOK = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])+\'|\w+|\S')
for f, t in text.items():
    toks = [(m.group(), m.start()) for m in TOK.finditer(t)]
    for i, (w, pos) in enumerate(toks):
        if w not in fn or fn[w] == where[f] or toks[i + 1][0] != '(': continue
        # literals which belong to this call and not to a call inside its arguments
        d = 0; stack = []
        for j in range(i + 1, len(toks)):
            x = toks[j][0]
            if x == '(': stack.append(toks[j - 1][0] if re.match(r'\w', toks[j - 1][0]) else '')
            elif x == ')':
                stack.pop()
                if not stack: break
            elif x[0] == '"' and not any(stack[1:]):
                bad = 1; print('src/%s.c:%d: %s(... %s) bank %d -> %d' % (f, t.count('\n', 0, pos) + 1, w, x, where[f], fn[w]))
# the table of the commands names the bank of every function
for m in re.finditer(r'^X\("([^"]+)", (\w+), B(\d+)', open('src/table.h').read(), re.M):
    b = fn.get(m.group(2))
    if b != int(m.group(3)): bad = 1; print('src/table.h: %s says bank %s, %s is in bank %s' % (m.group(1), m.group(3), m.group(2), b))
sys.exit(bad)
