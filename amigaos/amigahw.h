/*
 * amigahw.h -- the Amiga's own hardware, for a program that takes the
 * machine from AmigaOS for a while and gives it back: the custom chips
 * and the CIAs by address, the beam, Paula's serial port, a chip RAM
 * pool, the CPU's vector base, and a trap reporter. hw.c has the
 * functions; the accessors here are plain volatile reads and writes.
 *
 * Register names and offsets are the Hardware Reference Manual's (third
 * edition, appendix A) plus the AGA additions (FMODE, BPLCON3/4,
 * DIWHIGH, CLXCON2). The DMAF_ and INTF_ values are the NDK's
 * hardware/dmabits.h and intbits.h, so a program that also includes
 * those gets the same numbers.
 *
 * Came out of acct, the chipset compliance test.
 */
#ifndef AMIPICOLIBC_AMIGAHW_H
#define AMIPICOLIBC_AMIGAHW_H

#include <stdint.h>

/* ---- the custom chips ---------------------------------------------------- */

#define AMIGA_CUSTOM 0xDFF000UL

static inline void custom_wr16(unsigned off, uint16_t v)
{
    *(volatile uint16_t *)(AMIGA_CUSTOM + off) = v;
}

static inline uint16_t custom_rd16(unsigned off)
{
    return *(volatile uint16_t *)(AMIGA_CUSTOM + off);
}

/* A pointer register pair (xxxPTH/xxxPTL), high word first. */
static inline void custom_wrptr(unsigned off, const void *p)
{
    uint32_t a = (uint32_t)p;
    custom_wr16(off, (uint16_t)(a >> 16));
    custom_wr16(off + 2, (uint16_t)a);
}

enum {
    BLTDDAT = 0x000, DMACONR = 0x002, VPOSR = 0x004, VHPOSR = 0x006,
    DSKDATR = 0x008, JOY0DAT = 0x00A, JOY1DAT = 0x00C, CLXDAT = 0x00E,
    ADKCONR = 0x010, POT0DAT = 0x012, POT1DAT = 0x014, POTGOR = 0x016,
    SERDATR = 0x018, DSKBYTR = 0x01A, INTENAR = 0x01C, INTREQR = 0x01E,
    DSKPT = 0x020, DSKLEN = 0x024, DSKDAT = 0x026, REFPTR = 0x028,
    VPOSW = 0x02A, VHPOSW = 0x02C, COPCON = 0x02E, SERDAT = 0x030,
    SERPER = 0x032, POTGO = 0x034, JOYTEST = 0x036,
    BLTCON0 = 0x040, BLTCON1 = 0x042, BLTAFWM = 0x044, BLTALWM = 0x046,
    BLTCPT = 0x048, BLTBPT = 0x04C, BLTAPT = 0x050, BLTDPT = 0x054,
    BLTSIZE = 0x058, BLTCON0L = 0x05A, BLTSIZV = 0x05C, BLTSIZH = 0x05E,
    BLTCMOD = 0x060, BLTBMOD = 0x062, BLTAMOD = 0x064, BLTDMOD = 0x066,
    BLTCDAT = 0x070, BLTBDAT = 0x072, BLTADAT = 0x074,
    DENISEID = 0x07C, DSKSYNC = 0x07E,
    COP1LC = 0x080, COP2LC = 0x084, COPJMP1 = 0x088, COPJMP2 = 0x08A,
    COPINS = 0x08C, DIWSTRT = 0x08E, DIWSTOP = 0x090, DDFSTRT = 0x092,
    DDFSTOP = 0x094, DMACON = 0x096, CLXCON = 0x098, INTENA = 0x09A,
    INTREQ = 0x09C, ADKCON = 0x09E,
    AUD0LC = 0x0A0, AUD0LEN = 0x0A4, AUD0PER = 0x0A6, AUD0VOL = 0x0A8,
    AUD0DAT = 0x0AA,
    BPL1PT = 0x0E0,
    BPLCON0 = 0x100, BPLCON1 = 0x102, BPLCON2 = 0x104, BPLCON3 = 0x106,
    BPL1MOD = 0x108, BPL2MOD = 0x10A, BPLCON4 = 0x10C, CLXCON2 = 0x10E,
    BPL1DAT = 0x110,
    SPR0PT = 0x120, SPR0POS = 0x140, SPR0CTL = 0x142,
    COLOR00 = 0x180,
    BEAMCON0 = 0x1DC, DIWHIGH = 0x1E4, FMODE = 0x1FC,
};

/* DMACON / DMACONR */
#define DMAF_SETCLR  0x8000
#define DMAF_BBUSY   0x4000
#define DMAF_BZERO   0x2000
#define DMAF_BLITHOG 0x0400
#define DMAF_MASTER  0x0200
#define DMAF_RASTER  0x0100
#define DMAF_COPPER  0x0080
#define DMAF_BLITTER 0x0040
#define DMAF_SPRITE  0x0020
#define DMAF_DISK    0x0010
#define DMAF_AUD0    0x0001
#define DMAF_ALL     0x01FF

/* INTENA / INTREQ */
#define INTF_SETCLR  0x8000
#define INTF_INTEN   0x4000
#define INTF_EXTER   0x2000
#define INTF_DSKSYNC 0x1000
#define INTF_RBF     0x0800
#define INTF_AUD0    0x0080
#define INTF_BLIT    0x0040
#define INTF_VERTB   0x0020
#define INTF_COPER   0x0010
#define INTF_PORTS   0x0008
#define INTF_SOFTINT 0x0004
#define INTF_DSKBLK  0x0002
#define INTF_TBE     0x0001

