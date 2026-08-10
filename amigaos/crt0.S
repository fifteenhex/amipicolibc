/*
 * AmigaOS entry: d0 = cmdline len, a0 = cmdline; rts returns d0.
 */
    .text
    .globl  _start
_start:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    move.l  %a0,-(%sp)
    move.l  %d0,-(%sp)
    jsr     _amigaos_start
    addq.l  #8,%sp
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts
