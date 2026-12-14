/* VERB+: the Digitakt mk1's own reverb, opened up. GPL-2.0-or-later. JohanStache + Claude.

   The stock reverb (OS 1.54, 0x40073c00) is two banks of four delay lines in a feedback network (4x4 Householder
   mixing, a first-order shelf in each loop, one line a bank read through an 8-tap interpolator that a slow LFO
   moves), fed through eight all-pass diffusers. Its delay lines live in SDRAM and reach the CPU by DMA, which is
   why it is cheap. VERB+ changes what it is given, not how it runs: the same code, the same DMA, the same cost.

   Page 1 is the stock reverb page, unchanged. Page 2 (RIGHT, or FUNC+AMP again; LEFT, NO or FUNC+AMP go back):
     A SIZE   the eight lines' lengths, 0.35x .. 2.30x (the diffusers follow up to 1.24x, lines 4 and 8 up to
              1.17x), gliding to a new size
     B DIFF   the diffusers' strength, 0 .. 125 % of stock
     C TAIL   bank 2's decay against bank 1's, 0.25x .. 4x: a two-stage tail
     D WIDTH  0 (mono) .. 200 %
     E PUMP   the reverb's level dips on each beat of RATE and comes back over it, 0 (OFF) .. 100 %
     F RATE   1/16 1/8T 1/8 1/4T 1/4 1/2 1BAR, locked to the sequencer
     G LOFI   the wet's sample rate, 48 kHz (OFF) .. 1 kHz, held without a filter
     H TYPE   presets for A..G and page 1, smallest to largest: BOOTH AMBIENT ROOM PLATE DUSTY TAPE STOCK MONO DUB PUMP
              BLOOM ECHOES CRUSH HALL SWIRL TIDE CAVE CHURCH INF (infinity);
              each loads when H rests, inside a short dip of the reverb's level
              (USER when page 2 matches none). PRE sync is on page 1 (FUNC+turn PRE).
     YES      FREEZE: the tail holds and the input is shut out
   With everything at its default, the reverb is exactly the stock one.

   Settings are kept in the pattern, in spare bits of the track flags (bits 8, 11, 12, 13 of tracks 1-14; the
   firmware uses only bits 7, 9 and 10, and lpstub keeps the rest out of live-played trigs). */
#include "font.h"
#include "vp_tab.h"
typedef unsigned char u8; typedef unsigned short u16;
#define FB    (*(u8**)0x40610a44)
#define PATP  (*(u8**)0x4199ec38)
#define TEMPO (*(volatile int*)0x4020df10)                 /* BPM x 120 */

/* the stock reverb's working values (SRAM), as traced in OS 1.54 */
#define RV_LEN    ((volatile int*)0x8000d1f8)    /* [0] pre-delay, [1..8] the eight lines, in samples (read by the DMA set-up) */
#define RV_MOD1   (*(volatile int*)0x8000d1cc)   /* line 4's length before the LFO */
#define RV_MOD2   (*(volatile int*)0x8000d1d0)   /* line 8's length before the LFO */
#define RV_DIFLEN ((volatile int*)0x8000e210)    /* the eight diffusers' delays, in bytes */
#define RV_DIFG   ((volatile int*)0x8000e1d0)    /* the eight diffusers' base coefficients, Q31 (scaled by DECAY each block) */
#define RV_LFORATE (*(volatile int*)0x8000d0cc)  /* the LFO's rotation a block, Q31 */
#define RV_LFO    ((volatile int*)0x8000d0d0)    /* the LFO's two phases, Q31; [1] moves the lines */
#define STOCK_G   ((const int*)0x40190390)       /* the stock gain table: 128 DECAY rows x 8 lines, Q31 */

static const short L0[8]={2399,3359,4721,7004,2111,3109,4507,6704};       /* the lines (4 and 8 before the LFO) */
static const short D0[8]={53,73,113,163,251,367,491,809};                 /* the diffusers */
static int G0[8];                      /* the diffusers' base coefficients as the firmware set them (read at the start) */
#define STOCK_RATE 5846984            /* the stock LFO's rotation a block (0.65 Hz) */

