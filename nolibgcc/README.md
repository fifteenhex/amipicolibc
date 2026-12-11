# nolibgcc (68000 part)

The 68000 helpers of [nolibgcc](https://github.com/fifteenhex/nolibgcc)
(MIT, Daniel Palmer), copied from its commit 46020d8: `__mulsi3`,
`__divsi3`, `__modsi3`, `__udivsi3`, `__umodsi3`, `__muldi3`, `__divdi3`,
`__moddi3`, `__udivdi3`, `__umoddi3`, `__ashldi3`, `__lshrdi3`,
`__ashrdi3`. Kept as files here, as elf2hunk is, so a checkout needs
nothing fetched; take a newer nolibgcc by copying these again.

amipicolibc links them instead of libgcc. The cross compiler has no
68000 multilib, so its libgcc is the 68020 build: its 64-bit divide and
multiply use DIVU.L/MULU.L with 64-bit operands, which a 68060 traps on
without 68060.library (error #8000003D), and those are exactly the ones
a 68000 build calls.
