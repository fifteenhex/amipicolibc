#include <stdio.h>
#include "amigaos.h"

AMIGA_VERSTAG("helloworld", "1.0", "14.11.2026");

int main(int argc, char **argv)
{
    printf("Hello from picolibc on AmigaOS!\n");
    printf("Built with plain m68k-linux-gnu-gcc, ELF converted to hunk.\n");
    return 0;
}
