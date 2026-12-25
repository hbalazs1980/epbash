# prof.py RAM frames 'prep' 'cmd' : histogram by routine
import sys; A=sys.argv; import re,os,bisect,collections,glob
import os; sys.argv=['bench.py',A[1],'NONE']; src=open(os.path.dirname(os.path.abspath(A[0]))+'/bench.py').read().replace('__file__','A[0]').replace("\ne.close(); os.remove(d+'/sd.img')",'')
exec(src)
B=H+'/build'; MS=[(int(m[1],16),m[2]) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)',open(B+'/bash.map').read(),re.M)]; G=dict((n,a) for a,n in MS); L=[]
for f in glob.glob(B+'/*.sym'):
    loc=[(m[1],int(m[3],16)) for m in re.finditer(r'^\s*(?:\d+ )?\s*(_\S+)\s+([0-9A-F]:|)?\s*([0-9A-F]{4,8}) (?:GR|R)\b',open(f,errors='replace').read(),re.M)]
    b=[G[n]-a for n,a in loc if n in G]
    if not b: continue
    c=collections.Counter(b).most_common(1)[0][0]; nm=os.path.basename(f)[:-4]; L+=[(a+c,nm+':'+n) for n,a in loc]
L+=[(a,n) for a,n in MS if a<0x8000 and n[0]=='_']; L=sorted(set(L))
def prof(n,top=int(os.environ.get("TOP","22"))):
    f=d+'/p.txt'; e.c('prof %d %s'%(n,f)); P=[(int(a,16),int(b,16),int(c)) for a,b,c in (l.split() for l in open(f))]
    bs=e.peek(sym['_bankseg'],41); T=sum(c for *_,c in P); h=collections.Counter()
    for pg,pc,c in P:
        if pc<0x8000: ad=pc
        elif pc<0xC000 and pg in bs: ad=(bs.index(pg)+BO)*0x10000+pc
        else: h['rom/other %02X %04X'%(pg if pc<0xC000 else 0,pc&0xFF00)]+=c; continue
        i=bisect.bisect_right(L,(ad,'~'))-1; h[L[i][1]]+=c
    for k,c in h.most_common(top): print('%5.1f%% %s'%(100*c/T,k))
BO=int(os.environ.get('BO','0')); n=int(A[2])
for c in A[3:]:
    p,c=c.split(' @ ') if ' @ ' in c else ('',c)
    if p: e.type(p+'\n'); wt(ed)
    e.type('clear\n'); e.w(30); wt(ed); e.type(c+'\n'); e.w(60); print('---',c); prof(n); 
    for _ in range(8):
        if ed(): break
        e.key(0x38); e.w(80)
e.close(); os.remove(d+'/sd.img')