/* ---------------- settings in the pattern ---------------- */
enum { S_SIZE, S_DIFF, S_TAIL, S_WIDTH, S_PUMP, S_PRATE, S_LOFI, S_PRE, S_N };
static const u8 SB[S_N]={7,7,7,7,7,7,7,4};                 /* bits per setting */
static const u8 SD[S_N]={71,102,64,64,0,4,127,0};          /* defaults: all stock */
static const char *SN[S_N]={"SIZE","DIFF","TAIL","WIDE","PUMP","RATE","LOFI","PRE"};
static const u8 SMAX[S_N]={127,127,127,127,127,6,127,11};
#define B_FRZ 53
static const u8 FB_BIT[4]={8,11,12,13};
static volatile u16* flg(int t){ u8*p=PATP; return p? (volatile u16*)(p+911*t+0x382) : 0; }
static int bit(int k){ volatile u16*f=flg(k>>2); return f? (*f>>FB_BIT[k&3])&1 : 0; }
static void sbit(int k,int v){ volatile u16*f=flg(k>>2); if(!f) return; int b=FB_BIT[k&3]; *f=(*f&~(1<<b))|((v&1)<<b); }
static int bits(int k,int n){ int v=0; for(int i=0;i<n;i++) v|=bit(k+i)<<i; return v; }
static void sbits(int k,int n,int v){ for(int i=0;i<n;i++) sbit(k+i,(v>>i)&1); }
static int sofs(int i){ int o=0; for(int k=0;k<i;k++) o+=SB[k]; return o; }
static int sget(int i){ int v=bits(sofs(i),SB[i])^SD[i]; return v>SMAX[i]? SMAX[i] : v; }
static void sset(int i,int v){ if(v<0) v=0; if(v>SMAX[i]) v=SMAX[i]; sbits(sofs(i),SB[i],v^SD[i]); }

/* ---------------- the audio ---------------- */
int GT[1024];                     /* the gain table the stock reverb reads instead of its own (sites) */
static int ldec=-1, ltl, lfrz, ldif=-1;
static int S[S_N], frz, curlen[8], curdif[8], ready, isdef, touched;
static unsigned lacc; static int hl_, hr_;
/* PUMP: the reverb's VOL follows a sidechain-like curve locked to the sequencer: down on each beat of RATE, back
   up over it. The firmware applies VOL itself, so the only cost here is the curve. Track 1's step reads place it
   in the bar (seq-events); between them, and when stopped, it runs on from the tempo. */
static volatile int pstep=-1;
static unsigned ppos; static int pg=4096;
static volatile int dipreq, dipbot;               /* the preset change's level dip (below) */
static int dipph, dipn, dg=4096;
static const unsigned PPER[7]={65536,87381,131072,174763,262144,524288,1048576};   /* the RATE, in 16ths (Q16) */
static const char *PRN[7]={"1/16","1/8T","1/8","1/4T","1/4","1/2","1BAR"};
void vp_gen(int track,int step,int first,unsigned*trig){ (void)trig; if(track==0&&first) pstep=step; }
static int exp2q(int e){ if(e<0) e=0; int s=e>>6; if(s>30) return 0; return ((int)EXP2F[e&63]<<16)>>s; }   /* 2^(-e/64), Q31 */
static int isqrt(unsigned v){ unsigned r=0, b=1u<<30; while(b>v) b>>=2; while(b){ if(v>=r+b){ v-=r+b; r=(r>>1)+b; } else r>>=1; b>>=2; } return r; }
/* 1/64 1/32T 1/32 1/16T 1/16 1/8T 1/16D 1/8 1/4T 1/8D 1/4, as 1/48ths of a beat */
static const u8 PREDIV[12]={0,3,4,6,8,12,16,18,24,32,36,48};

/* jsr from 0x40072034, just before the stock reverb runs. slot points at its settings (the firmware's smoothed
   copy: PRE 8.8 at +0, DECAY at +2). Returns the input buffer for the stock reverb. */
static void reload(void){                                        /* the settings, read from the 14 flag words at once */
  u8*p=PATP; unsigned lo=0, hi=0; if(!p) return;
  for(int t=0;t<14;t++){ unsigned f=*(volatile u16*)(p+911*t+0x382);
    unsigned n=((f>>8)&1)|(((f>>11)&1)<<1)|(((f>>12)&1)<<2)|(((f>>13)&1)<<3);
    if(t<8) lo|=n<<(t*4); else hi|=n<<((t-8)*4); }
  isdef=1; int o=0;
  for(int i=0;i<S_N;i++){ int v=0; for(int b=0;b<SB[i];b++,o++){ int x= o<32? (lo>>o)&1 : (hi>>(o-32))&1; v|=x<<b; }
    v^=SD[i]; if(v>SMAX[i]) v=SMAX[i]; S[i]=v; if(v!=SD[i] && !(i==S_PRATE&&!S[S_PUMP])) isdef=0; }   /* RATE counts only with PUMP on */
  frz= (hi>>(B_FRZ-32))&1; if(frz) isdef=0; }
