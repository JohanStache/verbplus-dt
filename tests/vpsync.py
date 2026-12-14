import sys,os,struct,json
sys.path.insert(0,'/root/w/emu/src'); sys.path.insert(0,'/root/w')
from emu import portable
B=sys.argv[1]; paths=portable.open_paths(B); portable.apply_env(paths)
from emu import session as S
m=json.load(open(sys.argv[2]))
syx=[f for f in os.listdir(B) if f.endswith('.syx')][0]
snapd=os.path.join(B,'snapshots',os.listdir(os.path.join(B,'snapshots'))[0])
s=S.Session(snapd+'/gui.snap', os.path.join(B,syx), audio=True, ddr=134217728)
uc=s.m.uc; A=S.encoder_number('A')
def st(n): s.run_ms(200); print('%-22s PRE setting %d  pre-delay %d'%(n,struct.unpack('>8i',bytes(uc.mem_read(int(m['S'],16),32)))[7] if False else 0, struct.unpack('>i',bytes(uc.mem_read(0x8000d1f8,4)))[0]), 'S7', struct.unpack('>i',bytes(uc.mem_read(int(m['S'],16)+28,4)))[0], flush=True)
s.run_ms(300); s.press(1); s.tap(22); s.release(1); st('page1')
s.press(1)
for i in range(10): s.turn(A,1,after_ms=40)
s.release(1); st('FUNC + 10 detents')
for i in range(2): s.turn(A,1,after_ms=40)
st('+2 detents')
for i in range(4): s.turn(A,1,after_ms=40)
st('+4 more')
s.press(1)
for i in range(10): s.turn(A,-1,after_ms=40)
s.release(1); st('FUNC - 10 detents (off)')
s.press(1); s.turn(A,1); s.release(1); st('FUNC + 1 (on again)')
