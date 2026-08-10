/*
 * AmigaOS process entry.  dos.library's RunCommand/CLI jumps at the
 * first byte of the first hunk with:
 *   d0 = command line length,  a0 = command line pointer
 * and a plain rts (d0 = return code) ends the process.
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
