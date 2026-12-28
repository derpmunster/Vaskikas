from round1 import *
OUT="/home/user/listen/r3"
import round2
N=dict(b16=1,p8=2,f8=3,g8=4,gam=5,cel=6,o4=7,f4=8,q=9,o2=10,mix=11,tr=12,ob=13,sub=14,op=15,trb=16)
def reg(**k): return ["windWho=60","xyY=1"]+[f"orgStop{i}={k.get(n,0)}" for n,i in N.items()]
FX=["fxRvOn=1","fxRvSize=0.9","fxRvDecay=4.2","fxRvDamp=0.45","fxRvMix=0.3","windStage=0.55"]
T="p.7 A5/.12 G5/.12 A5/1.6 R/.5 G5/.12 F5/.12 E5/.12 D5/.12 C#5/.5 D5/1.4 R/.6 A4/.12 G4/.12 A4/1.4 R/.4 E4/.3 F4/.3 C#4/.3 D4/1.2 R/.5 A3/.12 G3/.12 A3/1.6 R/.3 G3/.12 F3/.12 E3/.12 D3/.12 C#3/.5 D3/1.2 R/.4"
T8=re.sub(r'([A-G]#?)(\d)/',lambda m:m[1]+str(int(m[2])-1)+'/',T)
tl=sum(float(w.split("/")[1]) for w in T.split() if "/" in w)
CH=[re.sub(r"~","",c) for c in round2.CH]
S=[
("plenum","Principals, a hymn","Principals 8, 4 and 2 feet with the mixture and the pedal.",80,CH,reg(p8=1,o4=1,o2=.8,mix=.8,sub=1,g8=.5),""),
("toccata","Full organ","The opening of Bach's Toccata in D minor: everything but the soft stops.",62,[T,T8,f"R/{tl} D2/6",f"R/{tl+.5} C#3/2.5 D3/3",f"R/{tl+.9} E3/2.1 F#3/3",f"R/{tl+1.3} G3/1.7 A3/3",f"R/{tl+1.7} Bb3/1.3 D4/3"],reg(b16=.6,p8=1,o4=1,q=.7,o2=1,mix=1,tr=.9,sub=1,op=.7,trb=.9),""),
("flutes","Flutes with the tremulant","Flutes 8 and 4 feet, quiet.",72,["p.6 E5/1 G5/1 F5/.5 E5/.5 D5/1 E5/1 C5/1 D5/2 E5/1 G5/1 A5/.5 G5/.5 F5/1 E5/.5 D5/.5 C5/3","C4/4 C4/2 B3/2 C4/2 C4/2 C4/1 C4/3","G3/2 A3/2 A3/2 G3/2 G3/2 F3/2 G3/1 E3/3"],reg(f8=1,f4=.7)+["orgTremulant=0.45"],""),
("celeste","Voix celeste, the swell box opens","Slow chords of soft strings, with the pedal.",60,["E5/4 F5/4 D5/4 E5/4","C5/4 C5/4 B4/4 C5/4","G4/4 A4/4 G4/4 G4/4","C3/4 F2/4 G2/4 C3/4"],reg(cel=1,gam=.4,sub=.6),"swell"),
("trumpet","A trumpet tune","One reed over the principal.",112,["D5/1 E5/.5 F#5/.5 G5/1 A5/1 F#5/1.5 E5/.5 D5/1 A5/1 B5/.5 A5/.5 G5/.5 F#5/.5 E5/1 A5/1 F#5/1 E5/1 D5/2","F#4/2 E4/2 F#4/2 F#4/2 G4/2 E4/2 D4/1 C#4/1 D4/2","D3/2 C#3/2 D3/2 D3/2 G2/2 A2/2 A2/2 D3/2"],reg(tr=.9,p8=.6,o4=.4,sub=.6),""),
("gedackt","Gedackt 8' alone","Quick notes, so that the start of each pipe is heard.",116,["G4/.5 B4/.25 D5/.25 G5/.5 D5/.25 B4/.25 C5/.5 E5/.25 G5/.25 E5/.5 C5/.5 D5/.25 C5/.25 B4/.25 A4/.25 G4/.5 F#4/.5 G4/2","G3/1 B3/1 C4/1 G3/1 D4/1 D3/1 G3/2"],reg(g8=1),""),
]
def one(s):
    i,name,about,bpm,voices,kv,at=s; notes=[]; secs=0
    for v,t in enumerate(voices):
        P[i]=(bpm,t); n,e=phrase(i,v); notes+=[(a+(0 if True else 0),l-.02,k,q,0) for a,l,k,q,c in n]; secs=max(secs,e)
    os.environ["SETAT"]=";".join(f"{t*.25:.2f},orgSwell={min(1,.25+.75*max(0,t*.25-2)/9):.3f}" for t in range(60)) if at else ""
    WHO[i]=60; f=f"{OUT}/{i}"; play(i,notes,secs+2,f+"-0.wav",*kv,*FX); x,sr=sf.read(f+"-0.wav"); save(x,sr,f)
    return i,round(secs+2,1),round(level(x),1),round(float(abs(x).max()),2)
if __name__=="__main__":
    with ProcessPoolExecutor(4) as p:
        for r in p.map(one,[s for s in S if not sys.argv[1:] or s[0] in sys.argv[1:]]): print(*r)
