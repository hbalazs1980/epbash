import sys,os,subprocess; sys.path.insert(0,'/root/w/epsuite/test'); os.chdir('/root/w/epsuite'); from ep import *
RAM=int(sys.argv[1]); which=sys.argv[2]; Ms=sys.argv[3:]
f=tree('/tmp/vg/k'); f['BASH.COM']=open(os.environ['SHELL_COM'],'rb').read(); f['N.COM']=open('/tmp/h128/%s.com'%which,'rb').read(); f['BASH.RC']=f['BASH.RC'].rstrip()+b'\r\nPATH=".;f:/bin"\r\nSAVER=0\r\n'
os.environ['RAM']=str(RAM); c=Card('/tmp/stt_%s_%d_%s'%(which,RAM,Ms[0]),f,(31,)); e=T(c); off=offs(c.img)[0][0]
def have(n): p=subprocess.run(['mtype','-i','%s@@%d'%(c.img,off),'::'+n],capture_output=True); return p.stdout
def boot(): e.boot(); e.w(1600)
boot(); e.type('n.com',gap=4,hold=4); e.w(20); e.c('irqs %s %s /tmp/sw/i_%s'%(Ms[0],'200 500' if RAM>200 else '450 700',which)); e.close()