int vp_pre(u8 **slot){
  static int cnt; int *in=(int*)0x8000ea70; u8 *par=*slot;
  if(!ready){ for(int i=0;i<1024;i++) GT[i]=STOCK_G[i]; for(int i=0;i<8;i++){ curlen[i]=L0[i]; curdif[i]=D0[i]; G0[i]=RV_DIFG[i]; } ready=1; }
  if(!(cnt++&7)) reload();
  int dec=par[2]&127;
  /* PUMP: scale the reverb's VOL (par +12, the smoothed copy the reverb is about to use) by the curve */
  { int t=TEMPO; if(t<2400) t=2400;
    int sp=pstep; if(sp>=0){ pstep=-1; ppos=(unsigned)(sp&63)<<16; }
    else { ppos+=((unsigned)t*3181u)>>17; ppos&=(64u<<16)-1; }      /* a block (32 frames) of a 16th, Q16 */
    if(S[S_PUMP]){ unsigned P=PPER[S[S_PRATE]], rem=ppos%P, x=(rem<<8)/(P>>8);   /* 0 .. 1 across the beat, Q16 */
      unsigned y=65536-(x>65536?65536:x), c=(y*(y>>4))>>16;             /* (1-x)^2, Q12 */
      int g=4096-(int)(((unsigned)(S[S_PUMP]*4096/127)*c)>>12);
      if(g<pg-1024) g=pg-1024;                                         /* the drop over ~3 ms: no click */
      pg=g; }
    else pg=4096;
    if(dipreq){ dipreq=0; dipph=1; }                                   /* a preset change: the level dip */
    if(dipph==1){ dg-=75; if(dg<=2600){ dg=2600; dipph=2; dipn=400; dipbot=1; } }
    else if(dipph==2){ if(--dipn<=0) dipph=3; }
    else if(dipph==3){ dg+=3; if(dg>=4096){ dg=4096; dipph=0; } }
    int gt=(pg*dg)>>12;
    if(gt!=4096){ unsigned v=((unsigned)par[12]<<8)|par[13]; v=(v*(unsigned)gt)>>12; par[12]=v>>8; par[13]=v&255; } }
  /* PRE synced: the stock reverb works its pre-delay out as 37 + PRE^2/65536 samples, so give it that PRE. The
     stock value is kept aside (and follows the firmware if it changes it) and given back when sync goes off. */
  { static int wrote=-1, saved; int cur=(par[0]<<8)|par[1];
    if(S[S_PRE]){ int t=TEMPO; if(t<2400) t=2400;
      if(cur!=wrote) saved=cur;
      int smp=((345600000/t)*PREDIV[S[S_PRE]])/48;              /* a beat is 345600000/t samples */
      if(smp>16384) smp=16384; if(smp<38) smp=38;
      int w=isqrt((unsigned)(smp-37)<<16); if(w>32767) w=32767;
      par[0]=w>>8; par[1]=w&255; wrote=w; }
    else if(wrote>=0){ if(cur==wrote){ par[0]=saved>>8; par[1]=saved&255; } wrote=-1; } }
  if(isdef){                                                     /* stock: once the lines have glided back, hand it all back */
    int home=1; for(int i=0;i<8;i++) if(curlen[i]!=L0[i]||curdif[i]!=D0[i]) home=0;
    if(home){
      for(int i=0;i<8;i++) GT[dec*8+i]=STOCK_G[dec*8+i];
      ldec=-1;
      if(touched){ for(int i=0;i<1024;i++) GT[i]=STOCK_G[i];
        for(int i=0;i<8;i++){ RV_DIFG[i]=G0[i]; RV_DIFLEN[i]=D0[i]*4; } ldec=-1; ldif=-1;
        touched=0; }
      return (int)in; } }
  touched=1;
  /* SIZE: the lines and the diffusers glide to their new lengths, so a change bends the tail's pitch, never clicks */
  int sz=SZ[S[S_SIZE]], dz= sz>5079? 5079 : sz;                  /* the diffusers stop at 1.24x (their rings are 1024) */
  int moved=0;
  for(int i=0;i<8;i++){
    int t=(L0[i]*sz)>>12, mx=(i==3||i==7)? 8150 : 16200;        /* lines 4 and 8 (the LFO's) top out at 8191: the firmware keeps them <<18 */
    if(t<96) t=96; if(t>mx) t=mx;
    int d=t-curlen[i], s=d>0? d : -d; s=s>>7; if(s<1) s=1; if(s>2) s=2;   /* at most 2 samples a block: a soft ~6 % pitch bend, not a scratch */ if(d>0){ curlen[i]+= d<s? d : s; moved=1; } else if(d<0){ curlen[i]-= -d<s? -d : s; moved=1; }
    int u=(D0[i]*dz)>>12; if(u<40) u=40; if(u>1016) u=1016;
    d=u-curdif[i]; if(d>0) curdif[i]++; else if(d<0) curdif[i]--; }
  for(int i=0;i<3;i++){ RV_LEN[1+i]=curlen[i]; RV_LEN[5+i]=curlen[4+i]; }
  RV_MOD1=curlen[3]; RV_MOD2=curlen[7];
  for(int i=0;i<8;i++) RV_DIFLEN[i]=curdif[i]*4;
  /* DIFF */
  if(S[S_DIFF]!=ldif){ ldif=S[S_DIFF]; int f=(S[S_DIFF]*5161)>>7;                                   /* 0 .. 1.26 in Q12; 102 = 1.0 */
    if(S[S_DIFF]==102) f=4096;
    for(int i=0;i<8;i++){ int g=(G0[i]>>16)*f;                   /* Q15 x Q12 */
      if(g>0x7ffffff) g=0x7ffffff;
      if(g<-0x7ffffff) g=-0x7ffffff;
      RV_DIFG[i]=g<<4; } }
  /* the gains for the lines as they are now: the stock reverb's own decay times, kept at any size, bank 2's
     scaled by TAIL. FREEZE: every gain 0.5, the network's own endless hold (as at DECAY 127) */
  if(moved||dec!=ldec||S[S_TAIL]!=ltl||frz!=lfrz){ int tl=TL[S[S_TAIL]];
    if(dec!=ldec&&ldec>=0) for(int i=0;i<8;i++) GT[ldec*8+i]=STOCK_G[ldec*8+i];   /* the row left behind goes back to stock */
    ldec=dec; ltl=S[S_TAIL]; lfrz=frz;
    for(int i=0;i<8;i++){
      int e= frz? 0 : ((LG[dec*8+i]*curlen[i])/L0[i])>>6;      /* -log2(2g) in 1/64 steps */
      if(i>=4&&!frz) e=(e<<12)/tl;
      GT[dec*8+i]=exp2q(e)>>1; } }
  if(frz) for(int i=0;i<64;i++) in[i]=0;
  return (int)in;
}
/* jsr from 0x40072052 (replaces move.l #160,%macsr), just after: WIDTH on the wet buffer, as mid and side */
static int sadd(int a,int b){ int r=(int)((unsigned)a+(unsigned)b); if(a>0&&b>0&&r<0) return 0x7fffffff; if(a<0&&b<0&&r>=0) return -0x7fffffff; return r; }
void vp_post(void){
  int *o=(int*)0x8000e770;
  /* LOFI: the wet held at a lower sample rate (no filter: the aliasing is the point) */
  if(S[S_LOFI]!=127){ unsigned inc=LOFIINC[S[S_LOFI]];
    for(int i=0;i<64;i+=2){ lacc+=inc; if(lacc>=65536){ lacc-=65536; hl_=o[i]; hr_=o[i+1]; } o[i]=hl_; o[i+1]=hr_; } }
  /* WIDTH, as mid and side */
  int w=S[S_WIDTH];
  if(w!=64){ int k=(w*8150)/127;                                 /* 0 .. 1.99, Q12 */
    for(int i=0;i<64;i+=2){ int m=(o[i]>>1)+(o[i+1]>>1), sd=(o[i]>>1)-(o[i+1]>>1);
      sd=(sd>>12)*k; o[i]=sadd(m,sd); o[i+1]=sadd(m,-sd); } }
}

