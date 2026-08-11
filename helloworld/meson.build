helloworld_elf = executable('helloworld.elf',
           [ amigaos_crt0, 'helloworld.c' ],
           c_args: [ '-m68000'],
           link_args: [ '-nostdlib', '-r' ],
           link_with: amigaos_glue,
           dependencies: picolibc_dep)

helloworld = custom_target('helloworld',
                           output : 'helloworld',
                           input : helloworld_elf,
                           command : [elf2hunk, '@INPUT@', '@OUTPUT@'],
                           build_always: true)

# With xdftool present, also emit a bootable floppy.
if xdftool.found()
  custom_target('helloworld.adf',
                output : 'helloworld.adf',
                input : helloworld,
                command : [ mkbootadf, xdftool.full_path(),
                            '@INPUT@', 'helloworld', '@OUTPUT@' ],
                build_by_default : true)
endif
