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
