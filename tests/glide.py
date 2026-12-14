import sys,os,struct,json
sys.path.insert(0,'/root/w/emu/src')
from emu import portable
B=sys.argv[1]; paths=portable.open_paths(B); portable.apply_env(paths)
from emu import session as S
syx=[f for f in os.listdir(B) if f.endswith('.syx')][0]
snapd=os.path.join(B,'snapshots',os.listdir(os.path.join(B,'snapshots'))[0])
s=S.Session(snapd+'/gui.snap', os.path.join(B,syx), audio=True, ddr=134217728)
uc=s.m.uc
L=lambda: struct.unpack('>9i',bytes(uc.mem_read(0x8000d1f8,36)))
s.run_ms(300); s.press(1); s.tap(22); s.release(1); s.run_ms(300); s.tap(17); s.run_ms(300)
print('start',L())
for i in range(5): s.turn(S.encoder_number('H'),3,after_ms=30)
prev=L(); t0=s.now_ms(); mx=0; done=None
for k in range(600):
    s.run_ms(10); cur=L(); d=max(abs(cur[i]-prev[i]) for i in (1,2,3,5,6,7)); mx=max(mx,d); 
    if cur==prev and done is None and k>5: done=s.now_ms()-t0
    if cur!=prev: done=None
    prev=cur
print('end',L(),'max change per 10 ms (15 blocks):',mx,'-> per block ~%.1f'%(mx/15),'settled after ms',done)
