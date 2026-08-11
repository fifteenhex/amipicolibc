/*
 * AmigaOS system primitives: dos.library file I/O, exec.library memory
 * allocation, machine control, and machine inspection.  As in amigaos.c
 * every call is a register-constrained inline-asm jsr through an LVO, so
 * no vendor headers or amiga.lib are involved.
 */
#include "amigaos.h"

typedef long BPTR;

#define SYSBASE (*(void **)4)

/* exec.library */
#define LVO_OpenLibrary   (-552)
#define LVO_CloseLibrary  (-414)

/* GfxBase->ChipRevBits0 (UBYTE) and its AGA Alice/Lisa flags */
#define GFXBASE_CHIPREVBITS0 0xEC
#define GFXF_AA_ALICE        0x04
#define GFXF_AA_LISA         0x08
#define LVO_Disable       (-120)
#define LVO_Enable        (-126)
#define LVO_Forbid        (-132)
#define LVO_Permit        (-138)
#define LVO_AllocMem      (-198)
#define LVO_FreeMem       (-210)
#define LVO_AvailMem      (-216)
#define LVO_CacheClearU   (-636)
#define LVO_CacheControl  (-648)

/* dos.library */
#define LVO_Open          (-30)
#define LVO_Close         (-36)
#define LVO_Read          (-42)
#define LVO_Seek          (-66)
#define LVO_IoErr         (-132)

/* ExecBase->AttnFlags: UWORD at offset 0x128 */
#define EXECBASE_ATTNFLAGS 0x128
/* ExecBase->MemList: struct List at offset 0x142 */
#define EXECBASE_MEMLIST   0x142

/* struct MemHeader field offsets (Node is 14 bytes) */
#define MH_ATTRIBUTES      14   /* UWORD */
#define MH_LOWER           20   /* APTR  */
#define MH_UPPER           24   /* APTR  */

/* mh_Attributes / AllocMem flags */
#define MEMF_CHIP          0x0002
#define MEMF_FAST          0x0004
#define MEMF_PUBLIC        0x0001

static void *sysbase;
static void *dosbase;

void *amigaos_execbase(void)
{
    if (!sysbase) {
        sysbase = SYSBASE;
    }
    return sysbase;
}

static void *OpenLibrary(const char *name, unsigned version)
{
    register void *base __asm__("a6") = amigaos_execbase();
    register const char *n __asm__("a1") = name;
    register void *ret __asm__("d0") = (void *)(unsigned long)version;

    __asm__ volatile("jsr %c2(%%a6)"
                     : "+r"(ret), "+r"(n)
                     : "i"(LVO_OpenLibrary), "r"(base)
                     : "d1", "a0", "cc", "memory");
    return ret;
}

int amigaos_dos_ready(void)
{
    if (!dosbase) {
        dosbase = OpenLibrary("dos.library", 36);
    }
    return dosbase != 0;
}

/* ---- dos.library file I/O ---- */

AmigaBPTR amigaos_open(const char *name, long mode)
{
    /*
     * Open dos.library *before* the register variables are set: a local
     * register var is not guaranteed to survive an intervening function
     * call (dos_ready -> OpenLibrary clobbers d1), so loading `name` into
     * d1 first would leave Open() with a stale pointer.
     */
    if (!amigaos_dos_ready()) {
        return 0;
    }
    {
        register void *base __asm__("a6") = dosbase;
        register const char *n __asm__("d1") = name;
        register long m __asm__("d2") = mode;
        register long ret __asm__("d0");

        __asm__ volatile("jsr %c1(%%a6)"
                         : "=r"(ret)
                         : "i"(LVO_Open), "r"(base), "r"(n), "r"(m)
                         : "a0", "a1", "cc", "memory");
        return ret;
    }
}

long amigaos_ioerr(void)
{
    register void *base __asm__("a6") = dosbase;
    register long ret __asm__("d0");

    __asm__ volatile("jsr %c1(%%a6)"
                     : "=r"(ret)
                     : "i"(LVO_IoErr), "r"(base)
                     : "d1", "a0", "a1", "cc", "memory");
    return ret;
}

long amigaos_read(AmigaBPTR fh, void *buf, long len)
{
    register void *base __asm__("a6") = dosbase;
    register long f __asm__("d1") = fh;
    register void *b __asm__("d2") = buf;
    register long l __asm__("d3") = len;
    register long ret __asm__("d0");

    __asm__ volatile("jsr %c1(%%a6)"
                     : "=r"(ret)
                     : "i"(LVO_Read), "r"(base), "r"(f), "r"(b), "r"(l)
                     : "a0", "a1", "cc", "memory");
    return ret;
}

long amigaos_seek(AmigaBPTR fh, long pos, long mode)
{
    register void *base __asm__("a6") = dosbase;
    register long f __asm__("d1") = fh;
    register long p __asm__("d2") = pos;
    register long m __asm__("d3") = mode;
    register long ret __asm__("d0");

    __asm__ volatile("jsr %c1(%%a6)"
                     : "=r"(ret)
                     : "i"(LVO_Seek), "r"(base), "r"(f), "r"(p), "r"(m)
                     : "a0", "a1", "cc", "memory");
    return ret;
}

long amigaos_size(AmigaBPTR fh)
{
    /*
     * Seek returns the *previous* position, so seek to the end and then
     * back to the start: the second call reports the end offset (the
     * size) and leaves the file rewound.  (Avoid an OFFSET_CURRENT probe
     * in between -- some handlers stall on it.)
     */
    amigaos_seek(fh, 0, AMIGA_SEEK_END);
    return amigaos_seek(fh, 0, AMIGA_SEEK_BEGINNING);
}

