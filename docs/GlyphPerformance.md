# Raster text

`GrPutCharCpp` follows Terry A. Davis's `Adam/Gr/GrBitMap.HC::GrPutChar` at
`c26482bb6ad3f80106d28504ec5db3c6a360732c`. A complete offscreen glyph
can skip clipping when the context tracks neither extents nor the nearest
point. Clipped glyphs still report their visible bounds. Collision counts
use the original column order, including in covered windows.

Offscreen and on-top destinations can skip the coverage test for each row.
An aligned glyph with all eight columns visible reads one font byte per
row. Split glyphs draw the leading cell first and read a little-endian
word at each step, as the reference does. At the ends of the font the
reader uses separate bytes so it stays within the 256 glyphs. Both paths
use the live font, ink and mask tables, including the mask at index zero.
XOR toggles all selected bits when the ink mask is nonzero.

`make test-ink-native` uses the ordinary HolyC function names and checks
their addresses against the kernel exports. It exercises all 256 characters,
clipping, window coverage, 2D and 3D text, zero to eight format arguments,
boxes, diamonds, arrows and both mouse cursors. Each guest records 24
groups of 32 cases and times three separate workloads. The result file
excludes timings and addresses.

```sh
make -j6 test-ink-native test-glyphs
build/Linux/TestBoot --ink-native-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/ink-stock
cmp build/ink-stock/ink.bin build/ink-native/ink.bin
```

## Original aligned glyph benchmark

Baseline: 170675716f95bce5c39e3d10d05c5a48156c4ec9. GCC 13.3.0, Clang 20.1.2, QEMU 8.2.2, PC machine, qemu64, one vCPU, 512 MiB RAM, real-time RTC, host CPU 14. Stock ISO SHA-256: 3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b.

    taskset -c 14 make -j2 BUILD=/tmp/glyph-gcc /tmp/glyph-gcc/unholyos-probes.iso /tmp/glyph-gcc/Linux/TestBoot
    taskset -c 14 make -j2 BUILD=/tmp/glyph-clang CXX=clang++-20 HOSTCXX=clang++-20 /tmp/glyph-clang/unholyos-probes.iso /tmp/glyph-clang/Linux/TestBoot
    GLYPH_BENCH=1 taskset -c 14 /tmp/glyph-gcc/Linux/TestBoot --screen-compose qemu-system-x86_64 /tmp/glyph-gcc/unholyos-probes.iso /tmp/glyph-capture
    GLYPH_BENCH=1 taskset -c 14 /tmp/glyph-gcc/Linux/TestBoot --screen-compose-reference qemu-system-x86_64 /path/to/TempleOS.iso /tmp/glyph-stock

The same uploaded fixture explicitly selects the native export on UnholyOS and the original function on stock. The driver checks that selection, raster hashes and counts. It runs a warm-up and five timed samples of 32,768 calls per mode with mixed EQU, MONO and XOR, then checks the entire padded raster against the warm-up. Separate checks exercise modified public font, mask and ink tables, zero-ink XOR and top clipping. An initial benchmark of the ordinary public call was discarded because it did not establish that the native path was running.

`make test-glyphs` runs the same correctness checks as part of `make test`. Timing is recorded without imposing host-dependent limits.

The final fixture passed on GCC baseline, GCC candidate, Clang candidate and stock. Each of the three 14,976-byte raster buffers and the uploaded fixture matched stock byte for byte.

| Mode | Raster SHA-256 |
| --- | --- |
| Aligned | 6d1e88d289e72a72062817a4c0f0558a4ecb199bf2e6eb59059266c5f0fb7b2f |
| Unaligned | 09e01cb0cc18bffb65daccc858dfc80cdc52a66e2e5ee42dd2bbf37e69f4fb93 |
| Clipped | 3436761cbbcdb7bc86a809587aa8e3e9bc5f5bd08674d476c2b9d3e3b690881a |

Median elapsed microseconds for 32,768 calls:

| Run | Aligned | Unaligned | Clipped |
| --- | ---: | ---: | ---: |
| First GCC baseline | 34,519 | 55,416 | 55,755 |
| First GCC candidate | 18,927 | 49,387 | 51,954 |
| First stock | 15,245 | 20,757 | 21,274 |
| Reverse GCC candidate | 16,528 | 38,041 | 41,444 |
| Reverse GCC baseline | 52,069 | 78,614 | 80,780 |
| Final stock | 18,800 | 25,965 | 25,101 |
| Clang candidate | 12,362 | 32,807 | 34,041 |

The first pair used the same timed workload before the separate modified-table check was expanded. The reverse pair used the final fixture. Shared host contention also changed the unchanged workloads substantially, so the raw reductions cannot all be attributed to the patch. The aligned-to-unaligned median ratio fell from 0.623 to 0.383 in the first pair and from 0.662 to 0.434 in the reverse pair. These results support a reduction in native aligned glyph cost, but do not measure whole-application frame rate or establish 30/60 FPS.