/* ---------------- drawing ---------------- */
static u8 *fb=(u8*)1;
static void px(int x,int y){ if((unsigned)x<128&&(unsigned)y<64){ y=63-y; ((unsigned*)fb)[x*2+(y>>5)] |= 0x80000000u>>(y&31);} }
static void pxi(int x,int y){ if((unsigned)x<128&&(unsigned)y<64){ y=63-y; ((unsigned*)fb)[x*2+(y>>5)] ^= 0x80000000u>>(y&31);} }
static void hl(int x0,int x1,int y){ for(int x=x0;x<=x1;x++) px(x,y); }
static void vl(int x,int y0,int y1){ if(y0>y1){int t=y0;y0=y1;y1=t;} for(int y=y0;y<=y1;y++) px(x,y); }
static void rect(int x0,int y0,int x1,int y1){ hl(x0,x1,y0); hl(x0,x1,y1); vl(x0,y0,y1); vl(x1,y0,y1); }
static void inv(int x0,int y0,int x1,int y1){ for(int y=y0;y<=y1;y++) for(int x=x0;x<=x1;x++) pxi(x,y); }
static int fidx(char c){ for(int i=0;FCH[i];i++) if(FCH[i]==c) return i; return 0; }
static int t35(int x,int y,const char*s){ for(;*s;s++){ unsigned g=F35[fidx(*s)];
  for(int r=0;r<5;r++) for(int c=0;c<3;c++) if(g&(1<<(14-(r*3+c)))) px(x+c,y+r); x+=4; } return x; }
static int w35(const char*s){ int n=0; while(*s++) n++; return n*4-1; }
static void glyph(int x,int y,char ch){ const u8*g=&F57[fidx(ch)*5];
  for(int c=0;c<5;c++){ u8 col=g[c]; for(int r=0;r<7;r++) if(col&(1<<r)) px(x+c,y+r); } }
