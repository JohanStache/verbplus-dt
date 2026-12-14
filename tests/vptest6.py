import sys,struct,os,json,random,bisect
sys.path.insert(0,'/root/w/emu/src'); sys.path.insert(0,'/root/w')
from emu import portable
B=sys.argv[1]; MAP=sys.argv[2]
paths=portable.open_paths(B); portable.apply_env(paths)
from emu import session as S
from unicorn import UC_HOOK_CODE
from emu import cftiming, cfisa
import numpy as np
syx=[f for f in os.listdir(B) if f.endswith('.syx')][0]
snapd=os.path.join(B,'snapshots',os.listdir(os.path.join(B,'snapshots'))[0])
s=S.Session(snapd+'/gui.snap', os.path.join(B,syx), audio=True, ddr=134217728)
uc=s.m.uc; m=json.load(open(MAP))
PRE=int(m['vp_rvpre'],16); POST=int(m['vp_rvpost'],16); KEY=int(m['vp_key'],16)
noise=[0]
def prehook(u,a,sz,d):
    if noise[0]: u.mem_write(0x8000ea70,b''.join(struct.pack('>i',random.randint(-2**27,2**27)) for _ in range(64)))
uc.hook_add(UC_HOOK_CODE,prehook,begin=int(m['vp_pre'],16),end=int(m['vp_pre'],16))
AUD=('vp_pre','vp_post','vp_rvpre','vp_rvpost','reload','sadd','exp2q','isqrt','vp_gen')
_sy=sorted((int(v,16),k.split(':')[1]) for k,v in m.items() if isinstance(v,str) and k.startswith('verbplus-dt:'))
_sa=[a for a,_ in _sy]
def fname(a): i=bisect.bisect_right(_sa,a)-1; return _sy[i][1] if i>=0 else '?'
class C:
    def __init__(c): c.cache={}; c.cyc=0; c.blocks=0
    def hook(c,uc,a,size,d):
        if a==PRE: c.blocks+=1
        if fname(a) not in AUD: return
        k=c.cache.get(a)
        if k is None:
            raw=bytes(uc.mem_read(a,22)); k=c.cache[a]=max(cftiming.static_cost(cfisa.decode(lambda o:(raw[o]<<8)|raw[o+1],0)),1)
        c.cyc+=k
cc=C(); uc.hook_add(UC_HOOK_CODE,cc.hook,begin=PRE,end=KEY-1)
def I(n,k=1): return struct.unpack('>%di'%k,bytes(uc.mem_read(int(m[n],16),4*k)))
def run(name,ms):
    cc.cyc=0; cc.blocks=0; n0=len(s.pcm); s.run_ms(ms)
    a=np.frombuffer(bytes(s.pcm[n0:]),'<i2').astype(float).reshape(-1,2)
    w=1200; env=np.array([np.sqrt((a[i:i+w]**2).mean()) for i in range(0,len(a)-w,w)])
    mins=[i*25 for i in range(1,len(env)-1) if env[i]<env[i-1] and env[i]<=env[i+1] and env[i]<0.6*env.max()]
    print('%-9s S %s cyc/block %d  min/max %.2f  dips(ms) %s'%(name,I('S',8),cc.cyc//max(1,cc.blocks),env.min()/max(1,env.max()),mins[:12]),flush=True)
    return env
s.run_ms(300); s.press(1); s.tap(22); s.release(1); s.run_ms(300); s.tap(17); s.run_ms(300)
noise[0]=1; s.run_ms(1500)
run('off',1500)
E=S.encoder_number('E')
for i in range(14): s.turn(E,10,after_ms=30)
s.run_ms(300)
run('stopped',2500)
s.tap(10); s.run_ms(200)
e=run('playing',3000)
print('transport',struct.unpack('>i',bytes(uc.mem_read(0x4199ec2c,4)))[0],'tempo',struct.unpack('>i',bytes(uc.mem_read(0x4020df10,4)))[0])
F=S.encoder_number('F')
s.turn(F,-6,after_ms=60); s.run_ms(300); run('1/8T?',2000)
print('env playing (25ms):',' '.join('%d'%x for x in e[:60]))
