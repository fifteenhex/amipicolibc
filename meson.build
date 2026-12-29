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

# Built for a 68000 (the cross file says -m68000), a program needs helpers
# for the multiplies, divides and 64-bit shifts a 68000 does not have.
# They come from nolibgcc (subprojects/nolibgcc, a submodule: github
# fifteenhex/nolibgcc), not libgcc: the toolchain's libgcc is its 68020
# build, and its 64-bit divide and multiply trap on a 68060 without
# 68060.library. The archive goes in amigaos_link_args, which meson puts
# after every library, because picolibc's libc.a needs it and an archive
# is searched once; amigaos_link_with has it too, so it is built first.
# The link is partial (-r): elf2hunk resolves nothing. A project using
# amipicolibc as a subproject links subprojects/nolibgcc to this one's, as
# it does picolibc and elf2hunk: meson looks for every subproject at the
# top level.
# No -mpcrel: an R_68K_PC16 between objects is a relocation elf2hunk
# cannot put in a hunk.
amigaos_nolibgcc = subproject('nolibgcc', default_options: [ 'm68k_pcrel=false' ]
                             ).get_variable('nolibgcc_lib')
amigaos_link_args = [ '-nostdlib', '-r', amigaos_nolibgcc.full_path() ]

subdir('amigaos')
amigaos_link_with = [ amigaos_glue, amigaos_nolibgcc ]

# tools/check-060.sh ELF: fails if the program holds an integer instruction
# a 68060 traps on without 68060.library -- a meson test() for a program
# meant to run from a floppy boot. tools/mkadf.py writes a bootable 880K FFS
# floppy with no other tools.
amigaos_check060 = find_program('tools/check-060.sh')
amigaos_mkadf = files('tools/mkadf.py')
subdir('helloworld')
