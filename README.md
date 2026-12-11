# amipicolibc

Build native AmigaOS (m68k) programs with the stock Linux cross-compiler
— no vendor toolchain. [picolibc](https://github.com/picolibc/picolibc)
provides the C library; `elf2hunk` (from AROS) converts the ELF to Amiga
hunk format; a small `amigaos/` runtime handles process entry and stdio.

Programs run from both the CLI and Workbench. Verified on an emulated
Amiga 1200 under QEMU.

## Build

Needs `m68k-linux-gnu-gcc`, `meson`, `ninja`.

```sh
git submodule update --init --recursive
meson setup build --cross-file m68k-linux-gnu.txt
ninja -C build
```

`build/helloworld/helloworld` is a ready-to-run hunk executable — copy it
to a Workbench disk and run it from the CLI or by double-clicking.

## Bootable disk images

If [amitools](https://github.com/cnvogelg/amitools)' `xdftool` is on your
`PATH`, the build also emits `build/helloworld/helloworld.adf`, a bootable
880K floppy that runs the program at startup — drop it straight into an
emulator or write it to real media. Without `xdftool` the build just skips
it. `tools/mkbootadf.sh` packages any hunk the same way.

## Running on every Amiga, 68060 included

`m68k-linux-gnu.txt` builds everything, picolibc too, with `-m68000`, so one
binary runs on a 68000 through a 68060. The multiplies, divides and 64-bit
shifts a 68000 does not have come from `subprojects/nolibgcc` (a submodule: the 68000
part of [nolibgcc](https://github.com/fifteenhex/nolibgcc)), not
libgcc: the cross compiler has no 68000 multilib, so its libgcc is 68020
code, and a 68060 traps on its 64-bit `DIVU.L`/`MULU.L` (error `#8000003D`)
unless 68060.library is loaded -- which a floppy boot without SetPatch does
not do. A program links with

    link_args: amigaos_link_args,   # -nostdlib -r, then libnolibgcc.a last
    link_with: amigaos_link_with,   # the runtime and nolibgcc

`amigaos_check060` is `tools/check-060.sh` as a program: `test(..., args:
[elf])` fails the build if an instruction a 68060 does not implement got
in. helloworld has one.

## The hardware: amigahw.h

For a program that takes the machine from AmigaOS for a while and gives it
back (it came out of acct, a chipset compliance test):

- the custom chips and the CIAs by HRM name, `custom_rd16`/`custom_wr16`/
  `custom_wrptr`, `cia_rd`/`cia_wr`, copper instruction macros;
- the beam (`amigahw_beam`, line and colour clock), PAL/NTSC from Agnus,
  Lisa from DENISEID, waits for a line, a frame and the blitter;
- `amigahw_take`/`amigahw_give`: the view off, the blitter owned,
  multitasking, interrupts, DMA and the data cache off, and all of it back;
- a chip RAM pool (`amigahw_chip_alloc`, 64-bit aligned, reset in one go);
- Paula's serial port at 9600 8N1, written directly, with or without the OS;
- the vector base (`amigahw_vbr`) and a trap reporter
  (`amigahw_trap_install`) that sends a crash's vector, frame, the words at
  the PC and the user stack out of the serial port before AmigaOS's
  requester.

`tools/mkadf.py OUT.adf LABEL HOST=AMIGAPATH ...` (`amigaos_mkadf`) writes a
bootable 880K floppy with no other tools.

## Version strings

`AMIGA_VERSTAG("name", "1.0", "14.11.2026");` at file scope (from
`amigaos.h`) gives the program the `$VER:` string that AmigaOS's `Version`
command, the Installer and file managers read.

## Workbench icons

With `libpng` on the build machine the build also emits
`build/helloworld/helloworld.info`, a Workbench icon, and writes it onto
the floppy so the program shows up (and double-clicks to run) on the
desktop. `tools/mkicon` is a host tool that turns any PNG into a WBTOOL
`.info` (mapped to the 4-colour Workbench palette); `tools/default-icon.png`
is the fallback glyph — pass your own PNG to `mkicon` for custom art.

## Layout

- `amigaos/` — crt0 + dos.library stdio glue (the runtime)
- `helloworld/` — example
- `tools/` — `mkbootadf.sh`, hunk → bootable floppy (needs xdftool)
- `subprojects/` — picolibc and elf2hunk

## Notes

The link is relocatable (`-r`) so elf2hunk can turn ELF relocations into
hunk relocs, and PIC is off project-wide (elf2hunk has no GOT support).

The stock `m68k-linux-gnu-gcc` has an alignment bug that can emit
misaligned accesses, which fault on a real 68000 (address error) though
they run fine on the 68020 and up. To build binaries that run on a bare
68000 (e.g. an A500), use a fixed toolchain.
