import random,subprocess,sys
r=random.Random(int(sys.argv[1])); H='/root/w/bash/hostbash'
def num():
    k=r.random(); 
    if k<.5: return str(r.randint(0,30))
    if k<.6: return '0'
    s=''.join(r.choice('0123456789') for _ in range(r.randint(1,r.choice([4,25]))))
    return s if k<.75 else s+'.'+''.join(r.choice('0123456789') for _ in range(r.randint(1,12))) if k<.95 else '.'+s
V='abcxy'
def ex(d):
    k=r.random()
    if d<=0 or k<.25: return r.choice([num(),num(),r.choice(V),'z[%s]'%r.randint(0,3)])
    if k<.65: 
        o=r.choice('+-*/%+-*')
        return ex(d-1)+r.choice(['',' '])+o+' '+ex(d-1)
    if k<.70: return '('+ex(d-1)+')^'+r.choice('0123456')
    if k<.73: return '-'+r.choice(['(%s)'%ex(d-1),num()])
    if k<.80: return '('+ex(d-1)+')'
    if k<.85: return r.choice(['length','scale','sqrt'])+'('+ex(d-1)+')'
    if k<.90: return ex(d-1)+r.choice(['<','>','<=','>=','==','!='])+ex(d-1)
    if k<.93: return ex(d-1)+r.choice(['&&','||'])+ex(d-1)
    if k<.95: return '(!'+ex(d-1)+')'
    if k<.98: return r.choice(V)+r.choice(['++','--'])
    return r.choice(['++','--'])+r.choice(V)
def st(d):
    k=r.random()
    if k<.35: return ex(r.randint(1,4))
    if k<.6: return r.choice(V+'z')+('' if 0 else '')+r.choice(['=','+=','-=','*=','=','='])+ex(2)
    if k<.65: return 'scale=%d'%r.randint(0,15)
    if k<.68: return r.choice(['obase','ibase'])+'='+r.choice(['A','A','A','2','8','F','7','9'])
    if k<.72 and d: return 'if(%s){%s;%s}'%(ex(2),st(d-1),st(d-1))+(' else %s'%st(d-1) if r.random()<.5 else '')
    if k<.78 and d: return 'for(i=0;i<%d;i++){%s;%s}'%(r.randint(0,4),st(d-1),r.choice([st(d-1),'if(i==2)break','if(i==1)continue;i']))
    if k<.83: return 'print %s,"\\n"'%ex(2)
    if k<.88: return 'f(%s,%s)'%(ex(1),ex(1))
    if k<.92: return 'z[%d]=%s'%(r.randint(0,3),ex(2))
    if k<.95: return '{%s\n%s}'%(st(0),st(0))
    return '"txt%d "'%r.randint(0,9)
bad=0; n=0
for t in range(int(sys.argv[2])):
    b='define f(a,q){auto b,t\nt=%s\nif(a>q)return(t)\nx+=1\nreturn %s}\n'%(ex(2).replace('++','+1').replace('--','-1'),ex(1).replace('++','+1').replace('--','-1'))
    b+='\n'.join(st(2) for _ in range(12))+'\n'
    try: a=subprocess.run(['bc','-q'],input=b,stdout=-1,stderr=-1,text=True,timeout=3)
    except subprocess.TimeoutExpired: continue
    if 'arse' in a.stderr or 'syntax' in a.stderr: continue
    try: c=subprocess.run([H,'-c','bc'],input=b,stdout=-1,stderr=-1,text=True,timeout=20)
    except subprocess.TimeoutExpired: print('TIMEOUT',b[:300]); bad+=1; continue
    n+=1
    import re; c.stderr=c.stderr if 'anitizer' in c.stderr else ''; c.stdout=re.sub(r'bash: bc: [a-z ]*\n','',c.stdout)
    if a.stdout!=c.stdout or 'anitizer' in c.stderr:
        bad+=1
        if bad<=3:
            A=a.stdout.split('\n'); C=c.stdout.split('\n'); i=next((i for i in range(max(len(A),len(C))) if i>=len(A) or i>=len(C) or A[i]!=C[i]),0)
            print('-----',b); print('GNU:',A[i:i+2],a.stderr[:200]); print('EP :',C[i:i+2],c.stderr[:600])
print('runs',n,'bad',bad)
