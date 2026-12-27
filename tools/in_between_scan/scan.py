"""scan.py GAME EXE OUT [levels=0x..,.. spawns=N ticks=N acts=...]: every in-between of every level held against its two real pictures.
Writes OUT/hits.jsonl and a strip per place that has any."""
import sys, os, re, time, json, threading, select
from pathlib import Path
from concurrent.futures import ProcessPoolExecutor
sys.path.insert(0,str(Path(__file__).resolve().parent))
import numpy as np
from PIL import Image, ImageDraw
import reel, detect
W,H=960,540; SMALL=(480,270)
detect.R=9
def small(b): return np.asarray(Image.frombuffer("RGB",(W,H),b,"raw","RGB",0,1).resize(SMALL,Image.BILINEAR),dtype=np.int16)
def work(args):
    """judge one chunk: pictures i0-1..i1+1"""
    first,pics,place,out=args; f=[small(b) for b in pics]; e=[detect.env(x) for x in f]; hits=[]
    for k in range(1,len(f)-1):
        i=first+k
        if i%2: continue            # real pictures are the odd ones
        if (f[k-1]==f[k]).all() or (f[k]==f[k+1]).all(): continue
        x,g=detect.judge(f[k-1],f[k],f[k+1],e[k-1],e[k],e[k+1]); a,b=int(x.sum()),int(g.sum())
        if a<=25 and b<=25: continue
        hits.append(dict(place=place,pic=i,extra=a,at=detect.box(x),gone=b,gone_at=detect.box(g)))
        s=Image.new("RGB",(W*3,H))
        for c in (0,1,2): s.paste(Image.frombuffer("RGB",(W,H),pics[k-1+c],"raw","RGB",0,1),(c*W,0))
        d=ImageDraw.Draw(s)
        for m,col in ((x,"yellow"),(g,"cyan")):
            q=detect.box(m)
            if q: d.rectangle([W+q[0]*2-6,q[1]*2-6,W+q[2]*2+6,q[3]*2+6],outline=col)
        s.resize((1440,270)).save(Path(out)/f"{place}-{i:03d}.jpg",quality=85)
    return hits
ACTS={"mix":(110,{14:["press up"],50:["press x"],56:["release x"],66:["press sq"],69:["release sq"],80:["release up"],82:["press t"],85:["release t"]}),
      "idle":(60,{}),"right":(80,{2:["press right"],40:["press x"],46:["release x"],78:["release right"]})}
class Scan(reel.Stage):
    def raw(s,ticks,events):
        pipe=s.out/"p.pipe"; pipe.unlink(missing_ok=True); os.mkfifo(pipe); pics=[]; stop=threading.Event()
        fd=open(os.open(pipe,os.O_RDONLY|os.O_NONBLOCK),"rb",buffering=0)
        m=re.search(r"(\d+)x(\d+) (bgra|rgba)",s.send(f"film {pipe}")); w,h,order=int(m[1]),int(m[2]),m[3]; assert (w,h)==(W,H),(w,h)
        def read():
            buf=bytearray()
            while not stop.is_set():
                if not select.select([fd],[],[],0.1)[0]: continue
                p=fd.read(w*h*4-len(buf))
                if not p: continue
                buf+=p
                if len(buf)==w*h*4:
                    pics.append(Image.frombuffer("RGBA",(w,h),bytes(buf),"raw","BGRA" if order=="bgra" else "RGBA",0,1).convert("RGB").tobytes()); buf.clear()
        t=threading.Thread(target=read,daemon=True); t.start(); at=sorted(set(events)|{0,ticks})
        def quiet():
            n=-1
            while n!=len(pics): n=len(pics); time.sleep(0.04)
            return n
        kept=[]
        for a,b in zip(at,at[1:]):
            for e in events.get(a,[]): s.send(e)
            n0=quiet(); s.step(b-a); quiet(); kept+=pics[n0:n0+2*(b-a)]
            pics[:]=[]
        s.send("film"); time.sleep(0.1); stop.set(); t.join(); fd.close(); pipe.unlink(); return kept
def main():
    n=int(sys.argv[1]); st=dict(a.split("=",1) for a in sys.argv[4:]); lv=st.pop("levels",None); sp=int(st.pop("spawns","99")); acts=st.pop("acts","mix").split(","); settle=int(st.pop("settle","60"))
    levels=[int(x,16) for x in lv.split(",")] if lv else range(0x3D); total=0; places=0; seen=[]
    with ProcessPoolExecutor(5) as pool:
        jobs=[]; s=None
        def fresh():
            nonlocal s
            if s: 
                try: s.__exit__(None,None,None)
                except Exception: pass
            s=Scan(n,sys.argv[2],Path(sys.argv[3])/"run",dict(st),size=(W,H)); s.__enter__()
        out=Path(sys.argv[3]); out.mkdir(parents=True,exist_ok=True); (out/"run").mkdir(exist_ok=True); fresh(); log=open(out/"hits.jsonl","w")
        for l in levels:
            try:
                r=s.send(f"warp scene 0x{l:02X}")
                if "ok" not in r: print(f"0x{l:02X} refused: {r.strip()[:90]}",flush=True); continue
                for _ in range(120):
                    s.step(10)
                    if s.client.word(reel.LEVEL[n])==l and s.client.word(reel.PLAYER[n]): break
                else: print(f"0x{l:02X} never began",flush=True); fresh(); continue
                got=0
                for k in range(-1,sp):
                    if k>=0:
                        r=s.send(f"spawn {k}")
                        if "ok" not in r:
                            if k==0 or "count" in r or "has" in r: why=r.strip()[:90]
                            if k>0: break
                            continue
                        s.step(20)
                    s.step(settle)
                    for a in acts:
                        t,ev=ACTS[a]; p=s.raw(t,ev); place=f"c{n}-{l:02X}-{'w' if k<0 else k}-{a}"
                        if len(p)!=2*t: print(place,"pictures",len(p),"of",2*t,flush=True)
                        total+=len(p); places+=1; got+=1
                        for i in range(0,len(p)-1,24):
                            jobs.append(pool.submit(work,(max(i-1,0),p[max(i-1,0):i+25],place,str(out))))
                seen.append(l)
            except Exception as error:
                print(f"0x{l:02X} broke: {str(error)[:160]}",flush=True); fresh(); continue
            h=[]
            for j in jobs: h+=j.result()
            jobs=[]
            u={(x["place"],x["pic"]):x for x in h}.values()
            for x in u: log.write(json.dumps(x)+"\n")
            log.flush(); print(f"0x{l:02X} places {got} hits {len(u)}",flush=True)
        s.__exit__(None,None,None)
    print("levels",len(seen),"places",places,"pictures",total,"in-betweens",total//2)
if __name__=="__main__": main()
