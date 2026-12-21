| VERB+: the stock reverb's input and output sites, and the live-play flag mask. GPL-2.0-or-later.
        .text
| jsr from 0x40072034 (replaces pea 0x8000ea70, the reverb's input): vp_pre gets a pointer to the settings
| pointer pushed just before, sets the reverb up, and returns the input to push.
        .globl  vp_rvpre
vp_rvpre:
        move.l  %sp@+,%a0
        move.l  %a0,RVRET
        pea     %sp@
        jsr     vp_pre
        addq.l  #4,%sp
        move.l  %d0,%sp@-
        move.l  RVRET,%a0
        jmp     %a0@
        .data
        .align  4
RVRET:  .long   0

        .text
| jsr from 0x40072052 (replaces move.l #160,%macsr), after the reverb and its DMA set-up: WIDTH
        .globl  vp_rvpost
vp_rvpost:
        lea     %sp@(-16),%sp
        movem.l %d0-%d1/%a0-%a1,%sp@
        jsr     vp_post
        movem.l %sp@,%d0-%d1/%a0-%a1
        lea     %sp@(16),%sp
        move.l  #160,%macsr
        rts

| live-play trig: pass only the firmware's own track-flag bits (7, 9, 10) into the note flags, so the settings
| kept in bits 8 and 11-13 never become trig flags
        .globl  lpstub
lpstub: moveal  %d1,%a5
        move.l  %d0,%sp@-
        move.w  %a0@(898),%d0
        andi.l  #0x0680,%d0
        movea.w %d0,%a4
        move.l  %sp@+,%d0
        rts

| WIDTH as mid and side over the 32 stereo pairs of the wet (0.27), the same arithmetic as the C it replaces, sample
| for sample: void wd_run(int *o, int k): m = (L>>1)+(R>>1), s = ((L>>1)-(R>>1) >> 12) * k (Q12);
| L = m + s, R = m - s, each saturated to +-0x7fffffff.
        .macro  WSAT r
        bvc.s   9f
        tst.l   \r
        bmi.s   8f
        move.l  #0x80000001,\r
        bra.s   9f
8:      move.l  #0x7fffffff,\r
9:
        .endm
        .text
        .globl  wd_run
wd_run:
        lea     %sp@(-12),%sp
        movem.l %d2-%d3/%a2,%sp@
        movea.l %sp@(16),%a0
        move.l  %sp@(20),%d3
        lea     %a0@(256),%a2
1:      move.l  %a0@,%d0
        asr.l   #1,%d0
        move.l  %a0@(4),%d1
        asr.l   #1,%d1
        move.l  %d0,%d2
        add.l   %d1,%d2
        sub.l   %d1,%d0
        asr.l   #8,%d0
        asr.l   #4,%d0
        muls.l  %d3,%d0
        move.l  %d2,%d1
        add.l   %d0,%d1
        WSAT    %d1
        move.l  %d1,%a0@+
        sub.l   %d0,%d2
        WSAT    %d2
        move.l  %d2,%a0@+
        cmpa.l  %a2,%a0
        blt.s   1b
        movem.l %sp@,%d2-%d3/%a2
        lea     %sp@(12),%sp
        rts
