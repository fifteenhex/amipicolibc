helloworld_elf = executable('helloworld.elf',
           'helloworld.c',
           c_args: [ '-m68000'],
           link_args: [ '-nostdlib' ],
           dependencies: picolibc_dep)

helloworld = custom_target('helloworld',
                           output : 'helloworld',
                           input : helloworld_elf,
                           command : [elf2hunk, '@INPUT@', '@OUTPUT@'],
                           build_always: true)
