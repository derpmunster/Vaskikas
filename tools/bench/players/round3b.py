# The same notes on a recorded organ (Silbermann positive, CC BY-SA) and on ours, both dry and then in one and the same room.
from round3 import *
import glob
from scipy.signal import fftconvolve
SR=48000; rg=np.random.default_rng(4); t=np.arange(int(2.6*SR))/SR
IR=np.stack([rg.standard_normal(len(t))*10**(-3*t/2.0)*np.minimum(1,t/.02) for _ in(0,1)],1); IR=np.apply_along_axis(lambda c:np.convolve(c,np.ones(5)/5,"same"),0,IR); IR/=np.sqrt((IR**2).sum(0))
def room(x): x=np.pad(x,((0,int(2*SR)),(0,0))); return x+.42*np.stack([fftconvolve(x[:,c],IR[:,c])[:len(x)] for c in(0,1)],1)
STEP={"C":0,"D":2,"E":4,"F":5,"G":7,"A":9,"B":11}; REC={}
for f in glob.glob("/home/user/ref/organ/silb/*.ogg"):
    m=re.search(r"/(\w+?)_0250_\w+_([A-H]s?)(\d)\.ogg",f); 
    if m: REC[m[1],STEP[m[2][0]]+len(m[2])-1+12*(int(m[3])+2)]=f
def pipe(st,k,dur):
    near=min((q for a,q in REC if a==st),key=lambda q:abs(q-k)); x,sr=sf.read(REC[st,near]); sr*=2**((k-near)/12); x=x if x.ndim==2 else np.stack([x,x],1); e=np.sqrt((x[:len(x)//240*240].reshape(-1,240,2)**2).mean((1,2))); on=max(0,(np.where(e>.1*np.percentile(e,80))[0][0]-2)*240)
    x=x[on:]
    if abs(sr-SR)>1: i=np.arange(int(len(x)*SR/sr))*sr/SR; x=np.stack([np.interp(i,np.arange(len(x)),x[:,c]) for c in(0,1)],1)
    if (.035+dur)*SR>len(x): print("short",st,k,len(x)/SR,dur)
    x=x[:int((dur+.035)*SR)].copy(); n=int(.05*SR); x[-n:]*=np.cos(np.linspace(0,np.pi/2,n))[:,None]**2; x[:96]*=np.linspace(0,1,96)[:,None]; return x
JOB={"gedackt":(["ged8"],dict(g8=1)),"plenum":(["ged8","princ4","oct2"],dict(g8=1,o4=1,o2=1))}
for i,(stops,regs) in JOB.items():
    s=[q for q in S if q[0]==i][0]; notes=[]; secs=0
    for v,tx in enumerate(s[4]):
        P[i]=(s[3],tx); n,e=phrase(i,v); notes+=[(a,l-.02,k,q,0) for a,l,k,q,c in n]; secs=max(secs,e)
    lo=min(k for a,l,k,q,c in notes); hi=max(k for *_,k,q,c in notes); print(i,lo,hi,min(k for st,k in REC),max(k for st,k in REC))
    notes=[(a,l,k if k>=(49 if len(stops)>1 else 37) else k+12,q,c) for a,l,k,q,c in notes]; out=np.zeros((int((secs+1)*SR),2))
    for a,l,k,q,c in notes:
        for st in stops: x=pipe(st,k,l); j=int(a*SR); out[j:j+len(x)]+=x[:len(out)-j]
    save(room(out),SR,f"{OUT}/{i}-recorded")
    WHO[i]=60; f=f"{OUT}/{i}-dry.wav"; play(i,notes,secs+1,f,*reg(**regs),"orgSplit=0","windStage=0"); x,sr=sf.read(f); save(room(x),sr,f"{OUT}/{i}-same")
