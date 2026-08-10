/*
 * Minimal AmigaOS back end for picolibc's tinystdio: stdout/stderr
 * through dos.library Write() on the process's Output() handle.
 *
 * Library calls are made through their LVOs directly so no vendor
 * headers or link libraries are needed.
 */
#include <stdio.h>
#include <string.h>

typedef long BPTR;

static void *sysbase;
static void *dosbase;
static BPTR out_fh;

#define SYSBASE (*(void **)4)

/* exec.library */
#define LVO_OpenLibrary   (-552)
#define LVO_CloseLibrary  (-414)
/* dos.library */
#define LVO_Output        (-60)
#define LVO_Input         (-54)
#define LVO_Write         (-48)
#define LVO_Read          (-42)

/*
 * Register-argument library call helpers.  Each names the registers
 * the AmigaOS ABI assigns for that call and clobbers per the ABI
 * (d0/d1/a0/a1 are scratch).
 */
static void *OpenLibrary(const char *name, unsigned version)
{
    register void *base __asm__("a6") = sysbase;
    register const char *n __asm__("a1") = name;
    register void *ret __asm__("d0") = (void *)(unsigned long)version;

    __asm__ volatile("jsr %c2(%%a6)"
                     : "+r"(ret), "+r"(n)
                     : "i"(LVO_OpenLibrary), "r"(base)
                     : "d1", "a0", "cc", "memory");
    return ret;
}

static void CloseLibrary(void *lib)
{
    register void *base __asm__("a6") = sysbase;
    register void *l __asm__("a1") = lib;

    __asm__ volatile("jsr %c1(%%a6)"
                     : "+r"(l)
                     : "i"(LVO_CloseLibrary), "r"(base)
                     : "d0", "d1", "a0", "cc", "memory");
}

static BPTR Output(void)
{
    register void *base __asm__("a6") = dosbase;
    register BPTR ret __asm__("d0");

    __asm__ volatile("jsr %c1(%%a6)"
                     : "=r"(ret)
                     : "i"(LVO_Output), "r"(base)
                     : "d1", "a0", "a1", "cc", "memory");
    return ret;
}

static long Write(BPTR fh, const void *buf, long len)
{
    register void *base __asm__("a6") = dosbase;
    register BPTR f __asm__("d1") = fh;
    register const void *b __asm__("d2") = buf;
    register long l __asm__("d3") = len;
    register long ret __asm__("d0");

    __asm__ volatile("jsr %c1(%%a6)"
                     : "=r"(ret)
                     : "i"(LVO_Write), "r"(base), "r"(f), "r"(b), "r"(l)
                     : "a0", "a1", "cc", "memory");
    return ret;
}

/* picolibc tinystdio hook */
static int amigaos_putc(char c, FILE *file)
{
    (void)file;
    if (out_fh && Write(out_fh, &c, 1) == 1) {
        return (unsigned char)c;
    }
    return EOF;
}

static FILE __stdio = FDEV_SETUP_STREAM(amigaos_putc, NULL, NULL,
                                        _FDEV_SETUP_WRITE);
FILE *const stdout = &__stdio;
FILE *const stderr = &__stdio;

int main(int argc, char **argv);

long _amigaos_start(long cmdlen, char *cmdline)
{
    static char *argv1[2] = { "prog", 0 };
    long ret;

    (void)cmdlen; (void)cmdline;
    sysbase = SYSBASE;
    dosbase = OpenLibrary("dos.library", 36);
    if (!dosbase) {
        return 20;  /* RETURN_FAIL */
    }
    out_fh = Output();
    ret = main(1, argv1);
    CloseLibrary(dosbase);
    return ret;
}
