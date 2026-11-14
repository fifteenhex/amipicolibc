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

# Optional: build a Workbench icon (.info) for each program from a PNG.
# mkicon is a host tool; it needs libpng on the build machine.
png_dep = dependency('libpng', required: false, native: true)
if png_dep.found()
  mkicon = executable('mkicon', 'tools/mkicon.c',
                      native: true, dependencies: png_dep)
  default_icon = files('tools/default-icon.png')
else
  mkicon = disabler()
  default_icon = []
endif

# For AmigaOS programs: the hardening some distributions' compilers turn on
# by default needs abort(), _exit() and getentropy(), which AmigaOS has no
# use for.  picolibc builds itself this way too.
amigaos_c_args = [ '-fno-stack-protector', '-U_FORTIFY_SOURCE' ]

subdir('amigaos')
subdir('helloworld')
