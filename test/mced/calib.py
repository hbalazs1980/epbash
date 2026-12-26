import sys; sys.path.insert(0,'/tmp/me'); from mk import *
A=[''.join(chr(c) for c in range(33,33+47)),''.join(chr(c) for c in range(80,127))]
s=M({'c.txt':('\n'.join(A)+'\n').encode()}); s.e.type('mcedit c.txt\n'); s.e.w(100); s.idle()
C=cells(s.grab()); g={}
for r,l in enumerate(A):
    for i,ch in enumerate(l): 
        k=C[1+r][i]; 
        if k in g and g[k]!=ch: print('same',g[k],ch)
        g[k]=ch
g[bytes(72)]=' '; pickle.dump(g,open(GF,'wb')); G.update(g); print('\n'.join(s.scr())); print(s.st())
print(s.text())
