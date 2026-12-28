# Recorded organ pipes: overtones of the held tone, how fast each comes, the noise. Numbers only.
import os; os.environ["OMP_NUM_THREADS"]="1"
import sys,struct,glob,re,json,numpy as np,soundfile as sf
from concurrent.futures import ProcessPoolExecutor
O=os.environ.get("VASKIKAS_REF","/home/user/ref")+"/organ/"
def midi(f):
    d=open(f,"rb").read(); div=struct.unpack(">H",d[12:14])[0];p=14;on={};out=[]
    while p<len(d):
        n=struct.unpack(">I",d[p+4:p+8])[0];e=p+8+n;q=p+8;st=0;tempo=500000;sec=0
        while q<e:
            v=0
            while True:
                b=d[q];q+=1;v=v*128+(b&127)
                if b<128:break
            sec+=v*tempo/1e6/div
            if d[q]>=128: st=d[q];q+=1
            if st==255:
                l=d[q+1]
                if d[q]==81: tempo=int.from_bytes(d[q+2:q+2+l],"big")
                q+=2+l
            elif st>>4 in(12,13): q+=1
            else:
                k,v=d[q],d[q+1];q+=2
                if st>>4==9 and v: on[k]=sec
                elif st>>4 in(8,9) and k in on: out.append((on.pop(k),sec,k))
        p=e
    return sorted(out)
def solos(n): return [a for a in n if not any(b is not a and b[0]<a[1] and b[1]>a[0] for b in n)]
def tone(x,sr,f0guess,t0,t1):
    """f0, overtones in dB (24 of them), noise in 8 octave bands, the rise of the first 6 (ms to half), the early peak against the held level (dB)."""
    a=x[int((t0+.7*(t1-t0)-.3*(t1-t0))*sr):int((t1-.05)*sr)]; N=1<<18; w=np.hanning(len(a)); s=np.abs(np.fft.rfft(a*w,N))/w.sum()*2; hz=np.fft.rfftfreq(N,1/sr)
    def peak(f,r):
        i=np.where((hz>f*(1-r))&(hz<f*(1+r)))[0]
        if not len(i): return f,1e-9
        j=i[np.argmax(s[i])]; return hz[j],s[j]
    c=[peak(f0guess*k,.03)for k in(1,2,3)]; k=int(np.argmax([v for _,v in c])); f0=c[k][0]/(k+1)
    h=[20*np.log10(peak(f0*k,.012)[1]+1e-9) if f0*k<sr*.45 else -180 for k in range(1,25)]
    # rises
    rises=[];early=[]
    b=x[int((t0-.1)*sr):int((t0+1.0)*sr)]; t=np.arange(len(b))/sr
    for k in range(1,9):
        if f0*k>sr*.45: break
        L=max(int(.012*sr),int(3*sr/f0)); z=b*np.exp(-2j*np.pi*f0*k*t); w2=np.hanning(L); e=np.abs(np.convolve(z,w2/w2.sum(),"same")); held=np.median(e[int(.6*sr):int(.95*sr)]); i=np.where(e>held*.5)[0]
        rises.append(round(float(1000*(i[0]/sr-.1)),1) if len(i) else None); early.append(round(20.*float(np.log10(e[:int(.35*sr)].max()/held)),1))
    return dict(f0=round(float(f0),3),h=[round(v,1) for v in h],rise=rises,early=early)
def heers(stop):
    out={}
    for part in("C","Fis"):
        f=O+f"{stop}_{part}_UpperCenter.wav"
        if not os.path.exists(f): continue
        n=[(2*a,2*b,k) for a,b,k in solos(midi(O+f"MIDI_{part}.mid"))]; info=sf.info(f); x,sr=sf.read(f); x=x if x.ndim==1 else x[:,0]; x=np.concatenate([np.zeros(sr//2),x])
        # where the file starts against the MIDI: the first loud moment
        e=np.sqrt((x[:len(x)//480*480].reshape(-1,480)**2).mean(1)); lag=0
        first=n[0][0]; thr=e[:int(6*sr/480)].max()*.1; lag=np.argmax(e>thr)*480/sr-first
        out[part+"lag"]=float(round(lag,3))
        for a,b,k in n:
            f0=440*2**((k-69)/12)*{"Flute4":2,"Prestant4":2,"Violine4":2}.get(stop,1); out[k]=tone(x,sr,f0,a+lag,b+lag)
    return stop,out
def silb(stop):
    out={}
    for f in glob.glob(O+"silb/"+stop+"_*.ogg"):
        m=re.search(r"_([A-H]s?)(\d)\.ogg",f); 
        if not m: continue
        k={"C":0,"D":2,"E":4,"F":5,"G":7,"A":9,"B":11}[m[1][0]]+len(m[1])-1+12*(int(m[2])+2); x,sr=sf.read(f); x=x.mean(1) if x.ndim>1 else x
        e=np.sqrt((x[:len(x)//480*480].reshape(-1,480)**2).mean(1)); on=np.where(e>.2*np.percentile(e,80))[0]; t0,t1=on[0]*480/sr,on[-1]*480/sr
        if t0<.12: x=np.concatenate([np.zeros(int(.2*sr)),x]); t0+=.2;t1+=.2
        out[k]=tone(x,sr,440*2**((k-69)/12)*{"ged8":1,"princ4":2,"oct2":4,"qui113":6,"mixt2f":8}[stop],t0,min(t1,t0+3)); 
    return stop,out
if __name__=="__main__":
    H=sorted({os.path.basename(f).split("_")[0] for f in glob.glob(O+"*_UpperCenter.wav")})
    with ProcessPoolExecutor(4) as p: R=dict(list(p.map(heers,H))+[("silb_"+a,b) for a,b in p.map(silb,["ged8","princ4","oct2","qui113"])])
    json.dump(R,open(O+"measured.json","w"))
    for s,r in R.items():
        print("##",s,{k:v for k,v in r.items() if isinstance(k,str)})
        for k in sorted(k for k in r if not isinstance(k,str)):
            if s.startswith("silb") and k%6: continue
            q=r[k]; print(k,"%.1f"%q["f0"],"top %.0f h"%max(q["h"]),[round(v-max(q["h"])) for v in q["h"][:16]],"rise",[None if v is None else int(v) for v in q["rise"][:6]],"early",[int(v) for v in q["early"][:6]])