void amigaos_close(AmigaBPTR fh)
{
    register void *base __asm__("a6") = dosbase;
    register long f __asm__("d1") = fh;

    __asm__ volatile("jsr %c1(%%a6)"
                     : "+r"(f)
                     : "i"(LVO_Close), "r"(base)
                     : "d0", "a0", "a1", "cc", "memory");
}

/* ---- exec.library memory ---- */

void *amigaos_allocmem(unsigned long size, unsigned long flags)
{
    register void *base __asm__("a6") = amigaos_execbase();
    register unsigned long sz __asm__("d0") = size;
    register unsigned long fl __asm__("d1") = flags;
    register void *ret __asm__("d0");

    __asm__ volatile("jsr %c1(%%a6)"
                     : "=r"(ret)
                     : "i"(LVO_AllocMem), "r"(base), "r"(sz), "r"(fl)
                     : "a0", "a1", "cc", "memory");
    return ret;
}

void amigaos_freemem(void *addr, unsigned long size)
{
    register void *base __asm__("a6") = amigaos_execbase();
    register void *a __asm__("a1") = addr;
    register unsigned long sz __asm__("d0") = size;

    __asm__ volatile("jsr %c1(%%a6)"
                     : "+r"(sz)
                     : "i"(LVO_FreeMem), "r"(base), "r"(a)
                     : "d1", "a0", "cc", "memory");
}

unsigned long amigaos_availmem(unsigned long flags)
{
    register void *base __asm__("a6") = amigaos_execbase();
    register unsigned long fl __asm__("d1") = flags;
    register unsigned long ret __asm__("d0");

    __asm__ volatile("jsr %c1(%%a6)"
                     : "=r"(ret)
                     : "i"(LVO_AvailMem), "r"(base), "r"(fl)
                     : "a0", "a1", "cc", "memory");
    return ret;
}

/* ---- exec.library machine control ---- */

#define EXEC_VOID_CALL(name, lvo)                                        \
void name(void)                                                         \
{                                                                       \
    register void *base __asm__("a6") = amigaos_execbase();             \
    __asm__ volatile("jsr %c0(%%a6)"                                    \
                     :                                                  \
                     : "i"(lvo), "r"(base)                              \
                     : "d0", "d1", "a0", "a1", "cc", "memory");         \
}

EXEC_VOID_CALL(amigaos_disable, LVO_Disable)
EXEC_VOID_CALL(amigaos_enable, LVO_Enable)
EXEC_VOID_CALL(amigaos_forbid, LVO_Forbid)
EXEC_VOID_CALL(amigaos_permit, LVO_Permit)
EXEC_VOID_CALL(amigaos_cacheclearu, LVO_CacheClearU)

unsigned long amigaos_cachecontrol(unsigned long bits, unsigned long mask)
{
    register void *base __asm__("a6") = amigaos_execbase();
    register unsigned long b __asm__("d0") = bits;
    register unsigned long m __asm__("d1") = mask;
    register unsigned long ret __asm__("d0");

    __asm__ volatile("jsr %c1(%%a6)"
                     : "=r"(ret)
                     : "i"(LVO_CacheControl), "r"(base), "r"(b), "r"(m)
                     : "a0", "a1", "cc", "memory");
    return ret;
}

/* ---- exec.library machine inspection ---- */

unsigned amigaos_attnflags(void)
{
    return *(volatile unsigned short *)((char *)amigaos_execbase() +
                                        EXECBASE_ATTNFLAGS);
}

static void CloseLibrary(void *lib)
{
    register void *base __asm__("a6") = amigaos_execbase();
    register void *l __asm__("a1") = lib;

    __asm__ volatile("jsr %c1(%%a6)"
                     : "+r"(l)
                     : "i"(LVO_CloseLibrary), "r"(base)
                     : "d0", "d1", "a0", "cc", "memory");
}

int amigaos_aga(void)
{
    /* graphics.library is always open; bump its count to read GfxBase */
    void *gfx = OpenLibrary("graphics.library", 0);
    int aga = 0;

    if (gfx) {
        unsigned char bits =
            *(volatile unsigned char *)((char *)gfx + GFXBASE_CHIPREVBITS0);
        aga = (bits & (GFXF_AA_ALICE | GFXF_AA_LISA)) != 0;
        CloseLibrary(gfx);
    }
    return aga;
}

int amigaos_fast_memory(unsigned long *lower, unsigned long *upper)
{
    char *exec = (char *)amigaos_execbase();
    /* struct List: lh_Head at +0, walk while node->ln_Succ != NULL */
    char *node = *(char **)(exec + EXECBASE_MEMLIST);
    unsigned long best_lo = 0, best_hi = 0;

    while (*(char **)node) {                    /* ln_Succ (node+0) */
        unsigned attr = *(unsigned short *)(node + MH_ATTRIBUTES);

        if ((attr & MEMF_FAST) && !(attr & MEMF_CHIP)) {
            unsigned long lo = *(unsigned long *)(node + MH_LOWER);
            unsigned long hi = *(unsigned long *)(node + MH_UPPER);

            if (hi - lo > best_hi - best_lo) {
                best_lo = lo;
                best_hi = hi;
            }
        }
        node = *(char **)node;                  /* node = node->ln_Succ */
    }
    if (best_hi == best_lo) {
        return 0;
    }
    *lower = best_lo;
    *upper = best_hi;
    return 1;
}
