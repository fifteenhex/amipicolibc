amigaos_crt0 = files('crt0.S')
amigaos_inc = include_directories('.')
amigaos_glue = static_library('amigaos',
    [ 'amigaos.c', 'system.c', 'hw.c' ],
    c_args: amigaos_c_args + [ '-m68000', '-fomit-frame-pointer', '-O2' ],
    include_directories: amigaos_inc,
    dependencies: picolibc_dep)

