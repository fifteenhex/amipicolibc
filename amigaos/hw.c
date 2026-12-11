/*
 * hw.c -- the Amiga's own hardware: taking the machine from AmigaOS and
 * giving it back, the beam waits, a chip RAM pool, Paula's serial port,
 * the vector base and a trap reporter. amigahw.h describes each.
 *
 * Came out of acct, the chipset compliance test, which has run on an
 * FPGA A4000 and a real one (a TF4060 68060, floppy boot, no SetPatch).
 */
#include <stdint.h>
#include <string.h>
#include "amigaos.h"
#include "amigahw.h"

/* A wait that cannot hang: at most this many polls. */
#define HW_POLL_LIMIT 4000000L

/* ---- library calls --------------------------------------------------------- */

#define LVO_OpenLibrary   (-552)
#define LVO_CloseLibrary  (-414)
#define LVO_FindTask      (-294)
#define LVO_Supervisor    (-30)
#define LVO_LoadView      (-222)
#define LVO_WaitBlit      (-228)
#define LVO_WaitTOF       (-270)
#define LVO_OwnBlitter    (-456)
#define LVO_DisownBlitter (-462)

#define GFX_ACTIVIEW      34    /* GfxBase->ActiView */
#define GFX_COPINIT       38    /* GfxBase->copinit */
#define TC_TRAPCODE       50    /* struct Task's tc_TrapCode */

static void *open_library(const char *name)
{
    register void *base __asm__("a6") = amigaos_execbase();
    register const char *n __asm__("a1") = name;
    register void *ret __asm__("d0") = 0;

    __asm__ volatile("jsr %c2(%%a6)"
                     : "+r"(ret), "+r"(n)
                     : "i"(LVO_OpenLibrary), "r"(base)
                     : "d1", "a0", "cc", "memory");
    return ret;
}

static void close_library(void *lib)
{
    register void *base __asm__("a6") = amigaos_execbase();
    register void *l __asm__("a1") = lib;

    __asm__ volatile("jsr %c1(%%a6)"
                     : "+r"(l)
                     : "i"(LVO_CloseLibrary), "r"(base)
                     : "d0", "d1", "a0", "cc", "memory");
}

static void *gfx;

/* A graphics.library call with no argument, or one in a1. */
#define gfx_call(lvo, arg) do {                                         \
        register void *base_ __asm__("a6") = gfx;                       \
        register void *a1_ __asm__("a1") = (arg);                       \
        __asm__ volatile("jsr %c2(%%a6)"                                \
                         : "+r"(a1_)                                    \
                         : "r"(base_), "i"(lvo)                         \
                         : "d0", "d1", "a0", "cc", "memory");           \
    } while (0)

/* ---- the beam and the chips ------------------------------------------------ */

int amigahw_lisa(void)
{
    static int known = -1;
    if (known < 0) {
        int lisa = 1;
        for (int i = 0; i < 16; i++)
            lisa &= (custom_rd16(DENISEID) & 0xFF) == 0xF8;
        known = lisa;
    }
    return known;
}

void amigahw_wait_line(unsigned v)
{
    while (amigahw_beam_v(amigahw_beam()) != v)
        ;
}

void amigahw_wait_frame(void)
{
    while (amigahw_beam_v(amigahw_beam()) == 0)
        ;
    while (amigahw_beam_v(amigahw_beam()) != 0)
        ;
}

void amigahw_wait_blit(void)
{
    (void)custom_rd16(DMACONR);         /* the A1000's first read is early */
    for (long n = 0; n < HW_POLL_LIMIT && (custom_rd16(DMACONR) & DMAF_BBUSY); n++)
        ;
}

int amigahw_lmb(void)
{
    return !(cia_rd(CIAA_BASE, CIA_PRA) & 0x40);
}

int amigahw_rmb(void)
{
    return !(custom_rd16(POTGOR) & 0x0400);
}

/* ---- owning the machine ------------------------------------------------------ */

static void *oldview;
static uint16_t s_dmacon, s_intena, s_adkcon;
static unsigned long s_cache;