static int t57(int x,int y,const char*s){ for(;*s;s++){ glyph(x,y,*s); x+=6; } return x; }
static void num(char*b,int v){ if(v<0){*b++='-';v=-v;} if(v>=1000){*b++='0'+v/1000;v%=1000;*b++='0'+v/100;v%=100;*b++='0'+v/10;*b++='0'+v%10;}
  else if(v>=100){*b++='0'+v/100;v%=100;*b++='0'+v/10;*b++='0'+v%10;} else if(v>=10){*b++='0'+v/10;*b++='0'+v%10;} else *b++='0'+v; *b=0; }
static void cp(char*d,const char*s){ while((*d++=*s++)); }
static void fix2(char*m,int q){ /* q in 1/100: 1.23 */ m[0]='0'+q/100; m[1]='.'; m[2]='0'+(q/10)%10; m[3]='0'+q%10; m[4]=0; }
static void tab(int x,int y,const char*s){ int e=t35(x+2,y+1,s); inv(x,y,e-2,y+6); }

static void fmt(int i,int v,char*m,char*u){
  static const char *PD_[12]={"OFF","64","32T","32","16T","16","8T","16D","8","4T","8D","4"};
  m[0]=u[0]=0;
  switch(i){
  case S_SIZE:  fix2(m,(SZ[v]*100+2048)>>12); cp(u,"X"); break;
  case S_DIFF:  num(m,(v*126+63)/127); cp(u,"%"); if(v==102) cp(m,"100"); break;
  case S_TAIL:  fix2(m,(TL[v]*100+2048)>>12); cp(u,"X"); break;
  case S_WIDTH: num(m,(v*200+63)/127); if(v==64) cp(m,"100"); cp(u,"%"); break;
  case S_PUMP:  if(!v) cp(m,"OFF"); else { num(m,(v*100+63)/127); cp(u,"%"); } break;
  case S_PRATE: cp(m,PRN[v]); break;
  case S_LOFI:  { int h=LOFIHZ[v]; if(v==127) cp(m,"OFF"); else if(h>=10000){ num(m,h/1000); cp(u,"K"); }
                  else { m[0]='0'+h/1000; m[1]='.'; m[2]='0'+(h/100)%10; m[3]=0; cp(u,"K"); } } break;
  case S_PRE:   if(!v) cp(m,"OFF"); else cp(m,PD_[v]); break;
  }
}

static int pg2=0, onp=0;

/* ---------------- presets (H): page 2 (SIZE..LOFI) and page 1 in one turn ----------------
   Page 1 (DECAY, filters, PRE) is left as it is. H shows the preset whose values page 2 holds now, or USER. */
#define NP 19
static const char *PN[NP]={"BOOTH","AMBIENT","ROOM","PLATE","DUSTY","TAPE","STOCK","MONO","DUB","PUMP","BLOOM","ECHOES","CRUSH","HALL","SWIRL","TIDE","CAVE","CHURCH","INF"};   /* smallest to largest */
#define P_STOCK 6
#define P_DUB 8
static const u8 PS[NP][7]={
  /*          SIZE DIFF TAIL WIDE PUMP RATE LOFI */
  /* BOOTH  */ {   0, 127,   0,  32,   0,   4, 127 },   /* 0.35x, dense, short second stage, narrow */
  /* AMBIENT*/ {  12,  40,  32, 127,   0,   4, 127 },   /* 0.42x, little diffusion, very wide: space without a tail */
  /* ROOM   */ {  24, 127,  32,  64,   0,   4, 127 },   /* 0.5x, dense, bank 2 shorter: a small lively room */
  /* PLATE  */ {  47, 127,  64,  95,   0,   4, 127 },   /* 0.7x, dense from the start, wide */
  /* DUSTY  */ {  47, 102,  64,  64,   0,   4,  82 },   /* plate-ish at 12 kHz */
  /* TAPE   */ {  60, 102,  64,  48,   0,   4,  68 },   /* 0.85x at 8 kHz, a little narrow: an old tape or spring unit */
  /* STOCK  */ {  71, 102,  64,  64,   0,   4, 127 },
  /* MONO   */ {  71, 102,  64,   0,   0,   4, 127 },
  /* DUB    */ {  77,  90,  64,  64,  38,   4, 127 },   /* 1.1x, a little PUMP; switches PRE to sync at 1/8D */
  /* PUMP   */ {  86, 102,  64,  64,  89,   4, 127 },   /* 1.25x, pumps 70 % on the quarters */
  /* BLOOM  */ {  86, 102, 127,  64,   0,   4, 127 },   /* 1.25x, a quick bloom with a 4x halo behind it */
  /* ECHOES */ {  98,   0,  64,  95,   0,   4, 127 },   /* 1.5x, no diffusion: the tail's echoes one by one */
  /* CRUSH  */ {  98, 102,  64,  32,   0,   4,  45 },   /* hall at 4 kHz, narrow */
  /* HALL   */ {  98,  82,  64,  95,   0,   4, 127 },   /* 1.5x, a little less diffuse: you hear the first bounces */
  /* SWIRL  */ {  98, 102, 127, 110,  76,   5, 127 },   /* 1.5x, a 4x halo breathing on the half notes */
  /* TIDE   */ {  98, 102,  95,  95, 114,   5, 127 },   /* pumps 90 % on the half notes: a slow tide */
  /* CAVE   */ { 118,   0,  95,  95,   0,   4, 127 },   /* 2x, no diffusion: slapping echoes in a huge dark space */
  /* CHURCH */ { 127, 102, 114, 127,   0,   4, 127 },   /* 2.3x, bank 2 rings 3x longer, widest */
  /* INF    */ { 127, 102, 127, 127,   0,   4, 127 }   /* all the way, DECAY 126 (~46 s); YES freezes it for real */ };
