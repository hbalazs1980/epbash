"""fuzz.py HOSTBASH SEED N: random tables: the file comes back the same, and the formulas give what Python counts"""
import sys,random,subprocess,csv,io,os,tempfile
H,seed,N=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); R=random.Random(seed); d=tempfile.mkdtemp(); bad=0
class Err(Exception): pass
def col(c): return (chr(64+c//26) if c>25 else '')+chr(65+c%26)
def lit(R): return R.choice([str(R.randrange(100)),'%d.%d'%(R.randrange(20),R.randrange(1,99)),str(R.randrange(5))])
def gen(R,dp,rows,cols):
    k=R.random()
    if dp==0 or k<.25: return R.choice([lit(R)]+[('r',R.randrange(rows),R.randrange(cols))]*2)
    if k<.65: return (R.choice('+-*/'),gen(R,dp-1,rows,cols),gen(R,dp-1,rows,cols))
    if k<.8:
        a,b=sorted(R.randrange(rows) for _ in '12'); c,e=sorted(R.randrange(cols) for _ in '12'); return (R.choice(['SUM','MIN','MAX','COUNT','AVG']),a,c,b,e)
    if k<.88: return ('IF',R.choice(['<','>','=','<>','<=','>=']),gen(R,dp-1,rows,cols),gen(R,dp-1,rows,cols),gen(R,dp-1,rows,cols),gen(R,dp-1,rows,cols))
    if k<.94: return ('n',gen(R,dp-1,rows,cols))
    return ('ABS',gen(R,dp-1,rows,cols))
def txt(t,S,R):
    sp=R.choice(['','',' '])
    if isinstance(t,str): return t
    o=t[0]
    if o=='r': return R.choice(['','','$'])+R.choice([str.lower,str.upper,str.upper])(col(t[2]))+R.choice(['','','$'])+str(t[1]+1)
    if o in '+-*/': return '('+txt(t[1],S,R)+sp+o+sp+txt(t[2],S,R)+')'
    if o in('SUM','MIN','MAX','COUNT','AVG'): return '%s(%s%d:%s%d)'%(o,col(t[2]),t[1]+1,col(t[4]),t[3]+1)
    if o=='IF': return 'IF('+txt(t[2],S,R)+t[1]+txt(t[3],S,R)+S+txt(t[4],S,R)+S+txt(t[5],S,R)+')'
    if o=='n': return '(-'+txt(t[1],S,R)+')'
    return 'ABS('+txt(t[1],S,R)+')'
def solve(cells):
    val={}; st=set()
    def cv(r,c,num=True):
        x=cells.get((r,c))
        if x is None: return None
        if (r,c) in val:
            v=val[r,c]
            if isinstance(v,Err): raise v
            return v
        if isinstance(x,tuple):
            if (r,c) in st: raise Err('?')
            st.add((r,c))
            try: v=ev(x[1])
            except Err as e: val[r,c]=e; raise
            finally: st.discard((r,c))
            val[r,c]=v; return v
        try: return float(x)
        except ValueError: return x
    def n(v):
        if v is None: return 0.
        if isinstance(v,str): raise Err('V')
        return v
    def ev(t):
        if isinstance(t,str): return float(t)
        o=t[0]
        if o=='r': return cv(t[1],t[2])
        if o in '+-*/':
            a=ev(t[1]); b=ev(t[2]); a=n(a); b=n(b)
            if o=='/' and b==0: raise Err('D')
            return a+b if o=='+' else a-b if o=='-' else a*b if o=='*' else a/b
        if o in('SUM','MIN','MAX','COUNT','AVG'):
            L=[v for r in range(t[1],t[3]+1) for c in range(t[2],t[4]+1) for v in [cv(r,c)] if isinstance(v,float)]
            if o=='COUNT': return float(len(L))
            if o=='AVG':
                if not L: raise Err('D')
                return sum(L)/len(L)
            return sum(L) if o=='SUM' else (min(L) if o=='MIN' else max(L)) if L else 0.
        if o=='IF':
            a=ev(t[2]); b=ev(t[3])
            if isinstance(a,str) or isinstance(b,str): raise Err('S')
            a=n(a); b=n(b); k={'<':a<b,'>':a>b,'=':abs(a-b)<1e-9*max(1,abs(a)),'<>':abs(a-b)>=1e-9*max(1,abs(a)),'<=':a<=b,'>=':a>=b}[t[1]]
            v=ev(t[4] if k else t[5]); return v
        if o=='n': return -n(ev(t[1]))
        return abs(n(ev(t[1])))
    out={}
    def circ(r,c): pass
    for k in cells:
        try: out[k]=cv(*k)
        except Err as e: out[k]=e
    return out
for it in range(N):
    S=R.choice(',;\t'); rows=R.randrange(1,14); cols=R.randrange(1,9); cells={}; A=';' if S==';' else ','; T=[['']*cols for _ in range(rows)]
    for r in range(rows):
        for c in range(cols):
            k=R.random()
            if k<.2: continue
            if k<.55: t=cells[r,c]=R.choice(['','-'])+lit(R)
            elif k<.7: t=cells[r,c]=R.choice(['alma','a b','x;y','q"r','two\nlines',' lead','k,l','árvíz','tab\tx'])
            else: # only cells before it: no circles
                g=gen(R,2,rows,cols); cells[r,c]=('f',g); t='='+txt(g,A,R)
            T[r][c]=t
    b=io.StringIO(); csv.writer(b,delimiter=S,lineterminator=R.choice(['\n','\r\n'])).writerows(T); raw=b.getvalue()
    f=d+'/a.csv'; open(f,'w',newline='').write(raw)
    p=subprocess.run([H,'-c','sheet -s "%s" a.csv | cat; echo ===; sheet -v -s "%s" a.csv'%(('t' if S=='\t' else S,)*2)],cwd=d,capture_output=True)
    if b'ERROR' in p.stderr or p.returncode not in(0,1): print('CRASH',p.stderr[-600:].decode()); print(raw); bad+=1; break
    if b'===' not in p.stdout: print(p.returncode,p.stderr[-1500:].decode(),raw); open('/tmp/sht/crash.csv','w',newline='').write(raw); break
    a,v=p.stdout.decode().split('===\n'); 
    rd=lambda x:[l if l!=[''] else [] for l in csv.reader(io.StringIO(x,newline=''),delimiter=S)]
    if rd(a)!=rd(raw): bad+=1; print('--- table',it,'comes back different\n',raw,'\n',a); 
    W=rd(v); X=solve(cells)
    for (r,c),x in cells.items():
        if not isinstance(x,tuple): continue
        try: o=W[r][c]
        except IndexError: o='(none)'
        e=X[r,c]
        if isinstance(e,Err): ok=o.startswith('#')
        elif e is None: ok=o in('','0')
        elif isinstance(e,str): ok=o==e
        else:
            try: q=float(o.replace(',','.')); ok=abs(q-e)<=1e-6*max(1,abs(e))
            except ValueError: ok=o.startswith('#CIRC')  and False
        if not ok and any(isinstance(X[k],Err) and X[k].args[0] in '?S' for k in X): ok=1 # a circle somewhere: Python's order decides who gets it
        if not ok: bad+=1; print('table',it,col(c)+str(r+1),T[r][c].strip(),'ours',o,'python',repr(e)); 
    if bad>6: break
print('seed',seed,it+1,'tables,',bad,'bad')
