import sys,os,struct,json,re,random
sys.path.insert(0,'/root/w/emu/src'); sys.path.insert(0,'/root/w')
from emu import portable
B=sys.argv[1]; m=json.load(open(sys.argv[2])); OUT=sys.argv[3]; os.makedirs(OUT,exist_ok=True)
paths=portable.open_paths(B); portable.apply_env(paths)
from emu import session as S
from unicorn import UC_HOOK_CODE
import scr, numpy as np
src=open('/root/w/vplus/vp.c').read(); blk=src[src.index('static const u8 PS[NP][7]'):]
rows=[(n,tuple(int(x) for x in v.split(','))) for n,v in re.findall(r"/\* (\w+)\s*\*/ \{([^}]*)\}",blk[:blk.index('};')+2])]
syx=[f for f in os.listdir(B) if f.endswith('.syx')][0]
snapd=os.path.join(B,'snapshots',os.listdir(os.path.join(B,'snapshots'))[0])
s=S.Session(snapd+'/gui.snap', os.path.join(B,syx), audio=True, ddr=134217728)
uc=s.m.uc; R=lambda a,n: bytes(uc.mem_read(a,n))
noise=[1]
def prehook(u,a,sz,d):
    if noise[0]: u.mem_write(0x8000ea70,b''.join(struct.pack('>i',random.randint(-2**27,2**27)) for _ in range(64)))
uc.hook_add(UC_HOOK_CODE,prehook,begin=int(m['vp_pre'],16),end=int(m['vp_pre'],16))
def name():
    v=struct.unpack('>8i',R(int(m['S'],16),32))[:7]
    for n,r in rows:
        if all(v[i]==r[i] or (i==5 and v[4]==0 and r[4]==0) for i in range(7)): return n
    return 'USER'
L=lambda: struct.unpack('>9i',R(0x8000d1f8,36))
s.run_ms(300); s.press(1); s.tap(22); s.release(1); s.run_ms(300); s.tap(17); s.run_ms(1500)
print('start',name(),L()[1:4])
H=S.encoder_number('H')
for i in range(4): s.turn(H,3,after_ms=40)        # STOCK -> 4 steps up = HALL
s.run_ms(10); print('while turning: settings',name(),'lines',L()[1:4])
scr.render(s.screen_at(s.now_ms()-5),OUT+'/pending.png',scale=3)
n0=len(s.pcm); t0=s.now_ms(); trace=[]
for k in range(160):
    s.run_ms(10); trace.append((int(s.now_ms()-t0),name(),L()[1]))
a=np.frombuffer(bytes(s.pcm[n0:]),'<i2').astype(float).reshape(-1,2)
env=[int(np.sqrt((a[i:i+480]**2).mean())) for i in range(0,len(a)-480,480)]
first_load=next((t for t,n,l in trace if n!='STOCK'),None); first_move=next((t for t,n,l in trace if l!=trace[0][2]),None)
print('loaded at ms',first_load,'lines start moving at ms',first_move,'final',trace[-1])
print('wet level every 10 ms:',' '.join(map(str,env[:120])))
s.press(1); s.turn(H,1); s.release(1); s.run_ms(1500); print('FUNC+H ->',name())