/* page 1 for each preset: PRE, DECAY, shelf FREQ, shelf GAIN (64 = flat), HPF, LPF. STOCK and MONO put back the
   reverb page as the test project had it (PRE 8, DEC 88, GAIN 32, HPF 52.5, LPF 96). VOL and the routing are never touched. */
static const u16 P1[NP][6]={
  /*            PRE     DEC     FREQ    GAIN    HPF     LPF   (knob value x 256) */
  /* BOOTH  */ { 0x0800, 0x0c00, 0x5100, 0x3800, 0x1e00, 0x6400 },
  /* AMBIENT*/ { 0x0400, 0x0600, 0x5100, 0x3800, 0x1e00, 0x6e00 },
  /* ROOM   */ { 0x1000, 0x1e00, 0x5100, 0x3000, 0x1400, 0x6e00 },
  /* PLATE  */ { 0x0800, 0x3900, 0x5100, 0x4000, 0x1900, 0x7800 },
  /* DUSTY  */ { 0x1000, 0x3900, 0x5100, 0x2000, 0x2300, 0x5000 },
  /* TAPE   */ { 0x1000, 0x3200, 0x5100, 0x2000, 0x2300, 0x4b00 },
  /* STOCK  */ { 0x0800, 0x5800, 0x51df, 0x2000, 0x3482, 0x6000 },
  /* MONO   */ { 0x0800, 0x5800, 0x51df, 0x2000, 0x3482, 0x6000 },
  /* DUB    */ { 0x1800, 0x4600, 0x5100, 0x1800, 0x2800, 0x4600 },
  /* PUMP   */ { 0x1800, 0x4900, 0x5100, 0x2800, 0x1e00, 0x6400 },
  /* BLOOM  */ { 0x2000, 0x5a00, 0x5100, 0x2800, 0x1900, 0x6400 },
  /* ECHOES */ { 0x1800, 0x4200, 0x5100, 0x3000, 0x1e00, 0x6900 },
  /* CRUSH  */ { 0x1800, 0x4900, 0x5100, 0x2000, 0x2800, 0x4600 },
  /* HALL   */ { 0x2800, 0x5000, 0x5100, 0x2800, 0x1400, 0x6400 },
  /* SWIRL  */ { 0x1800, 0x6000, 0x5100, 0x2000, 0x1900, 0x5f00 },
  /* TIDE   */ { 0x0800, 0x5a00, 0x5100, 0x2800, 0x1e00, 0x6400 },
  /* CAVE   */ { 0x3000, 0x6800, 0x5100, 0x1800, 0x1400, 0x5000 },
  /* CHURCH */ { 0x3800, 0x6400, 0x5100, 0x2000, 0x0f00, 0x5a00 },
  /* INF    */ { 0x2000, 0x7e00, 0x5100, 0x1800, 0x1900, 0x5500 } };
#define KITP (*(u8**)0x800019ac)                 /* the active kit; its FX block is at +0x530, the reverb at +50 */
#define FX_APPLY ((void(*)(void*))0x40076c9e)     /* what the firmware calls after an FX edit */
static void loadp1(int p){ u8*k=KITP; if(!k) return; u8*fx=k+0x530; u16*r=(u16*)(fx+50);
  for(int i=0;i<6;i++) r[i]=P1[p][i];
  FX_APPLY(fx); }
static int curp(void){ int v[7]; for(int i=0;i<7;i++) v[i]=sget(i);
  for(int p=0;p<NP;p++){ int ok=1;
    for(int i=0;i<7;i++){ if(i==S_PRATE&&!v[S_PUMP]&&!PS[p][S_PUMP]) continue;   /* RATE counts only with PUMP on */
      if(v[i]!=PS[p][i]){ ok=0; break; } }
    if(ok) return p; }
  return -1; }
static int psync;                                /* DUB switched PRE to sync (and the next preset switches it back) */
static void loadp(int p){ for(int i=0;i<7;i++) sset(i,PS[p][i]); loadp1(p);
  if(p==P_DUB){ if(!sget(S_PRE)){ sset(S_PRE,10); psync=1; } }   /* 1/8D */
  else if(psync){ sset(S_PRE,0); psync=0; } }
