/*
 * amigaos.h -- AmigaOS runtime for native m68k programs.  Every entry
 * point below is a thin wrapper over an exec or dos.library LVO, reached
 * through register-constrained inline asm, so there are no vendor headers
 * or link libraries.  It provides the pieces the picolibc stdio glue in
 * amigaos.c does not already cover: raw file I/O, memory allocation and
 * machine control/inspection (the "generic" section below), plus a
 * mechanism to take the whole machine away from AmigaOS and hand it to a
 * loaded image (the "machine takeover" section).
 */
#ifndef AMIPICOLIBC_AMIGAOS_H
#define AMIPICOLIBC_AMIGAOS_H

typedef long AmigaBPTR;             /* BCPL pointer (>>2), as dos returns */

/* dos.library Open() modes */
#define AMIGA_MODE_OLDFILE      1005
#define AMIGA_MODE_NEWFILE      1006
#define AMIGA_MODE_READWRITE    1004

/* dos.library Seek() modes */
#define AMIGA_SEEK_BEGINNING    (-1)
#define AMIGA_SEEK_CURRENT      0
#define AMIGA_SEEK_END          1

/* AllocMem() requirement flags */
#define AMIGA_MEMF_PUBLIC       0x00000001
#define AMIGA_MEMF_CHIP         0x00000002
#define AMIGA_MEMF_FAST         0x00000004
#define AMIGA_MEMF_CLEAR        0x00010000
#define AMIGA_MEMF_LARGEST      0x00020000  /* AvailMem: largest free block */

/* exec.library AttnFlags bit numbers (ExecBase->AttnFlags) */
#define AMIGA_AFB_68010         0
#define AMIGA_AFB_68020         1
#define AMIGA_AFB_68030         2
#define AMIGA_AFB_68040         3
#define AMIGA_AFB_68881         4
#define AMIGA_AFB_68882         5
#define AMIGA_AFB_FPU40         6   /* 68040/68060 built-in FPU */
#define AMIGA_AFB_68060         7

/* exec.library CacheControl() bits (CACRF_*) */
#define AMIGA_CACRF_ENABLE_I    0x0001
#define AMIGA_CACRF_ENABLE_D    0x0100

/*
 * The version string AmigaOS's Version command, the Installer and file
 * managers look for, e.g. AMIGA_VERSTAG("hello", "1.0", "14.11.2026");
 * at file scope.  The date is dd.mm.yyyy, as AmigaOS 3.2 and later expect.
 */
#define AMIGA_VERSTAG(name, version, date)                              \
    static const char amiga_verstag[] __attribute__((used)) =           \
        "$VER: " name " " version " (" date ")"

/* ---- generic AmigaOS primitives (see system.c) ---- */

void *amigaos_execbase(void);           /* *(void **)4 */
int   amigaos_dos_ready(void);          /* open dos.library once; 1 on success */
void *amigaos_dosbase(void);            /* that DOSBase, or NULL */

/* raw file I/O (dos.library) */
AmigaBPTR amigaos_open(const char *name, long mode);
long      amigaos_read(AmigaBPTR fh, void *buf, long len);
long      amigaos_write(AmigaBPTR fh, const void *buf, long len);
long      amigaos_seek(AmigaBPTR fh, long pos, long mode);
long      amigaos_size(AmigaBPTR fh);   /* size in bytes via Seek to END */
long      amigaos_ioerr(void);          /* dos.library IoErr() */
void      amigaos_close(AmigaBPTR fh);
int       amigaos_delete(const char *name);                 /* 1 on success */
int       amigaos_rename(const char *from, const char *to); /* 1 on success */

/* drawers (dos.library Lock/Examine/ExNext): amigaos_opendir is NULL if
 * the path is missing or is a file; readdir returns 0 after the last
 * entry and copies the name (truncated to namesize) */
typedef struct amigaos_dir AmigaDir;
AmigaDir *amigaos_opendir(const char *path);
int       amigaos_readdir(AmigaDir *d, char *name, unsigned long namesize,
                          unsigned long *size, int *isdir);
void      amigaos_closedir(AmigaDir *d);

/* memory (exec.library) */
void         *amigaos_allocmem(unsigned long size, unsigned long flags);
void          amigaos_freemem(void *addr, unsigned long size);
unsigned long amigaos_availmem(unsigned long flags);

/*
 * Find the bounds of the largest MEMF_FAST (non-chip) region by walking
 * ExecBase->MemList for the largest such MemHeader.  lower and upper
 * receive mh_Lower and mh_Upper (upper is one past the last usable byte).
 * Returns 1 on success, 0 if no fast region is present.
 */
int amigaos_fast_memory(unsigned long *lower, unsigned long *upper);

/* The same for the largest MEMF_CHIP region. */
int amigaos_chip_memory(unsigned long *lower, unsigned long *upper);

/* Iterate AutoConfig boards: pass NULL for the first ConfigDev, feed each
 * result back for the next; NULL past the last. */
void *amigaos_next_configdev(void *prev);

/* machine control (exec.library) */
void          amigaos_disable(void);
void          amigaos_enable(void);
void          amigaos_forbid(void);
void          amigaos_permit(void);
void          amigaos_cacheclearu(void);
unsigned long amigaos_cachecontrol(unsigned long bits, unsigned long mask);
unsigned      amigaos_attnflags(void);  /* ExecBase->AttnFlags */

/*
 * Detect the AGA chipset from GfxBase->ChipRevBits0: 1 if Lisa is present
 * (an Alice alone does not make the display AGA), 0 for ECS/OCS (or if
 * graphics.library won't open).
 */
int           amigaos_aga(void);

/* GfxBase->ChipRevBits0, or 0 if graphics.library won't open */
#define AMIGA_GFXF_HR_AGNUS     0x01    /* ECS Agnus */
#define AMIGA_GFXF_HR_DENISE    0x02    /* ECS Denise */
#define AMIGA_GFXF_AA_ALICE     0x04
#define AMIGA_GFXF_AA_LISA      0x08
unsigned      amigaos_chiprevbits(void);

/* exec FindResident(): the named ROM module's struct Resident, or NULL.
 * Kickstart's model-specific modules ("A3000 bonus", "A4000 bonus")
 * identify the machine. */
void         *amigaos_findresident(const char *name);

/* ---- machine takeover (see takeover.c) ---- */

/*
 * Hand the whole machine to a loaded image: switch to supervisor, mask
 * interrupts, and jump to entry with the given stack.  The image takes
 * over the machine outright and never returns to AmigaOS (an OS kernel
 * is one such image).  Caller must have already stopped multitasking
 * (Disable) and flushed the caches (CacheClearU).
 */
void amigaos_takeover(void *entry, void *stacktop)
    __attribute__((noreturn));

/*
 * Like amigaos_takeover, but first relocate the staged image down to its
 * final run address.  The caller stages the image in an AllocMem'd
 * buffer and hands it over at an address AmigaOS is still using, so the
 * copy must run after multitasking stops, from a scratch trampoline in
 * chip RAM that the copy cannot overwrite.  This call takes care of the
 * whole tail: it copies the trampoline to chip RAM, stops multitasking,
 * disables and flushes the caches, then from chip RAM copies
 * [src, src+len) to dst (direction chosen from the src/dst overlap, so
 * an overlapping down-copy is safe), sets SP and jumps to entry.  len is
 * rounded up to a longword.  Never returns.
 */
void amigaos_takeover_reloc(void *src, void *dst, unsigned long len,
                            void *entry, void *stacktop, void *dtb)
    __attribute__((noreturn));

#endif /* AMIPICOLIBC_AMIGAOS_H */