int amigahw_take(void)
{
    gfx = open_library("graphics.library");
    if (!gfx)
        return 0;
    oldview = *(void **)((char *)gfx + GFX_ACTIVIEW);
    gfx_call(LVO_OwnBlitter, 0);
    gfx_call(LVO_WaitBlit, 0);
    gfx_call(LVO_LoadView, 0);
    gfx_call(LVO_WaitTOF, 0);
    gfx_call(LVO_WaitTOF, 0);
    s_cache = amigaos_cachecontrol(0, AMIGA_CACRF_ENABLE_D);
    amigaos_forbid();
    amigaos_disable();

    s_dmacon = custom_rd16(DMACONR);
    s_intena = custom_rd16(INTENAR);
    s_adkcon = custom_rd16(ADKCONR);
    custom_wr16(INTENA, 0x7FFF);
    custom_wr16(INTREQ, 0x7FFF);
    custom_wr16(INTREQ, 0x7FFF);
    amigahw_wait_blit();
    custom_wr16(DMACON, 0x7FFF);
    custom_wr16(DMACON, DMAF_SETCLR | DMAF_MASTER);
    custom_wr16(ADKCON, 0x7FFF);
    custom_wr16(BPLCON0, 0x0200);
    custom_wr16(BPLCON1, 0);
    custom_wr16(BPLCON2, 0);
    if (amigahw_lisa()) {
        custom_wr16(FMODE, 0);
        custom_wr16(BPLCON3, 0x0C00);
        custom_wr16(BPLCON4, 0x0011);
    }
    custom_wr16(COLOR00, 0x000);
    return 1;
}

void amigahw_give(void)
{
    amigahw_wait_blit();
    custom_wr16(DMACON, 0x7FFF);
    custom_wr16(INTENA, 0x7FFF);
    custom_wr16(INTREQ, 0x7FFF);
    for (int i = 0; i < 4; i++)
        custom_wr16(AUD0VOL + 16 * i, 0);
    if (amigahw_lisa())
        custom_wr16(FMODE, 0);
    custom_wr16(CLXCON, 0);
    custom_wrptr(COP1LC, *(void **)((char *)gfx + GFX_COPINIT));
    custom_wr16(COPJMP1, 0);
    custom_wr16(ADKCON, 0x7FFF);
    custom_wr16(ADKCON, DMAF_SETCLR | (s_adkcon & 0x7FFF));
    custom_wr16(DMACON, DMAF_SETCLR | (s_dmacon & 0x07FF));
    custom_wr16(INTENA, INTF_SETCLR | (s_intena & 0x3FFF));

    amigaos_enable();
    amigaos_permit();
    amigaos_cachecontrol(s_cache, AMIGA_CACRF_ENABLE_D);
    gfx_call(LVO_LoadView, oldview);
    gfx_call(LVO_WaitTOF, 0);
    gfx_call(LVO_WaitTOF, 0);
    gfx_call(LVO_DisownBlitter, 0);
    close_library(gfx);
    gfx = 0;
}

/* ---- chip RAM ---------------------------------------------------------------- */

#define CHIP_POOL_DEFAULT (320UL * 1024)

static uint8_t *chip_base, *chip_next;
static unsigned long chip_bytes;

int amigahw_chip_pool(unsigned long bytes)
{
    if (chip_base)
        return 1;
    chip_base = amigaos_allocmem(bytes + 8, AMIGA_MEMF_CHIP | AMIGA_MEMF_CLEAR);
    if (!chip_base)
        return 0;
    chip_bytes = bytes;
    chip_next = chip_base;
    return 1;
}

void *amigahw_chip_alloc(unsigned long bytes)
{
    if (!chip_base && !amigahw_chip_pool(CHIP_POOL_DEFAULT))
        return 0;
    /* eight bytes: an FMODE 3 bitplane fetch is 64 bits and wants its
     * pointer on a 64-bit boundary */
    uint8_t *p = (uint8_t *)(((uint32_t)chip_next + 7) & ~7UL);
    if (p + bytes > chip_base + chip_bytes)
        return 0;
    chip_next = p + bytes;
    memset(p, 0, bytes);
    return p;
}

void amigahw_chip_reset(void)
{
    chip_next = chip_base;
}

void amigahw_chip_free(void)
{
    if (chip_base)
        amigaos_freemem(chip_base, chip_bytes + 8);
    chip_base = chip_next = 0;
    chip_bytes = 0;
}

/* ---- Paula's serial port ------------------------------------------------------- */

static int uart_dead;

static void uart_putc(char c)
{
    /* a character is about a millisecond at 9600; a transmitter still
     * not empty after far longer than that is given up on for the rest
     * of the string, and tried again on the next */
    long t = 0;
    while ((custom_rd16(SERDATR) & 0x3000) != 0x3000)    /* TBE and TSRE */
        if (++t == 200000) {
            uart_dead = 1;
            return;
        }
    custom_wr16(SERDAT, 0x100 | (uint8_t)c);
}

void amigahw_serial_puts(const char *s)
{
    uart_dead = 0;
    custom_wr16(ADKCON, 0x0800);                        /* UARTBRK off */
    custom_wr16(SERPER, amigahw_pal() ? 368 : 371);     /* colour clock / 9600 - 1 */
    for (; *s && !uart_dead; s++) {
        if (*s == '\n')
            uart_putc('\r');
        uart_putc(*s);
    }
}

