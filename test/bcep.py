# random calculations: the same script for the GNU bc and for the Enterprise
import random,sys
r=random.Random(int(sys.argv[1]))
def n():
    k=r.random(); s=''.join(r.choice('0123456789') for _ in range(r.randint(1,r.choice([3,9,30,60]))))
    if r.random()<.2: s=s.replace(r.choice('123456789'),'0')
    if k<.4: s+='.'+''.join(r.choice('0123456789') for _ in range(r.randint(1,r.choice([3,20]))))
    return ('-' if r.random()<.2 else '')+s
L=[]
for i in range(int(sys.argv[2])):
    if r.random()<.1: L.append('scale=%d'%r.randint(0,30))
    k=r.random()
    L.append('(%s)%s(%s)'%(n(),r.choice('+-*/*/%'),n()) if k<.92 else '(%s)^%d'%(n(),r.randint(0,5)) if k<.96 else 'sqrt(%s)'%n().lstrip('-'))
print('\n'.join(L))
