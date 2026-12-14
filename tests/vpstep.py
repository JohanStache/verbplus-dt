import sys,struct,os,json,re
sys.path.insert(0,'/root/w/emu/src'); sys.path.insert(0,'/root/w')
from emu import portable
B=sys.argv[1]; m=json.load(open(sys.argv[2])); OUT=sys.argv[3]; os.makedirs(OUT,exist_ok=True)
paths=portable.open_paths(B); portable.apply_env(paths)
from emu import session as S
import scr
src=open('/root/w/vplus/vp.c').read(); blk=src[src.index('static const u8 PS[NP][7]'):]
rows=[(n,tuple(int(x) for x in v.split(','))) for n,v in re.findall(r"/\* (\w+)\s*\*/ \{([^}]*)\}",blk[:blk.index('};')+2])]
syx=[f for f in os.listdir(B) if f.endswith('.syx')][0]
snapd=os.path.join(B,'snapshots',os.listdir(os.path.join(B,'snapshots'))[0])
s=S.Session(snapd+'/gui.snap', os.path.join(B,syx), audio=True, ddr=134217728)
uc=s.m.uc
def name():
    v=struct.unpack('>8i',bytes(uc.mem_read(int(m['S'],16),32)))[:7]
    for n,r in rows:
        if all(v[i]==r[i] or (i==5 and v[4]==0 and r[4]==0) for i in range(7)): return n
    return 'USER'+str(v)
s.run_ms(300); s.press(1); s.tap(22); s.release(1); s.run_ms(300); s.tap(17); s.run_ms(300)
H=S.encoder_number('H'); seq=[]
for i in range(13): s.turn(H,3,after_ms=60); s.run_ms(400); seq.append(name())
print('up  ',seq); scr.render(s.screen_at(s.now_ms()-5),OUT+'/last.png',scale=3)
seq=[]
for i in range(5): s.turn(H,-3,after_ms=60); s.run_ms(400); seq.append(name())
print('down',seq)
s.turn(S.encoder_number('A'),2); s.run_ms(400); print('after A', name())
s.turn(H,3,after_ms=60); s.run_ms(400); print('H+1 from USER', name())
scr.render(s.screen_at(s.now_ms()-5),OUT+'/after.png',scale=3)
