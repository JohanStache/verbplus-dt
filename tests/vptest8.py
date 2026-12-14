import sys,os,struct,json,re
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
uc=s.m.uc; R=lambda a,n: bytes(uc.mem_read(a,n))
Sv=lambda: struct.unpack('>8i',R(int(m['S'],16),32))
def name():
    v=Sv()[:7]
    for n,r in rows:
        if all(v[i]==r[i] or (i==5 and v[4]==0 and r[4]==0) for i in range(7)): return n
    return 'USER'
def kitdec():
    k=struct.unpack('>I',R(0x800019ac,4))[0]; return R(k+0x530+52,2)[0]
s.run_ms(300); s.press(1); s.tap(22); s.release(1); s.run_ms(300); s.tap(17); s.run_ms(300)
H=S.encoder_number('H')
for i in range(6): s.turn(H,-3,after_ms=40)
s.run_ms(900); seq=[(name(),Sv()[7],kitdec())]
for i in range(18):
    s.turn(H,3,after_ms=40); s.run_ms(900); seq.append((name(),Sv()[7],kitdec()))
    if seq[-1][0] in ('AMBIENT','DUB','INF','CAVE'): scr.render(s.screen_at(s.now_ms()-5),f'{OUT}/{seq[-1][0]}.png',scale=3)
print(' '.join('%s(pre%d,dec%d)'%x for x in seq))
