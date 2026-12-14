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
def shot(n): scr.render(s.screen_at(s.now_ms()-5),os.path.join(OUT,n+'.png'),scale=3)
def seg(name,ms=1500):
    n0=len(s.pcm); burst[0]=15; s.run_ms(ms)
    a=np.frombuffer(bytes(s.pcm[n0:]),'<i2').astype(float).reshape(-1,2)
    env=[int(np.sqrt((a[i:i+4800]**2).mean())) for i in range(0,len(a),4800)]
    lr=np.corrcoef(a[4800:,0],a[4800:,1])[0,1] if a[4800:].std()>0 else 0
    print('%-12s env %s  L/R corr %.2f'%(name,' '.join(map(str,env)),lr), ' lines',L(0x8000d1f8,9),'mods',L(0x8000d1cc,2),'dif',[x//4 for x in L(0x8000e210,8)],flush=True)
    np.save(os.path.join(OUT,name+'.npy'),a)
s.run_ms(300); s.press(1); s.tap(22); s.release(1); s.run_ms(300)
seg('stock-page1')
s.tap(17); s.run_ms(300); shot('p2_default')
seg('default')
A,Bk,C,D,E,F,G,H=[S.encoder_number(c) for c in 'ABCDEFGH']
s.turn(A,30); s.run_ms(2500); shot('p2_size'); seg('size_big')
s.turn(A,-60); s.run_ms(2500); seg('size_small')
s.press(1); s.turn(A,1); s.release(1); s.run_ms(2500); seg('size_reset')
s.turn(Bk,-110); s.run_ms(300); seg('diff0')
s.press(1); s.turn(Bk,1); s.release(1)
s.turn(C,60); s.run_ms(300); seg('tail_long', 2500)
s.press(1); s.turn(C,1); s.release(1)
s.turn(D,-70); s.run_ms(300); seg('width0')
s.turn(D,140); s.run_ms(300); seg('width200')
s.press(1); s.turn(D,1); s.release(1)
s.turn(F,40); s.turn(G,6); s.run_ms(300); seg('rate_rand')
s.turn(H,15); s.run_ms(300); shot('p2_pre'); print('tempo',L(0x4020df10,1)); seg('pre_sync')
s.tap(12); s.run_ms(300); shot('p2_freeze'); seg('freeze',3000)
s.tap(12); s.run_ms(300); seg('unfreeze',2000)
