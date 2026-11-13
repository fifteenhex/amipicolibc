/*
 * AmigaOS back end for picolibc: stdio via dos.library, launchable
 * from the CLI and Workbench.  Library calls go through LVOs, so no
 * vendor headers or link libraries.
 */
#include <stdio.h>
#include <string.h>

typedef long BPTR;

static void *sysbase;
static void *dosbase;
static BPTR out_fh;
static BPTR con_fh;        /* CON: window under Workbench */
static void *wb_msg;       /* WBStartup msg to reply */

#define SYSBASE (*(void **)4)

/* struct Process offsets */
#define PR_MSGPORT_OFS  92
#define PR_CLI_OFS      172   /* pr_CLI, a BPTR to the CommandLineInterface */
#define CLI_COMMANDNAME 16    /* cli_CommandName, a BSTR */

/* exec.library */
#define LVO_OpenLibrary   (-552)
#define LVO_CloseLibrary  (-414)
#define LVO_FindTask      (-294)
#define LVO_WaitPort      (-384)
#define LVO_GetMsg        (-372)
#define LVO_ReplyMsg      (-378)
#define LVO_Forbid        (-132)
/* dos.library */
#define LVO_Output        (-60)
#define LVO_Input         (-54)
#define LVO_Write         (-48)
#define LVO_Read          (-42)
#define LVO_Open          (-30)
#define LVO_Close         (-36)
#define MODE_OLDFILE      1005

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

    __asm__ volatile("jsr %c2(%%a6)"
                     : "=r"(ret), "+r"(f)
                     : "i"(LVO_Write), "r"(base), "r"(b), "r"(l)
                     : "a0", "a1", "cc", "memory");
    return ret;
}

static void *FindTask(const char *name)
{
    register void *base __asm__("a6") = sysbase;
    register const char *n __asm__("a1") = name;
    register void *ret __asm__("d0");

    __asm__ volatile("jsr %c2(%%a6)"
                     : "=r"(ret), "+r"(n)
                     : "i"(LVO_FindTask), "r"(base)
                     : "d1", "a0", "cc", "memory");
    return ret;
}

static void WaitPort(void *port)
{
    register void *base __asm__("a6") = sysbase;
    register void *p __asm__("a0") = port;

    __asm__ volatile("jsr %c1(%%a6)"
                     : "+r"(p)
                     : "i"(LVO_WaitPort), "r"(base)
                     : "d0", "d1", "a1", "cc", "memory");
}

static void *GetMsg(void *port)
{
    register void *base __asm__("a6") = sysbase;
    register void *p __asm__("a0") = port;
    register void *ret __asm__("d0");

    __asm__ volatile("jsr %c2(%%a6)"
                     : "=r"(ret), "+r"(p)
                     : "i"(LVO_GetMsg), "r"(base)
                     : "d1", "a1", "cc", "memory");
    return ret;
}

static void ReplyMsg(void *msg)
{
    register void *base __asm__("a6") = sysbase;
    register void *m __asm__("a1") = msg;

    __asm__ volatile("jsr %c1(%%a6)"
                     : "+r"(m)
                     : "i"(LVO_ReplyMsg), "r"(base)
                     : "d0", "d1", "a0", "cc", "memory");
}

static void Forbid(void)
{
    register void *base __asm__("a6") = sysbase;

    __asm__ volatile("jsr %c0(%%a6)"
                     :
                     : "i"(LVO_Forbid), "r"(base)
                     : "d0", "d1", "a0", "a1", "cc", "memory");
}

static BPTR Open(const char *name, long mode)
{
    register void *base __asm__("a6") = dosbase;
    register const char *n __asm__("d1") = name;
    register long m __asm__("d2") = mode;
    register BPTR ret __asm__("d0");

    __asm__ volatile("jsr %c2(%%a6)"
                     : "=r"(ret), "+r"(n)
                     : "i"(LVO_Open), "r"(base), "r"(m)
                     : "a0", "a1", "cc", "memory");
    return ret;
}

