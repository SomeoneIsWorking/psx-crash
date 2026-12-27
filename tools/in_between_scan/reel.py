"""spin.py GAME EXE OUT [KEY=VAL ...]: film spins picture by picture with the player's words at each tick."""
import sys, os, re, time, threading, select, json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"external/psxport/tools/port"))
import film
from PIL import Image
PLAYER={1:0x80060DB0,2:0x8005F38C,3:0x80060A90}
LEVEL={1:0x80056710,2:0x8005F3EC,3:0x80060ABC}
FIRST={1:0x09,2:0x1E,3:0x0B}
OFF={1:dict(trans=0x80,rot=0x8C,scale=0x98,anim=0x108,frame=0x10C,state=0x2C),2:dict(trans=0x60,rot=0x6C,scale=0x78,anim=0xE8,frame=0xEC,block=0x10),3:dict(trans=0x60,rot=0x6C,scale=0x78,anim=0xE8,frame=0xEC,block=0x10)}
def disc(n):
    for l in (ROOT/".env").read_text().splitlines():
        if l.startswith(f"PSXPORT_CRASH{n}_DISC="): return l.split("=",1)[1].strip().strip('"')
class Stage(film.Film):
    def __init__(s,n,exe,out,settings=None,port=6340,size=(1280,720),env=None):
        s.n=n
        super().__init__(Path(exe),Path(out),disc=disc(n),size=size,port=port+n,settings={"aspect":"1","fps60":"1","ires":"0"}|(settings or {}),environment={"PSXPORT_NOPACE":"1","PSXPORT_WATCHDOG":"60"}|(env or {}))
        s.send("pause"); f=s.client.frame()
        if f<900: s.step(900-f)
    def step(s,k):
        end=s.client.frame()+k; s.send(f"step {k}"); lim=time.monotonic()+120
        while s.client.frame()<end:
            time.sleep(0.003)
            if time.monotonic()>lim: raise RuntimeError("stuck")
    def arrive(s,l):
        r=s.send(f"warp scene 0x{l:02X}")
        if "ok" not in r: raise RuntimeError(r)
        for _ in range(120):
            s.step(10)
            if s.client.word(LEVEL[s.n])==l and s.client.word(PLAYER[s.n]): return
        raise RuntimeError("never began")
    def words(s):
        o=OFF[s.n]; p=s.client.word(PLAYER[s.n]); c=s.client
        r={k:c.words(p+o[k],3) for k in("trans","rot","scale")}|{k:c.word(p+o[k]) for k in("anim","frame")}
        if r["anim"]: r["head"]=c.words(r["anim"],4)
        if "block" in o:
            b=c.word(p+o["block"]); r["block"]=c.words(b,0x40//4) if b else None
        else:
            r["exec"]=c.word(p+0x20); r["wait"]=c.word(c.word(p+0xDC)-4)
        return r
    def reel(s,name,ticks,events):
        """events {tick: [commands]}; every picture kept; log of pictures and words after each tick"""
        d=s.out/name; d.mkdir(exist_ok=True); pipe=s.out/"p.pipe"; pipe.unlink(missing_ok=True); os.mkfifo(pipe)
        pics=[]; stop=threading.Event()
        fd=open(os.open(pipe,os.O_RDONLY|os.O_NONBLOCK),"rb",buffering=0)
        m=re.search(r"(\d+)x(\d+) (bgra|rgba)",s.send(f"film {pipe}")); w,h,order=int(m[1]),int(m[2]),m[3]
        def read():
            buf=bytearray(); last=b''
            while not stop.is_set():
                if not select.select([fd],[],[],0.1)[0]: continue
                p=fd.read(w*h*4-len(buf))
                if not p: continue
                buf+=p
                if len(buf)==w*h*4:
                    i=Image.frombuffer("RGBA",(w,h),bytes(buf),"raw","BGRA" if order=="bgra" else "RGBA",0,1).convert("RGB")
                    if bytes(buf)!=last: i.save(d/f"{len(pics):03d}.png",compress_level=1); pics.append(1); last=bytes(buf)
                    buf.clear()
        t=threading.Thread(target=read,daemon=True); t.start(); log=[]
        at=sorted(set(events)|{0,ticks})
        for a,b in zip(at,at[1:]):
            for e in events.get(a,[]): s.send(e)
            s.step(b-a)
        time.sleep(0.2); s.send("film"); time.sleep(0.3); stop.set(); t.join(); fd.close(); pipe.unlink()
        s.send(f"state load {s.state}"); s.step(3)
        for k in range(ticks):
            for e in events.get(k,[]): s.send(e)
            s.step(1); log.append(dict(tick=k)|s.words())
        (d/"log.json").write_text(json.dumps(log)); print(name,len(pics),"pictures",flush=True)
SPIN="sq"
def scenes(n):
    # name -> (ticks, events). a spin is ~10-20 ticks
    return {"still":(45,{2:["press sq"],5:["release sq"]}),
            "run":(45,{0:["press up"],8:["press sq"],11:["release sq"],44:["release up"]}),
            "air":(50,{2:["press x"],6:["press sq"],9:["release sq"],12:["release x"]}),
            "slide":(40,{0:["press up"],10:["press o"],14:["release o"],39:["release up"]}),
            "pause":(30,{2:["press start"],5:["release start"]}),
            "hud":(70,{2:["press t"],5:["release t"]}),
            "hudmid":(60,{2:["press t"],4:["release t"],8:["press t"],10:["release t"],16:["press t"],18:["release t"],30:["press t"],32:["release t"]}),
            "pausehud":(40,{2:["press start"],4:["release start"],24:["press start"],26:["release start"]}),
            "fruit":(110,{0:["press up"],100:["release up"]}),
            "double":(50,{2:["press sq"],5:["release sq"],14:["press sq"],17:["release sq"]})}
if __name__=="__main__":
    n=int(sys.argv[1]); st=dict(a.split("=") for a in sys.argv[4:]); st0=st.pop("settle","500"); names=st.pop("scenes","still,run,air,slide,double").split(","); lv=int(st.pop("level",hex(FIRST[n])),16)
    with Stage(n,sys.argv[2],sys.argv[3],st) as s:
        s.arrive(lv); s.step(int(st0)); state=s.state=s.out/"start.state"; print(s.send(f"state save {state}")); s.step(2)
        for name in names:
            print(s.send(f"state load {state}")); s.step(3); s.reel(name,*scenes(n)[name])
