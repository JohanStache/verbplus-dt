import sys,struct,os,json
sys.path.insert(0,'/root/w/emu/src')
from emu import portable
B=sys.argv[1]; m=json.load(open(sys.argv[2]))
paths=portable.open_paths(B); portable.apply_env(paths)
from emu import session as S
from unicorn import UC_HOOK_CODE
from unicorn.m68k_const import UC_M68K_REG_A7
syx=[f for f in os.listdir(B) if f.endswith('.syx')][0]
snapd=os.path.join(B,'snapshots',os.listdir(os.path.join(B,'snapshots'))[0])
s=S.Session(snapd+'/gui.snap', os.path.join(B,syx), audio=True, ddr=134217728)
uc=s.m.uc; G=int(m['vp_gen'],16); log=[]
def h(u,a,sz,d):
    sp=u.reg_read(UC_M68K_REG_A7); t,st,f=struct.unpack('>3i',bytes(u.mem_read(sp+4,12)))
    if t==0 and f: log.append((s.now_ms(),st))
uc.hook_add(UC_HOOK_CODE,h,begin=G,end=G)
s.run_ms(300); s.tap(10); s.run_ms(1500); s.tap(11)
print(len(log),[(int(a),b) for a,b in log[:12]])