static int plast=P_STOCK, pacc;
/* A preset loads once H has rested (the name shows at once), inside a short dip of the reverb's level: down ~8 dB
   in ~15 ms, the new values set at the bottom, held 0.27 s, back up over ~0.3 s. The lines then glide on, masked. */
static int ppend=-1, prest, papply=-1;
#define PREST 12
static void draw2(void){
  char m[10],u[4];
  for(int i=0;i<1024;i++) fb[i]=0;
  t35(2,2,"REVERB 2/2");
  if(bit(B_FRZ)) t35(56,2,"FREEZE");
  t35(126-w35("YES FRZ"),2,"YES FRZ");
  inv(0,0,127,8);
  for(int i=0;i<S_N;i++){ int x0=(i&3)*32, y0= i<4? 10 : 37, v=sget(i);
    rect(x0,y0,x0+31,y0+26); char k[2]={(char)('A'+i),0}; tab(x0+2,y0+2,k);
    if(i==S_PRE){ int p= ppend>=0? ppend : papply>=0? papply : curp(); const char*n= p<0? "USER" : PN[p]; t35(x0+11,y0+3,"TYPE");
      if(w35(n)<=16) t57(x0+3,y0+11,n); else t35(x0+16-(w35(n)+1)/2,y0+13,n);
      hl(x0+3,x0+28,y0+22); if(p>=0){ int xp=x0+3+p*24/(NP-1); for(int y=y0+20;y<=y0+24;y++) hl(xp,xp+1,y); }
      continue; }
    t35(x0+11,y0+3,SN[i]);
    fmt(i,v,m,u); int xs=x0+3; if(i==S_PRE&&v){ xs=t35(xs,y0+13,"1/")+1; }
    int e=t57(xs,y0+11,m); if(u[0] && e+1+w35(u)<=x0+29) t35(e+1,y0+13,u);
    hl(x0+3,x0+28,y0+22); int xp=x0+3+v*24/(SMAX[i]? SMAX[i] : 1); for(int y=y0+20;y<=y0+24;y++) hl(xp,xp+1,y); }
  if(bit(B_FRZ)) inv(54,1,80,7);
}


/* ---------------- page 1: PRE synced to the tempo, on the stock PRE knob ----------------
   FUNC+turn PRE switches between the stock milliseconds and the tempo, once a FUNC press; synced, two detents
   step the note values and
   the PRE dial shows the note. The stock PRE value is left as it was, so switching back gives it again. */
static const unsigned short P1SIG[30]={0x1db,0x1db,0x127,0x1ff,0x18f,0x157,0x157,0x14f,0x1ff,0x1c7,0x1bf,0x17f,0x1bf,0x1c7,0x1ff,
  0x18f,0x157,0x157,0x14f,0x1ff,0x107,0x1ef,0x1f7,0x1e7,0x1ff,0x103,0x16f,0x16f,0x19f,0x1ff};   /* "Reverb" in the title bar */
static int p1vis, p1dirty, lastpre=5, p1f, p1a, p1latch;
static int onrev(void){ unsigned*w=(unsigned*)fb; int t=1;
  for(int i=0;i<30;i++) if((w[(20+i)*2+1]&0x1ff)!=P1SIG[i]){ t=0; break; }
  if(t) return 1;                                                /* or, with a pop-up over the title: the FREQ/GAIN box */
  if((w[72*2+1]&0x3fffe000)!=0x1fffc000 || (w[123*2+1]&0x3fffe000)!=0x1fffc000) return 0;
  for(int x=73;x<123;x++) if((w[x*2+1]&0x20002000)!=0x20002000) return 0;
  return 1; }
static void pxc(int x,int y){ if((unsigned)x<128&&(unsigned)y<64){ y=63-y; ((unsigned*)fb)[x*2+(y>>5)] &= ~(0x80000000u>>(y&31)); } }
static void line(int x0,int y0,int x1,int y1){ int dx=x1-x0, dy=y1-y0, ax=dx<0?-dx:dx, ay=dy<0?-dy:dy, n=ax>ay?ax:ay;
  if(!n){ px(x0,y0); return; } for(int i=0;i<=n;i++){ int ex=dx*i, ey=dy*i;
    px(x0+(ex>=0? (ex+n/2)/n : -((-ex+n/2)/n)), y0+(ey>=0? (ey+n/2)/n : -((-ey+n/2)/n))); } }