void amigahw_serial_line(const char *s)
{
    amigahw_serial_puts(s);
    amigahw_serial_puts("\n");
}

/* ---- the CPU ------------------------------------------------------------------- */

/* Supervisor() runs this in supervisor mode; MOVEC VBR,D0 then RTE. The
 * opcodes are written out because the library is built for a 68000,
 * which has no VBR, and this is only called on a 68010 or later. */
__asm__(
    "    .text\n"
    "    .even\n"
    "amigahw_getvbr:\n"
    "    .short 0x4e7a, 0x0801\n"       /* movec vbr,d0 */
    "    rte\n");
extern char amigahw_getvbr[];

uint32_t amigahw_vbr(void)
{
    if (!(amigaos_attnflags() & (1 << AMIGA_AFB_68010)))
        return 0;                       /* a 68000: the vectors are at 0 */
    register void *base __asm__("a6") = amigaos_execbase();
    register void *fn __asm__("a5") = amigahw_getvbr;
    register uint32_t ret __asm__("d0");
    __asm__ volatile("jsr %c3(%%a6)"
                     : "=r"(ret)
                     : "r"(base), "r"(fn), "i"(LVO_Supervisor)
                     : "d1", "a0", "a1", "cc", "memory");
    return ret;
}

/* exec calls tc_TrapCode in supervisor mode with the trap number above
 * the exception frame. This saves what C may clobber, hands the number,
 * the frame and the user stack to amigahw_trap_report, and goes on to
 * the handler that was there with the stack as exec left it. */
void *amigahw_old_trap;
void amigahw_trap(void);
void amigahw_trap_report(uint32_t num, uint16_t *frame, uint32_t *usp);

__asm__(
"   .globl amigahw_trap\n"
"amigahw_trap:\n"
"   movem.l %d0-%d1/%a0-%a1,-(%sp)\n"
"   move.l  %usp,%a0\n"
"   move.l  %a0,-(%sp)\n"           /* usp */
"   pea     24(%sp)\n"              /* the frame, above the trap number */
"   move.l  24(%sp),-(%sp)\n"       /* the trap number */
"   jsr     amigahw_trap_report\n"
"   lea     12(%sp),%sp\n"
"   movem.l (%sp)+,%d0-%d1/%a0-%a1\n"
"   move.l  amigahw_old_trap,-(%sp)\n"
"   rts\n");

static const void *trap_entry;

static void hex(char *p, uint32_t v, int n)
{
    for (int i = n - 1; i >= 0; i--, v >>= 4)
        p[i] = "0123456789ABCDEF"[v & 15];
}

static void line_hex(const char *label, const void *base, int n, int size)
{
    char l[128];
    int k = 0;
    while (*label)
        l[k++] = *label++;
    for (int i = 0; i < n && k < 110; i++) {
        uint32_t v = size == 2 ? ((const uint16_t *)base)[i] : ((const uint32_t *)base)[i];
        l[k++] = ' ';
        hex(l + k, v, size * 2);
        k += size * 2;
    }
    l[k] = 0;
    amigahw_serial_line(l);
}

void amigahw_trap_report(uint32_t num, uint16_t *frame, uint32_t *usp)
{
    uint32_t a[3] = { num, (uint32_t)trap_entry, (uint32_t)usp };
    line_hex("TRAP vector, entry, usp:", a, 3, 4);
    line_hex("TRAP frame (SR PC.h PC.l fmt ...):", frame, 8, 2);
    uint32_t pc = ((uint32_t)frame[1] << 16) | frame[2];
    if (!(pc & 1) && pc < 0x10000000)
        line_hex("TRAP words at PC:", (const void *)pc, 8, 2);
    if (!((uint32_t)usp & 1))
        line_hex("TRAP user stack:", usp, 24, 4);
}

static char *this_task(void)
{
    register void *base __asm__("a6") = amigaos_execbase();
    register void *n __asm__("a1") = 0;
    register char *ret __asm__("d0");

    __asm__ volatile("jsr %c2(%%a6)"
                     : "=r"(ret), "+r"(n)
                     : "i"(LVO_FindTask), "r"(base)
                     : "d1", "a0", "cc", "memory");
    return ret;
}

void amigahw_trap_install(const void *entry)
{
    char *task = this_task();
    trap_entry = entry;
    amigahw_old_trap = *(void **)(task + TC_TRAPCODE);
    *(void **)(task + TC_TRAPCODE) = (void *)amigahw_trap;
}

void amigahw_trap_remove(void)
{
    char *task = this_task();
    *(void **)(task + TC_TRAPCODE) = amigahw_old_trap;
}
