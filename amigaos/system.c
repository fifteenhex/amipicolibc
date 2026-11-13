/*
 * AmigaOS system primitives -- dos.library file I/O, exec.library memory
 * allocation, machine control and inspection -- and the mechanism that
 * hands the whole machine to a loaded image.  The takeover code lives in
 * the same translation unit as the helpers it calls: split across units
 * the compiler's codegen for the 68040 handover regresses and the image
 * faults on entry.  As in amigaos.c every call is a register-constrained
 * inline-asm jsr through an LVO, so no vendor headers or amiga.lib.
 */
#include "amigaos.h"

typedef long BPTR;

#define SYSBASE (*(void **)4)

/* exec.library */
#define LVO_OpenLibrary   (-552)
#define LVO_CloseLibrary  (-414)

/* GfxBase->ChipRevBits0 (UBYTE) */
#define GFXBASE_CHIPREVBITS0 0xEC
#define LVO_FindResident  (-96)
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
#define LVO_Write         (-48)
#define LVO_Seek          (-66)
#define LVO_DeleteFile    (-72)
#define LVO_Rename        (-78)
#define LVO_Lock          (-84)
#define LVO_UnLock        (-90)
#define LVO_Examine       (-102)
#define LVO_ExNext        (-108)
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

void *amigaos_dosbase(void)
{
    return amigaos_dos_ready() ? dosbase : 0;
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

        __asm__ volatile("jsr %c2(%%a6)"
                         : "=r"(ret), "+r"(n)
                     : "i"(LVO_Open), "r"(base), "r"(m)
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

    __asm__ volatile("jsr %c2(%%a6)"
                     : "=r"(ret), "+r"(f)
                     : "i"(LVO_Read), "r"(base), "r"(b), "r"(l)
                     : "a0", "a1", "cc", "memory");
    return ret;
}

long amigaos_write(AmigaBPTR fh, const void *buf, long len)
{
    register void *base __asm__("a6") = dosbase;
    register long f __asm__("d1") = fh;
    register const void *b __asm__("d2") = buf;
    register long l __asm__("d3") = len;
    register long ret __asm__("d0");

    __asm__ volatile("jsr %c2(%%a6)"
                     : "=r"(ret), "+r"(f)
                     : "i"(LVO_Write), "r"(base), "r"(b), "r"(l)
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

    __asm__ volatile("jsr %c2(%%a6)"
                     : "=r"(ret), "+r"(f)
                     : "i"(LVO_Seek), "r"(base), "r"(p), "r"(m)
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

/* name-based calls: like amigaos_open, make sure dos.library is open
 * before loading the register variables */

int amigaos_delete(const char *name)
{
    if (!amigaos_dos_ready()) {
        return 0;
    }
    {
        register void *base __asm__("a6") = dosbase;
        register const char *n __asm__("d1") = name;
        register long ret __asm__("d0");

        __asm__ volatile("jsr %c2(%%a6)"
                         : "=r"(ret), "+r"(n)
                         : "i"(LVO_DeleteFile), "r"(base)
                         : "a0", "a1", "cc", "memory");
        return ret != 0;
    }
}

int amigaos_rename(const char *from, const char *to)
{
    if (!amigaos_dos_ready()) {
        return 0;
    }
    {
        register void *base __asm__("a6") = dosbase;
        register const char *o __asm__("d1") = from;
        register const char *n __asm__("d2") = to;
        register long ret __asm__("d0");

        __asm__ volatile("jsr %c3(%%a6)"
                         : "=r"(ret), "+r"(o), "+r"(n)
                         : "i"(LVO_Rename), "r"(base)
                         : "a0", "a1", "cc", "memory");
        return ret != 0;
    }
}

/* ---- directories (Lock / Examine / ExNext) ---- */

#define SHARED_LOCK        (-2)

/* struct FileInfoBlock: 260 bytes, must be longword aligned */
#define FIB_SIZE           260
#define FIB_DIRENTRYTYPE   4      /* LONG: > 0 drawer, < 0 file */
#define FIB_FILENAME       8      /* char[108], NUL-terminated */
#define FIB_SIZE_OFS       124    /* ULONG */

struct amigaos_dir {
    long fib[FIB_SIZE / 4];       /* first: AllocMem keeps it aligned */
    BPTR lock;
};

static BPTR Lock(const char *name, long mode)
{
    register void *base __asm__("a6") = dosbase;
    register const char *n __asm__("d1") = name;
    register long m __asm__("d2") = mode;
    register BPTR ret __asm__("d0");

    __asm__ volatile("jsr %c3(%%a6)"
                     : "=r"(ret), "+r"(n), "+r"(m)
                     : "i"(LVO_Lock), "r"(base)
                     : "a0", "a1", "cc", "memory");
    return ret;
}

static void UnLock(BPTR lock)
{
    register void *base __asm__("a6") = dosbase;
    register BPTR l __asm__("d1") = lock;

    __asm__ volatile("jsr %c1(%%a6)"
                     : "+r"(l)
                     : "i"(LVO_UnLock), "r"(base)
                     : "d0", "a0", "a1", "cc", "memory");
}

/* Examine (first) or ExNext (rest); 1 while there is an entry */
static int examine(long lvo_next, BPTR lock, void *fib)
{
    register void *base __asm__("a6") = dosbase;
    register BPTR l __asm__("d1") = lock;
    register void *f __asm__("d2") = fib;
    register long ret __asm__("d0");

    if (lvo_next) {
        __asm__ volatile("jsr %c3(%%a6)"
                         : "=r"(ret), "+r"(l), "+r"(f)
                         : "i"(LVO_ExNext), "r"(base)
                         : "a0", "a1", "cc", "memory");
    } else {
        __asm__ volatile("jsr %c3(%%a6)"
                         : "=r"(ret), "+r"(l), "+r"(f)
                         : "i"(LVO_Examine), "r"(base)
                         : "a0", "a1", "cc", "memory");
    }
    return ret != 0;
}

AmigaDir *amigaos_opendir(const char *path)
{
    AmigaDir *d;
    BPTR lock;

    if (!amigaos_dos_ready()) {
        return 0;
    }
    lock = Lock(path, SHARED_LOCK);
    if (!lock) {
        return 0;
    }
    d = amigaos_allocmem(sizeof *d, MEMF_PUBLIC);
    if (!d) {
        UnLock(lock);
        return 0;
    }
    d->lock = lock;
    if (!examine(0, lock, d->fib) ||
        *(long *)((char *)d->fib + FIB_DIRENTRYTYPE) <= 0) {
        amigaos_closedir(d);       /* gone, or a file rather than a drawer */
        return 0;
    }
    return d;
}

int amigaos_readdir(AmigaDir *d, char *name, unsigned long namesize,
                    unsigned long *size, int *isdir)
{
    const char *fn = (const char *)d->fib + FIB_FILENAME;
    unsigned long i;

    if (!examine(1, d->lock, d->fib)) {
        return 0;
    }
    for (i = 0; i + 1 < namesize && i < 107 && fn[i]; i++) {
        name[i] = fn[i];
    }
    name[i] = 0;
    if (size) {
        *size = *(unsigned long *)((char *)d->fib + FIB_SIZE_OFS);
    }
    if (isdir) {
        *isdir = *(long *)((char *)d->fib + FIB_DIRENTRYTYPE) > 0;
    }
    return 1;
}

void amigaos_closedir(AmigaDir *d)
{
    UnLock(d->lock);
    amigaos_freemem(d, sizeof *d);
}

/* ---- exec.library memory ---- */

void *amigaos_allocmem(unsigned long size, unsigned long flags)
{
    register void *base __asm__("a6") = amigaos_execbase();
    register unsigned long sz __asm__("d0") = size;
    register unsigned long fl __asm__("d1") = flags;
    register void *ret __asm__("d0");

    __asm__ volatile("jsr %c2(%%a6)"
                     : "=r"(ret), "+r"(fl)
                     : "i"(LVO_AllocMem), "r"(base), "r"(sz)
                     : "a0", "a1", "cc", "memory");
    return ret;
}

void amigaos_freemem(void *addr, unsigned long size)
{
    register void *base __asm__("a6") = amigaos_execbase();
    register void *a __asm__("a1") = addr;
    register unsigned long sz __asm__("d0") = size;

    __asm__ volatile("jsr %c2(%%a6)"
                     : "+r"(sz), "+r"(a)
                     : "i"(LVO_FreeMem), "r"(base)
                     : "d1", "a0", "cc", "memory");
}

unsigned long amigaos_availmem(unsigned long flags)
{
    register void *base __asm__("a6") = amigaos_execbase();
    register unsigned long fl __asm__("d1") = flags;
    register unsigned long ret __asm__("d0");

    __asm__ volatile("jsr %c2(%%a6)"
                     : "=r"(ret), "+r"(fl)
                     : "i"(LVO_AvailMem), "r"(base)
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

    __asm__ volatile("jsr %c2(%%a6)"
                     : "=r"(ret), "+r"(m)
                     : "i"(LVO_CacheControl), "r"(base), "r"(b)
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

unsigned amigaos_chiprevbits(void)
{
    /* graphics.library is always open; bump its count to read GfxBase */
    void *gfx = OpenLibrary("graphics.library", 0);
    unsigned bits = 0;

    if (gfx) {
        bits = *(volatile unsigned char *)((char *)gfx + GFXBASE_CHIPREVBITS0);
        CloseLibrary(gfx);
    }
    return bits;
}

int amigaos_aga(void)
{
    /* Lisa is what makes it AGA: an Alice next to an ECS Denise (as QEMU's
     * a3000 reports) still only displays ECS modes */
    return (amigaos_chiprevbits() & AMIGA_GFXF_AA_LISA) != 0;
}

void *amigaos_findresident(const char *name)
{
    register void *base __asm__("a6") = amigaos_execbase();
    register const char *n __asm__("a1") = name;
    register void *ret __asm__("d0");

    __asm__ volatile("jsr %c2(%%a6)"
                     : "=r"(ret), "+r"(n)
                     : "i"(LVO_FindResident), "r"(base)
                     : "d1", "a0", "cc", "memory");
    return ret;
}

/* the largest MemHeader with all of the attributes in want and none in avoid */
static int largest_memory(unsigned want, unsigned avoid,
                          unsigned long *lower, unsigned long *upper)
{
    char *exec = (char *)amigaos_execbase();
    /* struct List: lh_Head at +0, walk while node->ln_Succ != NULL */
    char *node = *(char **)(exec + EXECBASE_MEMLIST);
    unsigned long best_lo = 0, best_hi = 0;

    while (*(char **)node) {                    /* ln_Succ (node+0) */
        unsigned attr = *(unsigned short *)(node + MH_ATTRIBUTES);

        if ((attr & want) == want && !(attr & avoid)) {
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

int amigaos_fast_memory(unsigned long *lower, unsigned long *upper)
{
    return largest_memory(MEMF_FAST, MEMF_CHIP, lower, upper);
}

int amigaos_chip_memory(unsigned long *lower, unsigned long *upper)
{
    return largest_memory(MEMF_CHIP, 0, lower, upper);
}

/*
 * Iterate expansion.library's configured AutoConfig boards.  Pass NULL
 * to get the first struct ConfigDev, then feed each result back in to get
 * the next; returns NULL past the last board.  (cd_NextCD is a deprecated
 * field, so FindConfigDev is the way to walk the list.)  The library is
 * left open -- the caller is on its way to taking the machine.
 */
#define LVO_FindConfigDev  (-72)
void *amigaos_next_configdev(void *prev)
{
    void *expbase = OpenLibrary("expansion.library", 0);
    register void *base __asm__("a6");
    register void *old  __asm__("a0") = prev;
    register long manuf __asm__("d0") = -1;     /* any manufacturer */
    register long prod  __asm__("d1") = -1;     /* any product */
    register void *ret  __asm__("d0");

    if (!expbase) {
        return 0;
    }
    base = expbase;
    __asm__ volatile("jsr %c[lvo](%%a6)"
                     : "=r"(ret), "+r"(old), "+r"(prod)
                     : [lvo] "i"(LVO_FindConfigDev), "r"(base), "0"(manuf)
                     : "a1", "cc", "memory");
    return ret;
}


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
                            void *entry, void *stacktop, void *dtb)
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
        /*
         * The device-tree blob address rides through to the kernel in d7:
         * an MMU-less m68k DT kernel reads its DTB pointer straight out of
         * d7 (arch/m68k/dt/head.S: `movel %d7,_dtblob`).  The trampoline
         * never touches d7, so it survives the down-copy and the jmp; an
         * MMU kernel (which finds its DTB via a bootinfo tag instead)
         * simply ignores it.  NULL when no DT is being passed.
         */
        register void *r_dtb   __asm__("d7") = dtb;

        __asm__ volatile("jmp (%0)"
                         :
                         : "a"(r_tr), "r"(r_src), "r"(r_dst), "r"(r_len),
                           "r"(r_entry), "r"(r_ksp), "r"(r_mmu), "r"(r_dtb)
                         : "memory");
    }
    __builtin_unreachable();
}