static void Close(BPTR fh)
{
    register void *base __asm__("a6") = dosbase;
    register BPTR f __asm__("d1") = fh;

    __asm__ volatile("jsr %c1(%%a6)"
                     : "+r"(f)
                     : "i"(LVO_Close), "r"(base)
                     : "d0", "a0", "a1", "cc", "memory");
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

/*
 * Turn the CLI argument string (a0/d0 at entry) into a conventional
 * argv.  AmigaDOS hands the program the text after the command name,
 * newline-terminated; we tokenise it on whitespace (honouring AmigaDOS
 * double quotes) into a private buffer so main() sees argv[0]=program
 * name, argv[1..]=arguments.  Workbench
 * launches have no command line and fall through to argc==1.
 */
#define ARG_MAX_LINE 512
#define ARG_MAX_VEC  32
#define ARG_MAX_NAME 108   /* AmigaDOS command-name limit */
static char arg_buf[ARG_MAX_LINE];
static char *arg_vec[ARG_MAX_VEC];

/*
 * argv[0] is the name the program was invoked as.  Under a CLI that is
 * cli_CommandName (a BSTR reached through pr_CLI); Workbench and nameless
 * starts fall back to an empty string.  Copied to a private buffer so it
 * is a normal C string.
 */
static char arg0_buf[ARG_MAX_NAME];

static const char *invoked_name(const void *proc)
{
    const unsigned char *cli, *bstr;
    unsigned len, i;

    if (!proc || *(const long *)((const char *)proc + PR_CLI_OFS) == 0) {
        return "";
    }
    cli = (const unsigned char *)
          (*(const long *)((const char *)proc + PR_CLI_OFS) << 2);
    bstr = (const unsigned char *)
           (*(const long *)(cli + CLI_COMMANDNAME) << 2);
    if (!bstr) {
        return "";
    }
    len = bstr[0];
    if (len > ARG_MAX_NAME - 1) {
        len = ARG_MAX_NAME - 1;
    }
    for (i = 0; i < len; i++) {
        arg0_buf[i] = bstr[1 + i];
    }
    arg0_buf[len] = 0;
    return arg0_buf;
}

static int build_argv(const void *proc, long cmdlen, const char *cmdline)
{
    int argc = 0;
    char *p;

    arg_vec[argc++] = (char *)invoked_name(proc);
    if (!cmdline || cmdlen <= 0) {
        arg_vec[argc] = 0;
        return argc;
    }
    if (cmdlen > ARG_MAX_LINE - 1) {
        cmdlen = ARG_MAX_LINE - 1;
    }
    memcpy(arg_buf, cmdline, cmdlen);
    arg_buf[cmdlen] = 0;
    p = arg_buf;
    while (*p && argc < ARG_MAX_VEC - 1) {
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') {
            p++;
        }
        if (!*p) {
            break;
        }
        if (*p == '"') {
            /* AmigaDOS quoting: "a b" is one word, '*' escapes the next
             * character (*" a quote, *n a newline, *e ESC, ** a star) */
            char *d = ++p;

            arg_vec[argc++] = d;
            while (*p && *p != '"') {
                if (*p == '*' && p[1]) {
                    p++;
                    *d++ = *p == 'n' || *p == 'N' ? '\n' :
                           *p == 'e' || *p == 'E' ? 0x1b : *p;
                    p++;
                } else {
                    *d++ = *p++;
                }
            }
            if (*p) {
                p++;
            }
            *d = 0;
            continue;
        }
        arg_vec[argc++] = p;
        while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') {
            p++;
        }
        if (*p) {
            *p++ = 0;
        }
    }
    arg_vec[argc] = 0;
    return argc;
}

long _amigaos_start(long cmdlen, char *cmdline)
{
    char *proc;
    long ret;
    int argc;

    sysbase = SYSBASE;
    proc = FindTask(0);
    argc = build_argv(proc, cmdlen, cmdline);

    /* Workbench start: no CLI, collect the WBStartup message. */
    if (*(long *)(proc + PR_CLI_OFS) == 0) {
        WaitPort(proc + PR_MSGPORT_OFS);
        wb_msg = GetMsg(proc + PR_MSGPORT_OFS);
    }

    dosbase = OpenLibrary("dos.library", 36);
    if (!dosbase) {
        ret = 20;  /* RETURN_FAIL */
        goto out;
    }
    if (wb_msg) {
        con_fh = Open("CON:40/40/560/140/amipicolibc/WAIT/CLOSE", MODE_OLDFILE);
        out_fh = con_fh;
    } else {
        out_fh = Output();
    }
    ret = main(argc, arg_vec);
    if (con_fh) {
        Close(con_fh);     /* WAIT keeps the window open */
    }
    CloseLibrary(dosbase);
out:
    if (wb_msg) {
        Forbid();
        ReplyMsg(wb_msg);
    }
    return ret;
}
