amigaos_crt0 = files('crt0.S')
amigaos_glue = static_library('amigaos',
    [ 'amigaos.c' ],
    c_args: [ '-m68000', '-fomit-frame-pointer', '-O2' ],
    dependencies: picolibc_dep)
