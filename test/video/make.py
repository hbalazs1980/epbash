import json,subprocess,wave,sys,numpy as np
W='/root/w/vid/'; M=json.load(open(W+'r.json'))
pal=np.array(json.load(open(W+'pal.json')),np.uint8).reshape(256,3)
b=np.memmap(W+'r.raw',np.uint8,mode='r').reshape(-1,4+768*300); idx=np.array(b[:,:4]).copy().view(np.uint32)[:,0]
w=wave.open(W+'r.wav'); A=np.frombuffer(w.readframes(w.getnframes()),np.int16).reshape(-1,2)
FPS=50; sp=1; src=[]; aud=[]; caps=[]; fast=[]; P=[['x',None,0,0]]+M
for m,n in zip(P,P[1:]):
    if m[0]=='speed': sp=m[1]
    t=len(src)/FPS
    if m[0]=='cap': caps.append((t,m[1]))
    if m[0]=='x' and n[3]==0: continue
    ds=n[3]-m[3]; k=round(ds/44100*FPS/sp)
    if k<=0: continue
    if sp>1: fast.append((t,t+k/FPS,sp))
    f=m[2]+(np.arange(k)/k)*(n[2]-m[2]); src+=list(f.astype(int))
    N=k*44100//FPS; a=np.zeros((N,2),np.int16)
    if sp==1: q=A[m[3]:m[3]+N]; a[:len(q)]=q
    aud.append(a)
T=len(src)/FPS; print('length',T)
a=np.concatenate(aud).astype(np.float32); a=(a-np.median(a))*2.2
o=wave.open(W+'a.wav','wb'); o.setnchannels(2); o.setsampwidth(2); o.setframerate(44100); o.writeframes(np.clip(a,-32000,32000).astype(np.int16).tobytes()); o.close()
def ts(t): return '%d:%02d:%05.2f'%(t//3600,t//60%60,t%60)
with open(W+'c.ass','w') as f:
    f.write('[Script Info]\nScriptType: v4.00+\nPlayResX: 1920\nPlayResY: 1080\n[V4+ Styles]\nFormat: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding\n'
     'Style: C,DejaVu Sans,42,&H00FFFFFF,&H00FFFFFF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,0,0,2,20,20,34,1\nStyle: F,DejaVu Sans,34,&H0040D8FF,&H00FFFFFF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,0,0,9,20,24,24,1\n[Events]\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n')
    for i,(t,s) in enumerate(caps): f.write('Dialogue: 0,%s,%s,C,,0,0,0,,%s\n'%(ts(t),ts(caps[i+1][0] if i+1<len(caps) else T),s))
    for x,y,s in fast: f.write('Dialogue: 0,%s,%s,F,,0,0,0,,%d× gyorsítva\n'%(ts(x),ts(y),s))
json.dump(caps,open(W+'caps.json','w'),ensure_ascii=False)
if len(sys.argv)<2: sys.exit()
p=subprocess.Popen(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','rgb24','-s','768x240','-r',str(FPS),'-i','-','-i',W+'a.wav','-vf',
 'scale=1536:960:flags=neighbor,pad=1920:1080:192:0:black,drawbox=0:965:1920:115:0x20203a:fill,ass='+W+'c.ass','-c:v','libx264','-preset','veryfast','-tune','animation','-crf','19','-pix_fmt','yuv420p','-c:a','aac','-b:a','128k','-movflags','+faststart','-shortest',sys.argv[1]],stdin=subprocess.PIPE)
last=-1
ks=np.searchsorted(idx,np.array(src),'right')-1
for k in ks:
    if k!=last: last=k; fr=pal[b[max(k,0),4+768*38:4+768*278]].tobytes()
    p.stdin.write(fr)
p.stdin.close(); print(p.wait())
