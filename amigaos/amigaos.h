/*
 * amigaos.h -- AmigaOS runtime for native m68k programs.  Every entry
 * point below is a thin wrapper over an exec or dos.library LVO, reached
 * through register-constrained inline asm, so there are no vendor headers
 * or link libraries.  It provides the pieces the picolibc stdio glue in
 * amigaos.c does not already cover: raw file I/O, memory allocation and
 * machine control/inspection.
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

/* ---- generic AmigaOS primitives (see system.c) ---- */

void *amigaos_execbase(void);           /* *(void **)4 */
int   amigaos_dos_ready(void);          /* open dos.library once; 1 on success */

/* raw file I/O (dos.library) */
AmigaBPTR amigaos_open(const char *name, long mode);
long      amigaos_read(AmigaBPTR fh, void *buf, long len);
long      amigaos_seek(AmigaBPTR fh, long pos, long mode);
long      amigaos_size(AmigaBPTR fh);   /* size in bytes via Seek to END */
long      amigaos_ioerr(void);          /* dos.library IoErr() */
void      amigaos_close(AmigaBPTR fh);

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

/* machine control (exec.library) */
void          amigaos_disable(void);
void          amigaos_enable(void);
void          amigaos_forbid(void);
void          amigaos_permit(void);
void          amigaos_cacheclearu(void);
unsigned long amigaos_cachecontrol(unsigned long bits, unsigned long mask);
unsigned      amigaos_attnflags(void);  /* ExecBase->AttnFlags */

/*
 * Detect the AGA chipset (Alice/Lisa) from GfxBase->ChipRevBits0 (the
 * AA bits).  Returns 1 for AGA, 0 for ECS/OCS (or if graphics.library
 * won't open).
 */
int           amigaos_aga(void);

#endif /* AMIPICOLIBC_AMIGAOS_H */
