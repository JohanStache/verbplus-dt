import sys,os,struct,json
sys.path.insert(0,'/root/w/emu/src'); sys.path.insert(0,'/root/w')
from emu import portable
B=sys.argv[1]; paths=portable.open_paths(B); portable.apply_env(paths)
from emu import session as S
import scr
m=json.load(open(sys.argv[3]))
syx=[f for f in os.listdir(B) if f.endswith('.syx')][0]
snapd=os.path.join(B,'snapshots',os.listdir(os.path.join(B,'snapshots'))[0])
s=S.Session(snapd+'/gui.snap', os.path.join(B,syx), audio=True, ddr=134217728)
uc=s.m.uc
def I(n,k=1): return struct.unpack('>%di'%k,bytes(uc.mem_read(int(m[n],16),4*k)))
A=S.encoder_number('A'); o=sys.argv[2]
def sh(n): s.run_ms(300); scr.render(s.screen_at(s.now_ms()-5),o+n+'.png',scale=3); print(n,'S',I('S',8),'p1vis',I('p1vis'),'p1a',I('p1a'),'tempo',I('vp_pre') and struct.unpack('>i',bytes(uc.mem_read(0x4020df10,4))),'pre d1f8',struct.unpack('>i',bytes(uc.mem_read(0x8000d1f8,4))),flush=True)
s.run_ms(300); s.press(1); s.tap(22); s.release(1); sh('1_stock')
s.press(1); s.turn(A,4); s.release(1); sh('2_sync')
s.turn(A,12); sh('3_up1')
for i in range(20): s.turn(A,3,after_ms=40)
sh('4_max')
for i in range(30): s.turn(A,-3,after_ms=40)
sh('5_min')
s.press(1); s.turn(A,-4); s.release(1); sh('6_off')
s.turn(A,8); sh('7_ms')
s.press(1); s.turn(A,4); s.release(1); sh('8_back')
s.tap(17); sh('9_p2')
s.tap(16); sh('10_p1')
s.tap(0x13); sh('11_other')
