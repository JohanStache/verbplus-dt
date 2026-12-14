import sys,struct,os,json,random
sys.path.insert(0,'/root/w/emu/src'); sys.path.insert(0,'/root/w'); sys.path.insert(0,'/root/w/cpu')
from emu import portable
B=sys.argv[1]; MAP=sys.argv[2]; OUT=sys.argv[3]; os.makedirs(OUT,exist_ok=True)
paths=portable.open_paths(B); portable.apply_env(paths)
from emu import session as S
from unicorn import UC_HOOK_CODE
import scr, numpy as np, cyc
syx=[f for f in os.listdir(B) if f.endswith('.syx')][0]
snapd=os.path.join(B,'snapshots',os.listdir(os.path.join(B,'snapshots'))[0])
s=S.Session(snapd+'/gui.snap', os.path.join(B,syx), audio=True, ddr=134217728)
uc=s.m.uc; m=json.load(open(MAP))
PRE=int(m['vp_rvpre'],16); POST=int(m['vp_rvpost'],16)
noise=[0]; amp=[2**27]
def prehook(u,a,sz,d):
    if noise[0]: u.mem_write(0x8000ea70,b''.join(struct.pack('>i',random.randint(-amp[0],amp[0])) for _ in range(64)))
uc.hook_add(UC_HOOK_CODE,prehook,begin=int(m['vp_pre'],16),end=int(m['vp_pre'],16))
# cycle counting only inside our two hooks
from emu import cftiming, cfisa
KEY=int(m['vp_key'],16)
class C:
    def __init__(c): c.cache={}; c.cyc=0; c.blocks=0; c.on=False
    def reset(c): c.cyc=0
    def hook(c,uc,a,size,d):
        if a==PRE: c.blocks+=1; c.on=True
        if a==POST: c.on=True
        if not c.on: return
        k=c.cache.get(a)
        if k is None:
            raw=bytes(uc.mem_read(a,22)); ins=cfisa.decode(lambda o:(raw[o]<<8)|raw[o+1],0)
            k=c.cache[a]=max(cftiming.static_cost(ins),1)
        if fname(a) not in AUD: return
        c.cyc+=k
AUD=('vp_pre','vp_post','vp_rvpre','vp_rvpost','reload','sadd','exp2q','isqrt')
_sy=sorted((int(v,16),k.split(':')[1]) for k,v in m.items() if isinstance(v,str) and k.startswith('verbplus-dt:'))
import bisect
_sa=[a for a,_ in _sy]
def fname(a): i=bisect.bisect_right(_sa,a)-1; return _sy[i][1] if i>=0 else '?'
cc=C(); uc.hook_add(UC_HOOK_CODE,cc.hook,begin=PRE,end=KEY-1)
def off(u,a,sz,d): cc.on=False
for r in (0x4007203a,0x40072058): uc.hook_add(UC_HOOK_CODE,off,begin=r,end=r)
def I(n,k=1): return struct.unpack('>%di'%k,bytes(uc.mem_read(int(m[n],16),4*k)))
def shot(n): scr.render(s.screen_at(s.now_ms()-5),os.path.join(OUT,n+'.png'),scale=3)
def run(name,on_ms=1000,off_ms=1000):
    cc.reset(); cc.blocks=0
    n0=len(s.pcm); noise[0]=1; s.run_ms(on_ms); noise[0]=0; s.run_ms(off_ms)
    a=np.frombuffer(bytes(s.pcm[n0:]),'<i2').astype(float).reshape(-1,2)
    env=[int(np.sqrt((a[i:i+4800]**2).mean())) for i in range(0,len(a),4800)]
    rep=np.mean(np.all(a[1:]==a[:-1],axis=1)) if len(a)>1 else 0
    print('%-9s S %s  cyc/block %d  env %s  repeated %.2f'%(name,I('S',8),cc.cyc//max(1,cc.blocks),' '.join(map(str,env)),rep),flush=True)
s.run_ms(300); s.press(1); s.tap(22); s.release(1); s.run_ms(300); s.tap(17); s.run_ms(300)
E,F,G,D,A=[S.encoder_number(c) for c in 'EFGDA']
run('default')
for i in range(12): s.turn(E,10,after_ms=30)
s.run_ms(300); run('duck100')
for i in range(6): s.turn(F,-10,after_ms=30)
s.run_ms(300); run('duck_fast')
for i in range(12): s.turn(E,-10,after_ms=30)
for i in range(8): s.turn(F,10,after_ms=30)
for i in range(4): s.turn(G,-10,after_ms=30)
s.run_ms(300); run('lofi_a'); shot('p2_lofi')
for i in range(12): s.turn(G,-10,after_ms=30)
s.run_ms(300); run('lofi_min')
for i in range(12): s.turn(E,10,after_ms=30)
for i in range(6): s.turn(D,-10,after_ms=30)
for i in range(6): s.turn(A,10,after_ms=30)
run('all_glide',300,0)
s.run_ms(3000); run('all'); shot('p2_all')
import struct as _s
for k in 'ADEFG':
    s.press(1); s.turn(S.encoder_number(k),1); s.release(1); s.run_ms(100)
s.run_ms(4000); run('back_stock')
print('GT==stock', bytes(uc.mem_read(int(m['GT'],16),4096))==bytes(uc.mem_read(0x40190390,4096)), 'lines', _s.unpack('>9i',bytes(uc.mem_read(0x8000d1f8,36))))
