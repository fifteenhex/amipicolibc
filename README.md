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
