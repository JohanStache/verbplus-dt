import sys,os,struct,json
sys.path.insert(0,'/root/w/emu/src'); sys.path.insert(0,'/root/w')
from emu import portable
B=sys.argv[1]; paths=portable.open_paths(B); portable.apply_env(paths)
from emu import session as S
import scr
m=json.load(open(sys.argv[2])); OUT=sys.argv[3]; os.makedirs(OUT,exist_ok=True)
syx=[f for f in os.listdir(B) if f.endswith('.syx')][0]
snapd=os.path.join(B,'snapshots',os.listdir(os.path.join(B,'snapshots'))[0])
s=S.Session(snapd+'/gui.snap', os.path.join(B,syx), audio=True, ddr=134217728)
uc=s.m.uc; R=lambda a,n: bytes(uc.mem_read(a,n))
def st(n):
    k=struct.unpack('>I',R(0x800019ac,4))[0]
    print('%-8s kit %s  par %s  pre-delay %d  S %s'%(n,R(k+0x530+50,16).hex(),R(0x80002af4,16).hex(),struct.unpack('>i',R(0x8000d1f8,4))[0],struct.unpack('>8i',R(int(m['S'],16),32))),flush=True)
def shot(n): scr.render(s.screen_at(s.now_ms()-5),os.path.join(OUT,n+'.png'),scale=3)
s.run_ms(300); s.press(1); s.tap(22); s.release(1); s.run_ms(300); st('start'); shot('p1_start')
s.tap(17); s.run_ms(300)
H=S.encoder_number('H')
for i in range(4): s.turn(H,3,after_ms=60)
s.run_ms(800); st('HALL')
s.tap(16); s.run_ms(400); shot('p1_hall')
s.tap(17); s.run_ms(200)
s.turn(H,3,after_ms=60); s.run_ms(800); st('CHURCH')
s.tap(16); s.run_ms(400); shot('p1_church')
s.tap(17); s.run_ms(200)
for i in range(7): s.turn(H,3,after_ms=60)
s.run_ms(800); st('MONO')
s.press(1); s.turn(H,1); s.release(1); s.run_ms(800); st('FUNC+H')
