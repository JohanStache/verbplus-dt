import sys,struct,os,json,random
sys.path.insert(0,'/root/w/emu/src'); sys.path.insert(0,'/root/w')
from emu import portable
B=sys.argv[1]; MAP=sys.argv[2]; OUT=sys.argv[3]; os.makedirs(OUT,exist_ok=True)
paths=portable.open_paths(B); portable.apply_env(paths)
from emu import session as S
from unicorn import UC_HOOK_CODE
import scr, numpy as np
syx=[f for f in os.listdir(B) if f.endswith('.syx')][0]
snapd=os.path.join(B,'snapshots',os.listdir(os.path.join(B,'snapshots'))[0])
s=S.Session(snapd+'/gui.snap', os.path.join(B,syx), audio=True, ddr=134217728)
uc=s.m.uc; m=json.load(open(MAP))
burst=[0]
def prehook(u,a,sz,d):
    if burst[0]>0:
        burst[0]-=1; u.mem_write(0x8000ea70,b''.join(struct.pack('>i',random.randint(-2**28,2**28)) for _ in range(64)))
uc.hook_add(UC_HOOK_CODE,prehook,begin=int(m['vp_pre'],16),end=int(m['vp_pre'],16))
def I(n,k=1): return struct.unpack('>%di'%k,bytes(uc.mem_read(int(m[n],16),4*k)))
def shot(n): scr.render(s.screen_at(s.now_ms()-5),os.path.join(OUT,n+'.png'),scale=3)
def seg(name,ms=3000):
    n0=len(s.pcm); burst[0]=30; s.run_ms(ms)
    a=np.frombuffer(bytes(s.pcm[n0:]),'<i2').astype(float).reshape(-1,2)
    env=[int(np.sqrt((a[i:i+4800]**2).mean())) for i in range(0,len(a),4800)]
    print('%-7s S %s  env %s'%(name,I('S',8),' '.join(map(str,env))),flush=True)
s.run_ms(300); s.press(1); s.tap(22); s.release(1); s.run_ms(300); s.tap(17); s.run_ms(300)
H=S.encoder_number('H')
names=["STOCK","ROOM","BOOTH","PLATE","HALL","CHURCH","BLOOM","ECHOES","DUCKED","SWELL","DUSTY","CRUSH","MONO"]
seg('STOCK'); shot('t00')
for p in range(1,13):
    s.turn(H,6,after_ms=60); s.run_ms(2500); shot('t%02d'%p); seg(names[p])
s.turn(S.encoder_number('A'),3); s.run_ms(300); shot('user')
s.turn(H,6,after_ms=60); s.run_ms(300); print('from user ->',I('S',8))
s.press(1); s.turn(H,1); s.release(1); s.run_ms(4000)
print('FUNC+H', I('S',8), 'GT==stock', bytes(uc.mem_read(int(m['GT'],16),4096))==bytes(uc.mem_read(0x40190390,4096)))
