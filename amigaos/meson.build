amigaos_crt0 = files('crt0.S')
amigaos_inc = include_directories('.')
amigaos_glue = static_library('amigaos',
    [ 'amigaos.c', 'system.c', 'hw.c' ],
    c_args: amigaos_c_args + [ '-m68000', '-fomit-frame-pointer', '-O2' ],
    include_directories: amigaos_inc,
    dependencies: picolibc_dep)

# 68000 versions of the 64-bit multiply and divide gcc calls. A source, not
# part of the library: it has to be linked AHEAD of libgcc (whose versions
# are 68020 code a 68060 traps on), and a program compiling it in is sure
# of that where an archive member is not. See lib64.c.
amigaos_lib64 = files('lib64.c')