/* Copper instructions. */
#define CMOVE(reg, val)   (uint16_t)(reg), (uint16_t)(val)
#define CWAIT(v, h)       (uint16_t)((((v) & 0xFF) << 8) | ((h) & 0xFE) | 1), 0xFFFE
#define CSKIP(v, h)       (uint16_t)((((v) & 0xFF) << 8) | ((h) & 0xFE) | 1), 0xFFFF
#define CEND              0xFFFF, 0xFFFE

/* ---- the CIAs ------------------------------------------------------------ */

/* CIA-A is on the odd bytes at $BFE001, CIA-B on the even bytes at
 * $BFD000; registers are $100 apart. */
#define CIAA_BASE 0xBFE001UL
#define CIAB_BASE 0xBFD000UL
enum {
    CIA_PRA = 0x000, CIA_PRB = 0x100, CIA_DDRA = 0x200, CIA_DDRB = 0x300,
    CIA_TALO = 0x400, CIA_TAHI = 0x500, CIA_TBLO = 0x600, CIA_TBHI = 0x700,
    CIA_TODLO = 0x800, CIA_TODMID = 0x900, CIA_TODHI = 0xA00,
    CIA_SDR = 0xC00, CIA_ICR = 0xD00, CIA_CRA = 0xE00, CIA_CRB = 0xF00,
};

static inline uint8_t cia_rd(unsigned long base, unsigned reg)
{
    return *(volatile uint8_t *)(base + reg);
}

static inline void cia_wr(unsigned long base, unsigned reg, uint8_t v)
{
    *(volatile uint8_t *)(base + reg) = v;
}

/* ---- the beam ------------------------------------------------------------ */

/* The beam as one number: the line and the colour clock in it. VPOSR's
 * bits 2..0 are V10..V8; VHPOSR is V7..V0 and H8..H1. The two registers
 * are not latched together and the beam moves while they are read, so
 * VPOSR is read on both sides and the pair taken only if the high line
 * bits did not change in between. */
static inline uint32_t amigahw_beam(void)
{
    uint16_t v1, hv, v2;
    do {
        v1 = custom_rd16(VPOSR);
        hv = custom_rd16(VHPOSR);
        v2 = custom_rd16(VPOSR);
    } while ((v1 ^ v2) & 7);
    return ((uint32_t)(v1 & 7) << 16) | hv;
}

static inline unsigned amigahw_beam_v(uint32_t b) { return (unsigned)(b >> 8) & 0x7FF; }
static inline unsigned amigahw_beam_h(uint32_t b) { return (unsigned)b & 0xFF; }

/* PAL or NTSC, from Agnus's own ID (VPOSR bit 12 clear: PAL) -- what
 * the beam does, not what graphics.library was told. */
static inline int amigahw_pal(void) { return !(custom_rd16(VPOSR) & 0x1000); }

/* Lisa (AGA) present: DENISEID's low byte reads $F8 every time; an OCS
 * Denise does not drive it at all. graphics.library only says AGA after
 * SetPatch has called SetChipRev, so a program run from a floppy boot
 * cannot ask it. */
int amigahw_lisa(void);

void amigahw_wait_line(unsigned v);     /* until the beam reaches line v */
void amigahw_wait_frame(void);          /* until line 0 of the next frame */
void amigahw_wait_blit(void);           /* the blitter idle (bounded wait) */

/* ---- owning the machine -------------------------------------------------- */

/*
 * The usual order: graphics.library's view off and the blitter owned
 * while the OS can still schedule, then multitasking and interrupts off
 * and every DMA channel stopped; the reverse to give it back. Nothing in
 * between may use the OS. The data cache is turned off for the duration,
 * because a program that reads chip RAM a DMA channel wrote would
 * otherwise read the cache. After amigahw_take() the display, blitter,
 * copper, audio and interrupts are all off.
 */
int  amigahw_take(void);                /* 0 if graphics.library would not open */
void amigahw_give(void);

/* The mouse buttons (port 0), read straight from the CIA and Paula. */
int amigahw_lmb(void);
int amigahw_rmb(void);

/* ---- chip RAM ------------------------------------------------------------ */

/*
 * One block of chip RAM allocated while the OS is up, handed out again
 * and again: amigahw_chip_alloc() returns cleared memory aligned to 64
 * bits (an FMODE 3 bitplane fetch wants its pointer there), and
 * amigahw_chip_reset() hands the whole block out from the start again.
 * The first amigahw_chip_alloc() allocates the pool if
 * amigahw_chip_pool() has not.
 */
int   amigahw_chip_pool(unsigned long bytes);   /* 1 on success */
void *amigahw_chip_alloc(unsigned long bytes);  /* NULL if it does not fit */
void  amigahw_chip_reset(void);
void  amigahw_chip_free(void);                  /* give the pool back */

/* ---- Paula's serial port ------------------------------------------------- */

/*
 * 9600 8N1 written directly, with the OS or without: the one output a
 * logging host can catch from any Amiga. A character still not gone
 * after far longer than one takes abandons the rest of that string, so
 * a dead port costs a moment per string and not a hang. '\n' goes out
 * as CR LF.
 */
void amigahw_serial_puts(const char *s);
void amigahw_serial_line(const char *s);        /* s and a newline */

/* ---- the CPU ------------------------------------------------------------- */

/* The vector base: 0 on a 68000, MOVEC VBR on anything later (through
 * exec's Supervisor(), so call it with the OS up). */
uint32_t amigahw_vbr(void);

/*
 * A processor exception in this task, reported on the serial port before
 * AmigaOS shows its requester: exec calls a task's tc_TrapCode in
 * supervisor mode, and this one sends the vector, the frame, the words
 * at the faulting PC and the top of the user stack, then goes on to the
 * handler that was there. The program's own entry address, given to
 * install, is printed too, so the PC can be placed in it.
 */
void amigahw_trap_install(const void *entry);
void amigahw_trap_remove(void);

#endif
