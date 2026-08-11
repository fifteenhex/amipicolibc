/*
 * The mechanism that hands the whole machine to a loaded image: stop
 * AmigaOS interrupts, optionally relocate the staged image to its run
 * address, tear down the MMU and caches so the image runs with logical
 * == physical addresses, and jump to it on its own stack.  The image
 * then owns the machine outright (an OS kernel is one such image, but so
 * is any standalone program that takes over the hardware).  As in
 * amigaos.c every library call is a register-constrained inline-asm jsr
 * through an LVO, so no vendor headers or amiga.lib are involved.
 */
#include "amigaos.h"

/* exec.library */
#define LVO_SuperState    (-150)

/* exec CacheControl bits (CACRF_*) */
#define CACRF_EnableI      0x0001
#define CACRF_EnableD      0x0100

/* AllocMem flags for the chip-RAM trampoline scratch */
#define MEMF_CHIP          0x0002
#define MEMF_PUBLIC        0x0001

static unsigned long SuperState(void)
{
    register void *base __asm__("a6") = amigaos_execbase();
    register unsigned long ret __asm__("d0");

    __asm__ volatile("jsr %c1(%%a6)"
                     : "=r"(ret)
                     : "i"(LVO_SuperState), "r"(base)
                     : "d1", "a0", "a1", "cc", "memory");
    return ret;
}

/*
 * The takeover.  SuperState() leaves us in supervisor mode (returning
 * normally, so the C frame is intact); from there we mask every
 * interrupt, drop the image's stack in, and jump.  The image is entered
 * like a CPU reset: supervisor, all interrupts masked, and it sets up
 * its own stack (the SP we pass only has to point at valid RAM).
 * Caches/MMU are left as AmigaOS had them (caches flushed by the caller
 * via CacheClearU; stock Kickstart runs the 68030 with its MMU disabled,
 * which is the logical==physical environment such an image expects).
 */
void amigaos_takeover(void *entry, void *stacktop)
{
    (void)SuperState();
    {
        register void *e __asm__("a0") = entry;
        register void *s __asm__("a1") = stacktop;

        __asm__ volatile("move.w #0x2700,%%sr\n\t"
                         "move.l %1,%%sp\n\t"
                         "jmp (%0)"
                         :
                         : "a"(e), "a"(s)
                         : "memory");
    }
    __builtin_unreachable();
}

/*
 * The relocating takeover.  This position-independent blob is copied to
 * chip RAM and entered in supervisor mode with:
 *   a0 = src, a1 = dst, d0 = length in bytes (a multiple of 4),
 *   a2 = image entry, d1 = image SP, d2 = disable-68040-MMU flag.
 * It copies [src,src+len) to [dst,dst+len) -- low-to-high when dst is
 * below src, high-to-low otherwise, so an overlapping down-copy never
 * clobbers source bytes it has yet to read -- then masks interrupts,
 * loads SP and jumps to entry.  It touches no memory but the two
 * buffers and no stack, so the copy overwriting AmigaOS (ExecBase, the
 * supervisor stack) underneath it is harmless.  Caches are already off.
 *
 * When d2 is non-zero (a 68040/68060 machine) it first
 * zeroes VBR and turns off paging and all transparent translation, so
 * the image is entered with vectors at 0 and logical == physical
 * addresses exactly as a CPU reset would leave them.  Stock Kickstart
 * leaves the 68030 MMU disabled and vectors where the image can cope,
 * but on the '040 SetPatch's 68040.library sets up TTRs/root pointer for
 * cache control and moves VBR; left in place, an image that re-enables
 * the MMU under its own tables hangs once it does so.
 * The copy loop leaves d0 == 0, so it is the zero source for the movec
 * writes (encoded as .word, since the glue is assembled for the 68000).
 */
