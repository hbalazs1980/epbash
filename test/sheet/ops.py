"""ops.py HOSTBASH SEED N: inserting and deleting rows and columns keeps every value, a sorted table is the sorted table"""
import sys,random,subprocess,csv,io,tempfile,os
H,seed,N=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); R=random.Random(seed); d=tempfile.mkdtemp(); bad=0
def run(raw,ops,v): 
    open(d+'/a.csv','w',newline='').write(raw)
    p=subprocess.run([H,'-c','sheet %s-s ";" a.csv | cat'%('-v ' if v else '')],cwd=d,capture_output=True,env=dict(os.environ,SHOPS=ops))
    if b'ERROR' in p.stderr: print('CRASH',ops,p.stderr[-900:].decode()); sys.exit(1)
    return [l for l in csv.reader(io.StringIO(p.stdout.decode(),newline=''),delimiter=';')]
def pad(g,r,c): return [(l+['']*c)[:c] for l in (g+[[]]*r)[:r]]
for it in range(N):
    rows=R.randrange(2,14); cols=R.randrange(2,8); C='ABCDEFGH'
    def rf(): return R.choice(['','$'])+C[R.randrange(cols)]+R.choice(['','$'])+str(R.randrange(rows)+1)
    def rg(): a,b=sorted(R.randrange(rows) for _ in '12'); c,e=sorted(R.randrange(cols) for _ in '12'); return '%s%d:%s%d'%(C[c],a+1,C[e],b+1)
    own=R.random()<.5; T=[]
    for r in range(rows):
        L=[]
        for c in range(cols):
            k=R.random()
            if k<.15: t=''
            elif k<.5: t=str(R.randrange(-50,99))
            elif k<.65: t=R.choice(['alma','korte','Barack','a "b"','x;y'])
            elif own: t='=%s%d*2+%d'%(C[R.randrange(cols)],r+1,R.randrange(9)) if c>1 else str(R.randrange(20))
            else: t='='+R.choice(['SUM','MAX','COUNT'])+'('+rg()+')+'+rf() if R.random()<.5 else '=%s+%s&"B2"'%(rf(),rf())
            L.append(t)
        T.append(L)
    b=io.StringIO(); csv.writer(b,delimiter=';',lineterminator='\n').writerows(T); raw=b.getvalue(); V=pad(run(raw,'',1),rows,cols)
    if own:
        c=R.randrange(cols); r0=R.choice([0,1]); s=R.choice('+-'); g=pad(run(raw,'S%d%s%d,%d'%(c,s,r0,rows-1),1),rows,cols)
        def key(l):
            x=l[c]
            if x=='': return (2,0)
            try: return (0,float(x.replace(',','.')))
            except ValueError: return (1,'#') if x[0]=='#' else (1,x.lower())
        import functools
        def cmp(a,b):
            a,b=key(a),key(b)
            if a[0]!=b[0]: return a[0]-b[0]
            if a[0]==2: return 0
            k=(a[1]>b[1])-(a[1]<b[1]); return -k if s=='-' else k
        w=V[:r0]+sorted(V[r0:],key=functools.cmp_to_key(cmp))
        if g!=w: bad+=1; print('SORT',it,c,s,r0,'\n',raw); [print('  ',x,'|',y,'' if x==y else '<<<') for x,y in zip(g,w)]
    else:
        k=R.choice('RC'); a=R.randrange(rows if k=='R' else cols); g=run(raw,'%s%d+'%(k,a),1)
        if k=='R': g=pad(g,rows+1,cols); del g[a]
        else: g=pad(g,rows,cols+1); g=[l[:a]+l[a+1:] for l in g]
        if g!=V: bad+=1; print('INS',it,k,a,'\n',raw); [print('  ',x,'|',y,'' if x==y else '<<<') for x,y in zip(g,V)]
        f0=pad(run(raw,'',0),rows,cols); g=pad(run(raw,'%s%d+ %s%d-'%(k,a,k,a),0),rows,cols)
        if f0!=g: bad+=1; print('INSDEL',it,k,a); [print('  ',x,'|',y,'' if x==y else '<<<') for x,y in zip(g,f0)]
    if bad>2: break
print('seed',seed,it+1,'tables,',bad,'bad')
