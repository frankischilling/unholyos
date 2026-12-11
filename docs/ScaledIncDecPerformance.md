# Scaled register pointer increments

The pinned `Compiler/BackB.HC` functions `ICPreIncDec` and
`ICPostIncDec` call `ICAddSubEctImm` for pointer strides other than one.
`Compiler/BackA.HC` encodes a register decrement as an ADD of the negative
stride. The register operation does not need an accumulator temporary when
the expression result is discarded.

The backend uses the direct register path for unlocked scaled increments and
decrements whose positive stride fits a signed 32-bit immediate. It copies
the old or new register value into the accumulator only when the postfix or
prefix expression result is needed. Unit increments retain the existing INC
and DEC behavior. Memory operands, locked operations and other strides keep
their existing paths.

## Original workload

The unchanged `Demo/MultiCore/MPRadix.HC` sorts one million seeded records.
The original HolyC `QSortU32` partition loop uses pointer increments and
decrements. On the baseline compiler, each discarded stride-four update
used five instructions; with this change each uses one, matching the
reference's `ADD R11,4` and `ADD R10,-4`. The captured `QSortU32` allocation
decreased from 352 to 320 bytes (stock: 256 bytes). Allocation sizes include
allocator rounding and are not exact instruction stream lengths.

Reference checkout: `c26482bb6ad3f80106d28504ec5db3c6a360732c`.
UnholyOS runtime baseline: `e1ea6952e9220015d00788f8fb1da1ab7fcefbd1`.
Reference DVD SHA-256:
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.

The QEMU 8.2.2 PC/qemu64 runs used four vCPUs, 512 MiB and host CPU 14.
The following guest seconds are from the unchanged demo's own timers.

| Run | QSort | QSortU32 | MP Radix QSortU32 |
| --- | ---: | ---: | ---: |
| GCC baseline 1 | 9.243562 | 1.248992 | 0.933669 |
| Stock 1 | 14.968674 | 0.784373 | 1.128207 |
| GCC baseline 2 | 4.707923 | 0.550603 | 0.516584 |
| Stock 2 | 13.307193 | 0.717981 | 1.141895 |
| GCC candidate 1 | 5.675686 | 0.659863 | 0.592390 |
| GCC candidate final | 5.490788 | 0.580790 | 0.510909 |
| Clang candidate final | 4.948147 | 0.568130 | 0.514550 |
| Stock final | 11.912505 | 0.630385 | 0.998008 |

Concurrent host activity caused substantial timing variation. The static
instruction reduction is established; these timings alone do not establish
a reproducible end-to-end speedup.

## Reproduction

```sh
taskset -c 0-13 make -j4 BUILD=build/gcc \
  build/gcc/mp-radix-test.iso build/gcc/Linux/TestBoot
taskset -c 0-13 make -j4 CXX=clang++-20 BUILD=build/clang \
  build/clang/mp-radix-test.iso build/clang/Linux/TestBoot
QSORT_CODE=1 taskset -c 14 build/gcc/Linux/TestBoot \
  --mp-radix qemu-system-x86_64 build/gcc/mp-radix-test.iso build/gcc-radix 4
QSORT_CODE=1 taskset -c 14 build/clang/Linux/TestBoot \
  --mp-radix qemu-system-x86_64 build/clang/mp-radix-test.iso build/clang-radix 4
QSORT_CODE=1 taskset -c 14 build/gcc/Linux/TestBoot \
  --mp-radix-reference qemu-system-x86_64 /path/to/TempleOS.iso build/stock-radix 4
```

`QSORT_CODE=1` saves the original sort and comparator code for disassembly
with `objdump -D -b binary -m i386:x86-64 -Mintel`. The test also checks all
three seeded memory dumps, the generic sort's pivot and comparison trace,
and the scaled pointer fixture's register operations and expression results.
Set `SCALED_INC_DEC_ONLY=1` to run just the latter fixture without repeating
the timed sort. It checks both JIT and AOT results and requires the exact
direct register ADD encodings found in the reference.
