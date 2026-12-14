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
        burst[0]-=1; u.mem_write(0x8000ea70,b''.join(struct.pack('>i',random.randint(-2**29,2**29)) for _ in range(64)))
uc.hook_add(UC_HOOK_CODE,prehook,begin=int(m['vp_pre'],16),end=int(m['vp_pre'],16))
def L(a,n): return struct.unpack('>%di'%n,bytes(uc.mem_read(a,4*n)))
def I(n,k=1): return struct.unpack('>%di'%k,bytes(uc.mem_read(int(m[n],16),4*k)))
def shot(n): scr.render(s.screen_at(s.now_ms()-5),os.path.join(OUT,n+'.png'),scale=3)
def seg(name,ms=2000):
    n0=len(s.pcm); burst[0]=15; s.run_ms(ms)
    a=np.frombuffer(bytes(s.pcm[n0:]),'<i2').astype(float).reshape(-1,2)
    env=[int(np.sqrt((a[i:i+4800]**2).mean())) for i in range(0,len(a),4800)]
    lr=np.corrcoef(a[4800:,0],a[4800:,1])[0,1] if a[4800:].std()>0 else 0
    print('%-10s S %s env %s corr %.2f lines %s dif %s'%(name,I('S',8),' '.join(map(str,env)),lr,L(0x8000d1f8,9),[x//4 for x in L(0x8000e210,8)]),flush=True)
s.run_ms(300); s.press(1); s.tap(22); s.release(1); s.run_ms(300); s.tap(17); s.run_ms(300)
A,Bk,C,D=[S.encoder_number(c) for c in 'ABCD']
seg('default')
for i in range(5): s.turn(A,8); s.run_ms(100)
s.run_ms(3000); shot('p2_size_max'); seg('size_max',3000)
for i in range(10): s.turn(A,-8); s.run_ms(100)
s.run_ms(3000); seg('size_min',2000)
for i in range(10): s.turn(D,-8); s.run_ms(100)
seg('width_min')
for i in range(10): s.turn(Bk,-8); s.run_ms(100)
shot('p2_all'); seg('diff_min')
