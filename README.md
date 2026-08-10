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

## Layout

- `amigaos/` — crt0 + dos.library stdio glue (the runtime)
- `helloworld/` — example
- `subprojects/` — picolibc and elf2hunk

## Notes

The link is relocatable (`-r`) so elf2hunk can turn ELF relocations into
hunk relocs, and PIC is off project-wide (elf2hunk has no GOT support).
