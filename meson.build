project('amipicolibc', 'c',
  default_options: [ 'b_staticpic=false', 'c_args=-fno-pic' ])

picolibc_proj = subproject('picolibc', default_options: [ 'multilib=false',
                                               'freestanding=true',
                                               'picocrt=false',
                                               'single-thread=true',
                                               'initfini-array=false',
                                               'thread-local-storage=false',
                                               'enable-malloc=false',
                                               'semihost=false'])
picolibc_dep = picolibc_proj.get_variable('picolibc_dep')

elf2hunk_proj = subproject('elf2hunk')
elf2hunk = elf2hunk_proj.get_variable('elf2hunk')

# Optional: amitools' xdftool packages a hunk into a bootable floppy.
xdftool = find_program('xdftool', required: false)
mkbootadf = files('tools/mkbootadf.sh')

subdir('amigaos')
subdir('helloworld')
