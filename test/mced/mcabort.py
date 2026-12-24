# errors in the commands of mc: mc must stay
import sys; sys.path.insert(0,'/tmp/me'); from mk import *
ram=int(sys.argv[1]); scr=len(sys.argv)>2
F={'a.sh':b'echo one\nzip\ncat nofile\nx=$(cat nofile); cd /sub; sed s/[/x/ a.sh\necho two\n','l.sh':b'cd /sub; while true; do n=1; done\n','m.sh':b'echo start\nmc\necho mc is over $?\npwd\n'}
s=S(F,ram); e=s.e
e.type('mkdir sub; clear\n'); e.w(150); s.idle()
e.type('sh m.sh\n' if scr else 'mc\n'); e.w(400); n=[0]
def shot(w=150): e.w(w); e.shot('/tmp/me/ab%s%d_%d.png'%('s' if scr else '',ram,n[0])); n[0]+=1
def line(t,w=300): e.type(t,gap=6); e.w(w); shot(); e.type(' '); shot(250)
line('for i in 1 2; do echo ${x:?hiba}; done\n')      # an error which ends the line
line('echo $((1/0)); echo more\n')
line('if then\n')
line('sh a.sh\n')
e.type('while true; do n=1; done\n',gap=6); e.w(150); e.type('{C-c}'); shot(100); e.type(' '); shot(250)
e.type('sh l.sh\n',gap=6); e.w(150); e.type('{C-c}'); shot(100); e.type(' '); shot(250)
line('free; pwd; echo ok\n')
e.type('exit\n',gap=6); shot(300); e.type('free; pwd\n'); shot(200); e.close()
from PIL import Image
N=n[0]; o=Image.new('RGB',(4*480,(N+3)//4*325))
for i in range(N): o.paste(Image.open('/tmp/me/ab%s%d_%d.png'%('s' if scr else '',ram,i)).resize((480,325)),(i%4*480,i//4*325))
o.save('/tmp/me/ab%s%d.png'%('s' if scr else '',ram))
