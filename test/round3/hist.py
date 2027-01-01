import subprocess,sys,os,re,tempfile,random
H='/root/w/bash'; sys.path.insert(0,H+'/test'); from ep import Emu
ram=int(sys.argv[1]); sizes=[int(x) for x in sys.argv[2:]]; sym={m[2]:int(m[1],16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)',open(H+'/build/bash.map').read(),re.M)}
r=random.Random(ram)
for sz in sizes:
    d=tempfile.mkdtemp(); img=d+'/d.img'; sh=lambda *x:subprocess.run(x,check=True)
    L=[]; n=0
    while n<sz: l=('l%d '%len(L)+'x'*r.choice([0,3,20,60]))[:max(1,sz-n-1)]; L.append(l); n+=len(l)+1
    for cr in (0,1)[:1 if sz%2 else 2]:
        T=('\r\n' if cr else '\n').join(L)+('' if sz%3==0 else '\r\n' if cr else '\n')
        open(d+'/BASH.HIS','w',newline='').write(T)
        sh('dd','if=/dev/zero','of='+img,'bs=1024','count=1440','status=none'); sh('mformat','-i',img,'-f','1440','::'); sh('mcopy','-i',img,H+'/build/BASH.COM','::'); sh('mcopy','-i',img,d+'/BASH.HIS','::')
        e=Emu(d,ram,disk=img,fio=False); e.boot('bash.com',wait=2500 if ram<200 else 3500,sym=sym); e.w(200); e.dseg=e.peek(sym['_dseg'])[0]; assert e.ready(sym['_ed_on'])
        def cmd(l):
            e.type(l+'\n')
            if not e.ready(sym['_ed_on'],9000): print('NOT READY',l)
        cmd('history >h1'); cmd('echo one'); cmd('history 2 >h2'); cmd('history -w'); cmd('cp bash.his h3'); cmd('echo ok >h4'); e.w(100); e.close()
        g=lambda f:subprocess.run(['mtype','-i',img,'::'+f],capture_output=True,text=True).stdout.split('\n')[:-1]
        h1=[x.split(None,1)[1] if len(x.split(None,1))>1 else '' for x in g('H1')]; want=[x.strip() for x in L]+['history >h1']; k=len(h1)
        bad=[x.strip() for x in h1]!=want[-k:] or k<2
        nums=[int(x.split()[0]) for x in g('H1')]==list(range(1,k+1)); h2=[x.split(None,1)[1] for x in g('H2')]; h3=[x.strip() for x in g('H3')]
        w3=want+['echo one','history 2 >h2','history -w']
        if [x.strip() for x in h1]!=want[-k:]: print([(a,b) for a,b in zip(h1[::-1],want[::-1]) if a.strip()!=b][:3])
        if not nums: print([x for i,x in enumerate(g("H1")) if int(x.split()[0])!=i+1][:3])
        print(ram,sz,'cr' if cr else 'lf',len(L),'kept',k,sum(len(x)+1 for x in h1),'BAD' if bad or not nums or h2!=['echo one','history 2 >h2'] or h3!=w3[-len(h3):] or g('H4')!=['ok'] else 'ok', len(h3))
