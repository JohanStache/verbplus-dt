import sys,os
sys.path.insert(0,'/root/w/emu/src'); sys.path.insert(0,'/root/w')
from emu import portable
B=sys.argv[1]; paths=portable.open_paths(B); portable.apply_env(paths)
from emu import session as S
import scr
syx=[f for f in os.listdir(B) if f.endswith('.syx')][0]
snapd=os.path.join(B,'snapshots',os.listdir(os.path.join(B,'snapshots'))[0])
s=S.Session(snapd+'/gui.snap', os.path.join(B,syx), audio=False, ddr=134217728)
s.run_ms(300); s.press(1); s.tap(22); s.release(1); s.run_ms(300); s.tap(17); s.run_ms(300)
for c,n in (('A',40),('F',30),('H',9),('C',-20)): s.turn(S.encoder_number(c),n); s.run_ms(200)
s.run_ms(300); scr.render(s.screen_at(s.now_ms()-5),sys.argv[2],scale=3)
