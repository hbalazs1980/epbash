import random,subprocess,sys
r=random.Random(int(sys.argv[1])); bad=0; R=r.randint; C=r.choice
for _ in range(400):
    a=C(['%d'%R(1,9),'/%s/'%C(['[258]','3','1','[37]','x']),'0,/%d/'%R(1,4),'$'])
    if not a.startswith('0,') : a+=C([',+%d'%R(0,3),',%d'%R(1,9),',/%s/'%C(['4','[69]','1']),',$','',''])
    a+=C(['','','!']); b=C(['n','N','n;n','{n;d}','{N;N;s/\\n/-/g}','{n;s/^/x/}','s/^/x/','d','{N;P;D}','n;s/$/z/','{n;n;s/^/y/}','G','c\\\nQ'])
    s="%s%s%s"%(a,b,C(['',';d',';p',';%d,%ds/^/_/'%(R(1,5),R(2,9))]) if b[0]!='c' else ''); n=str(R(3,14))
    inp=subprocess.run(['seq',n],capture_output=True).stdout; o=[subprocess.run(x,input=inp,capture_output=True) for x in (['sed',s],['/root/w/bash/hostbash','-c',"sed '%s'"%s])]
    if o[0].returncode: continue
    if o[0].stdout!=o[1].stdout: bad+=1; print(n,repr(s),o[0].stdout[:90],o[1].stdout[:90])
print('bad',bad)