extern const unsigned char amigaos_trampoline[];
extern const unsigned char amigaos_trampoline_end[];
__asm__(
"       .text\n"
"       .align  2\n"
"       .globl  amigaos_trampoline\n"
"amigaos_trampoline:\n"
"       cmp.l   %a0,%a1\n"              /* a1 - a0 */
"       bhi     2f\n"                   /* dst > src: copy high-to-low */
"1:     move.l  (%a0)+,(%a1)+\n"        /* dst < src: copy low-to-high */
"       subq.l  #4,%d0\n"
"       bne     1b\n"
"       bra     4f\n"
"2:     add.l   %d0,%a0\n"              /* point one past the ends */
"       add.l   %d0,%a1\n"
"3:     move.l  -(%a0),-(%a1)\n"
"       subq.l  #4,%d0\n"
"       bne     3b\n"
"4:     tst.l   %d2\n"                  /* d2 != 0: 68040/060 CPU teardown */
"       beq     5f\n"                   /* d0 is 0 here: the movec source */
"       .word   0xf4f8\n"               /* cpusha bc: push the copyback data */
"                          \n"          /* cache to RAM + invalidate both, so */
"                          \n"          /* the just-copied image is coherent */
"       .word   0x4e7b,0x0002\n"        /* movec %d0,%cacr  (caches off) */
"       .word   0x4e7b,0x0801\n"        /* movec %d0,%vbr   (vectors at 0) */
"       .word   0x4e7b,0x0004\n"        /* movec %d0,%itt0  (transparent) */
"       .word   0x4e7b,0x0005\n"        /* movec %d0,%itt1 */
"       .word   0x4e7b,0x0006\n"        /* movec %d0,%dtt0 */
"       .word   0x4e7b,0x0007\n"        /* movec %d0,%dtt1 */
"       .word   0x4e7b,0x0003\n"        /* movec %d0,%tc    (paging off) */
"       nop\n"
"5:     move.w  #0x2700,%sr\n"          /* supervisor, all interrupts off */
"       move.l  %d1,%sp\n"              /* image initial stack */
"       jmp     (%a2)\n"                /* into the image */
"       .globl  amigaos_trampoline_end\n"
"amigaos_trampoline_end:\n"
);

void amigaos_takeover_reloc(void *src, void *dst, unsigned long len,
                            void *entry, void *stacktop)
{
    unsigned long tlen = (unsigned long)amigaos_trampoline_end -
                         (unsigned long)amigaos_trampoline;
    unsigned char *tramp;
    unsigned long i;

    /* round the copy length up to a whole longword for the move.l loop */
    len = (len + 3) & ~3UL;

    /*
     * The copy runs from chip RAM: the destination is the base of fast
     * RAM, so a trampoline left in the (fast-RAM) staged image would be
     * overwritten mid-copy.  Grab the chip scratch while multitasking is
     * still up, then copy the blob in by hand (no memcpy dependency).
     */
    tramp = amigaos_allocmem(tlen, MEMF_CHIP | MEMF_PUBLIC);
    if (!tramp) {
        /* no chip RAM: fall back to the non-relocating jump */
        amigaos_takeover(entry, stacktop);
    }
    for (i = 0; i < tlen; i++) {
        tramp[i] = amigaos_trampoline[i];
    }

    /* a 68040/68060 needs its paging and transparent translation cleared */
    unsigned long mmu040 = (amigaos_attnflags() &
                            ((1u << AMIGA_AFB_68040) |
                             (1u << AMIGA_AFB_68060))) ? 1 : 0;

    amigaos_disable();
    /*
     * Push the staged image out to RAM.  On the 68030 (writethrough data
     * cache) it is already there, so we disable the caches here and copy
     * with them off.  On the 68040/68060 the data cache is copyback: we
     * leave it enabled across the down-copy (so the destination writes
     * stay coherent) and let the trampoline flush it with cpusha and turn
     * it off just before the jump -- disabling it here would strand the
     * still-dirty image and the copy would move stale RAM.
     */
    amigaos_cacheclearu();                                   /* push to RAM */
    if (!mmu040) {
        amigaos_cachecontrol(0, CACRF_EnableI | CACRF_EnableD);  /* 030 off */
    }
    (void)SuperState();
    {
        register void *r_src   __asm__("a0") = src;
        register void *r_dst   __asm__("a1") = dst;
        register unsigned long r_len __asm__("d0") = len;
        register void *r_entry __asm__("a2") = entry;
        register unsigned long r_ksp __asm__("d1") =
            (unsigned long)stacktop;
        register unsigned long r_mmu __asm__("d2") = mmu040;
        register void *r_tr    __asm__("a3") = tramp;

        __asm__ volatile("jmp (%0)"
                         :
                         : "a"(r_tr), "r"(r_src), "r"(r_dst), "r"(r_len),
                           "r"(r_entry), "r"(r_ksp), "r"(r_mmu)
                         : "memory");
    }
    __builtin_unreachable();
}
