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

# Built for a 68000 (the cross file says -m68000), a program needs libgcc's
# __mulsi3 and friends -- the assembler versions, 68000 instructions only --
# for 32-bit multiply and divide, which a 68000 does not have. The link is
# partial (-r): elf2hunk resolves nothing, so everything must be in.
amigaos_libgcc = run_command(meson.get_compiler('c'), '-m68000',
                             '-print-libgcc-file-name', check: true).stdout().strip()
amigaos_link_args = [ '-nostdlib', '-r', amigaos_libgcc ]

subdir('amigaos')

# tools/check-060.sh ELF: fails if the program holds an integer instruction
# a 68060 traps on without 68060.library -- a meson test() for a program
# meant to run from a floppy boot. tools/mkadf.py writes a bootable 880K FFS
# floppy with no other tools.
amigaos_check060 = find_program('tools/check-060.sh')
amigaos_mkadf = files('tools/mkadf.py')
subdir('helloworld')
