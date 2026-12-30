# bascscr.py SEED N [80|g]: random screens, old compiler against new
"""fz.py SEED N [mode]: random programs, old against new"""
import sys,random; from bascdump import dump
from concurrent.futures import ThreadPoolExecutor
S,N=int(sys.argv[1]),int(sys.argv[2]); SH=int(__import__('os').environ.get('SH','3')); M=sys.argv[3] if len(sys.argv)>3 else '40'
def txt(r):
    k=r.random()
    if k<.5: return '"'+' '.join(''.join(r.choice('abcdefghijkXYZ0-.,') for _ in range(r.randint(1,9))) for _ in range(r.randint(1,14)))+'"'
    if k<.6: return '"'+'z'*r.randint(1,90)+'"'
    if k<.7: return str(r.randint(-999,99999))
    if k<.8: return '"'+' '*r.randint(0,45)+r.choice('abc')+'"'
    if k<.9: return '"'+''.join(r.choice(' ab') for _ in range(r.randint(1,80)))+'"'
    return 'CHR$(%d)'%r.choice([9,10,13,65,130,150,159,7,200,127])
def prog(seed):
    r=random.Random(seed); L=[]; C=80 if M=='80' else 40; R=4 if M=='g' else 24
    if M=='80': L.append('TEXT 80')
    if M=='g': L.append('GRAPHICS')
    for _ in range(r.randint(2,int(__import__('os').environ.get('ML','14')))):
        k=r.random()
        if k<.35: p='PRINT AT %d,%d:'%(r.choice([r.randint(1,R),R,r.randint(0,R)]),r.choice([r.randint(1,C),1,C-3,C-2,C-1,C]))
        elif k<.42: p='PRINT TAB(%d);'%r.randint(1,C)
        elif k<.46: L.append('CLEAR SCREEN'); continue
        elif k<.50: L.append('SET £102:INK %d'%r.randint(0,3)); continue
        elif k<.52: L.append('SET £102:PAPER %d'%r.randint(0,3)); continue
        else: p='PRINT '
        q=[txt(r) for _ in range(r.choice([1,1,2,3]))]; e=r.choice(['',';',';',','])
        L.append(p+''.join(x+(r.choice(';,') if i<len(q)-1 else e) for i,x in enumerate(q)))
    L.append('PRINT "END"')
    return '\n'.join('%d %s'%(10*i+10,x) for i,x in enumerate(L))+'\n9000 GOTO 9000\n'
def go(s):
    t=prog(s); a=dump(t,'old',700); b=dump(t,'new',300); 
    if a[:-1]!=b[:-1]: a=dump(t,'old',1500); b=dump(t,'new',501)
    return t,a,b
bad=0; bt=[]
with ThreadPoolExecutor(4) as x:
    for s,(t,a,b) in zip(range(S,S+N),x.map(go,range(S,S+N))):
        if a[:-1]!=b[:-1]:
            bad+=1; tx=[l.split(' ~')[0] for l in a[:-1]]!=[l.split(' ~')[0] for l in b[:-1]]; bt.append((s,'T' if tx else 'c'))
            if bad>SH: continue
            print('== seed',s); print(t); 
            for i,(p,q) in enumerate(zip(a[:-1],b[:-1])): print('%2d %s'%(i+1,repr(p) if p==q else '*** %r\n       %r'%(p,q))) if p or q else 0
if N: print('bad',bad,'of',N,bt)