static void draw1(void){
  int v=sget(S_PRE); static const char *PD1[12]={"","1/64","1/32T","1/32","1/16T","1/16","1/8T","1/16D","1/8","1/4T","1/8D","1/4"};
  for(int y=12;y<=37;y++) for(int x=21;x<=46;x++) pxc(x,y);
  for(int a=0;a<256;a+=4){ int sx=(SINT[a]*8+16384)>>15, sy=(SINT[(a+64)&255]*8+16384)>>15; px(33+sx,21-sy); }   /* the dial */
  int a=(-96+(v-1)*192/10)&255;                                  /* 1/64 at 7:30 .. 1/4 at 4:30, like the stock dials */
  int nx=(SINT[a]*6+16384)>>15, ny=(SINT[(a+64)&255]*6+16384)>>15; line(33,21,33+nx,21-ny);
  const char*t=PD1[v]; t35(34-(w35(t)+1)/2,32,t);
  hl(29,37,10); }                                                /* a bar over the dial: synced */

/* ---------------- the UI events (elekloader core) ---------------- */
static int eacc[9], func_dn;
int vp_key(void*brain,void*ev){ (void)brain;
  int code=*(int*)((char*)ev+12), act=*(int*)((char*)ev+16);
  if(code==1){ func_dn=act&1; if(!func_dn){ p1latch=0; p1f=0; } return 0; }
  if(act==3){
    if(code==0x16){ if(onp&&!pg2){ pg2=1; return 1; } if(pg2){ pg2=0; return 1; } onp=1; pg2=0; return 0; }
    onp=0; pg2=0; return 0; }
  if(act!=1) return pg2&&(code==12||code==13||code==16||code==17);
  if(code>=0x13&&code<=0x17){ onp=0; pg2=0; return 0; }
  if(pg2){
    if(code==16||code==13){ pg2=0; return 1; }
    if(code==12){ sbit(B_FRZ,!bit(B_FRZ)); return 1; }        /* YES: FREEZE */
    if(code==17) return 1;
    return 0; }
  if(onp&&code==17){ pg2=1; return 1; }
  return 0;
}
/* a detent is 4; a fast turn goes further; FUNC+turn puts a setting back to stock */
int vp_enc(void*brain,void*ev){ (void)brain; int k=*(int*)((char*)ev+12), d=*(int*)((char*)ev+16);
  if(!pg2&&p1vis&&k==1){                                           /* page 1's PRE knob */
    int v=sget(S_PRE);
    if(func_dn){ if(p1latch) return 1;                             /* one switch a FUNC press */
      p1f+=d; if(p1f>=4||p1f<=-4){ p1f=0; p1latch=1;
        if(v){ lastpre=v; sset(S_PRE,0); } else sset(S_PRE,lastpre); p1dirty=1; } return 1; }
    p1f=0;
    if(!v) return 0;                                               /* milliseconds: the stock knob */
    p1a+=d; int n=p1a/8; p1a-=n*8;                               /* two detents a step */
    if(n){ v+=n; if(v<1) v=1; if(v>11) v=11; sset(S_PRE,v); lastpre=v; p1dirty=1; }
    return 1; }
  if(!pg2||k<1||k>8) return 0;
  int i=k-1;
  if(i==S_PRE){                                                   /* H: the presets, three detents a step */
    if(func_dn){ pacc=0; ppend=P_STOCK; prest=1; return 1; }
    pacc+=d; int n=pacc/12; pacc-=n*12; if(!n) return 1;
    int p= ppend>=0? ppend : curp(); if(p<0) p= n>0? plast-1 : plast+1;   /* from USER: the next step lands on the last preset */
    p+=n; if(p<0) p=0; if(p>NP-1) p=NP-1; ppend=p; prest=PREST; return 1; }
  if(func_dn){ eacc[k]=0; sset(i,SD[i]); return 1; }           /* FUNC+turn: back to stock at once */
  eacc[k]+=d; int n=eacc[k]/4; if(!n) return 1; eacc[k]-=n*4;
  if(SMAX[i]==127){ int a= d<0? -d : d; if(a>=24) n*=4; else if(a>=12) n*=2; }
  else { eacc[k]+=n*4; n=eacc[k]/12; eacc[k]-=n*12; if(!n) return 1; }     /* the short lists: three detents a step */
  sset(i,sget(i)+n);
  return 1;
}
static int prev;
void vp_tick(void*ctrl){ if(pg2||prev||p1dirty) ((u8*)ctrl)[0x20]=1; prev=pg2; p1dirty=0;
  if(ppend>=0 && --prest<=0){ papply=ppend; plast=ppend; ppend=-1; dipreq=1; }    /* H rested: dip, then load */
  if(dipbot){ dipbot=0; if(papply>=0){ loadp(papply); papply=-1; } } }
void vp_draw(void*bmp,void*ctrl){ (void)bmp; (void)ctrl; fb=FB; if(!fb) return;
  if(pg2){ p1vis=0; draw2(); return; }
  p1vis=onp&&onrev(); if(p1vis&&sget(S_PRE)) draw1(); }   /* opened with FUNC+AMP and still showing */
