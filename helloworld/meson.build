helloworld_elf = executable('helloworld.elf',
           [ amigaos_crt0, 'helloworld.c', amigaos_lib64 ],
           c_args: amigaos_c_args + [ '-m68000' ],
           link_args: amigaos_link_args,
           include_directories: amigaos_inc,
           link_with: amigaos_glue,
           dependencies: picolibc_dep)

helloworld = custom_target('helloworld',
                           output : 'helloworld',
                           input : helloworld_elf,
                           command : [elf2hunk, '@INPUT@', '@OUTPUT@'],
                           build_always: true)

# A Workbench icon (uses the default glyph; pass your own PNG to mkicon).
adf_inputs = [ helloworld ]
adf_icon_args = []
if png_dep.found()
  helloworld_info = custom_target('helloworld.info',
                                  output : 'helloworld.info',
                                  input : default_icon,
                                  command : [ mkicon, '@INPUT@', '@OUTPUT@' ],
                                  build_by_default : true)
  adf_inputs += helloworld_info
  adf_icon_args = [ '@INPUT1@' ]
endif

# With xdftool present, also emit a bootable floppy carrying the icon.
if xdftool.found()
  custom_target('helloworld.adf',
                output : 'helloworld.adf',
                input : adf_inputs,
                command : [ mkbootadf, xdftool.full_path(),
                            '@INPUT0@', 'helloworld', '@OUTPUT@' ] + adf_icon_args,
                build_by_default : true)
endif

# Nothing in it that a 68060 without 68060.library would trap on.
test('helloworld-060', amigaos_check060,
     args: [ helloworld_elf ])
