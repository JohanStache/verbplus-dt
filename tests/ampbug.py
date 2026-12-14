import sys,os,struct,json
sys.path.insert(0,'/root/w/emu/src'); sys.path.insert(0,'/root/w')
from emu import portable
B=sys.argv[1]; m=json.load(open(sys.argv[2])); OUT=sys.argv[3]; os.makedirs(OUT,exist_ok=True)
paths=portable.open_paths(B); portable.apply_env(paths)
from emu import session as S
import scr
syx=[f for f in os.listdir(B) if f.endswith('.syx')][0]
snapd=os.path.join(B,'snapshots',os.listdir(os.path.join(B,'snapshots'))[0])
s=S.Session(snapd+'/gui.snap', os.path.join(B,syx), audio=True, ddr=134217728)
uc=s.m.uc
def p1vis(): return struct.unpack('>i',bytes(uc.mem_read(int(m['p1vis'],16),4)))[0]
def shot(n):
    s.run_ms(250); scr.render(s.screen_at(s.now_ms()-5),f'{OUT}/{n}.png',scale=3)
    open(f'{OUT}/{n}.bin','wb').write(bytes(s.screen_at(s.now_ms()-5))); print(n,'p1vis',p1vis(),flush=True)
s.run_ms(300); s.press(1); s.tap(22); s.release(1); s.run_ms(300)
s.press(1); s.turn(S.encoder_number('A'),1); s.release(1); shot('rev_sync')
s.tap(22); shot('amp')
for k in 'EFGH':
    s.turn(S.encoder_number(k),2); shot('amp_'+k)
s.press(1); s.tap(22); s.release(1); shot('rev_again')
s.tap(17); s.run_ms(200); s.tap(16); shot('rev_from_p2')
s.tap(0x13); shot('src_page')
