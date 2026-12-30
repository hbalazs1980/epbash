"""bascep.py RAM DIR [first last]: basc on the Enterprise 128 against hostbash: the .com files must be the same. DIR: *.bas files with names of 8 letters at most
(EPHX = the emulator with the SD card, IMG = a card image with BASH.COM)"""
import sys,re,os,subprocess,tempfile,shutil,glob
sys.argv,A=['bench.py',sys.argv[1],'NONE'],sys.argv
T=os.path.dirname(os.path.abspath(__file__)); os.makedirs('/tmp/sp',exist_ok=True)
src=open(T+'/bench.py').read().replace('__file__',repr(T+'/bench.py')).replace("\ne.close(); os.remove(d+'/sd.img')",'')
w=tempfile.mkdtemp(dir='/tmp/sp'); L=sorted(glob.glob(A[2]+'/*.bas'))[int(A[3]) if len(A)>3 else 0:int(A[4]) if len(A)>4 else None]
for f in L: shutil.copy(f,w)
src=src.replace("os.environ['EP_SD']=","subprocess.run('mmd -i %%s ::L; mcopy -i %%s %s/*.bas ::L'%%(I,I),shell=True); os.environ['EP_SD']="%w,1)
exec(src)
open(w+'/a.sh','w')
e.type('cd /l\n'); e.w(30); wt(ed); e.type('for i in *.bas; do basc -q $i; done; echo END\n'); e.w(20); n=wt(ed,60000); print('%d files, %.1f s'%(len(L),n/50)); e.shot('/tmp/sp/bascep_%s.png'%ram); e.close()
o=tempfile.mkdtemp(dir='/tmp/sp'); subprocess.run('mcopy -n -i %s "::L/*.COM" %s'%(I,o),shell=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
bad=0
for f in L:
    b=os.path.basename(f)[:-4]; subprocess.run([H+'/hostbash','-c','basc -q %s.bas'%b],cwd=w,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
    x=open(w+'/'+b+'.com','rb').read() if os.path.exists(w+'/'+b+'.com') else None; y=[p for p in os.listdir(o) if p.lower()==b.lower()+'.com']; y=open(o+'/'+y[0],'rb').read() if y else None
    if x!=y: bad+=1; print('DIFFERENT',b,x and len(x),y and len(y))
print('bad',bad); shutil.rmtree(w); shutil.rmtree(o); shutil.rmtree(d)
