# Solid line drawing

The stock `Demo/Graphics/Lines.HC` calls `GrLine` on a window device
context. Previously only offscreen axis-aligned lines used the native
solid path; the remaining calls used the loaded HolyC pixel callback.
`GrLineSolidWalk` follows `Adam/Gr/GrMath.HC::Line` at reference
`c26482bb6ad3f80106d28504ec5db3c6a360732c` for clipped, unbrushed,
unit-step 2D lines. It writes each distinct 32.32 sample and the exact
endpoint when truncation misses it. Window coverage still follows
`Adam/Gr/GrPrimatives.HC::GrLinePlot0`.

The `--lines-demo` test runs the original demo, checks that it draws,
exits and clears its bitmap, then runs `DiagonalLineProbe.HC`. The
separate fixture draws 128 batches of 64 solid lines in different
directions, recording elapsed guest microseconds and full raster hashes.
It checks clipping, depth preservation, XOR endpoints, extents, dither,
window coordinates and covered pixels. The stock demo itself contains a
sleep; these are drawing-stage timings rather than display FPS.

Measured on QEMU 8.2.2, PC machine, qemu64 CPU, one vCPU and 512 MiB,
with the test process and VM pinned to host logical CPU 14. The baseline
uses `c43ad6dfa142674fa1fc29c474f9029f08ef29c7`, with only the test fixture
and driver added. GCC 13.3.0 and Clang 20.1.2 use the normal build flags.

| Guest | Offscreen microseconds | Window microseconds |
| --- | ---: | ---: |
| Pinned TempleOS DVD | 2370067 | 2439890 |
| Pinned TempleOS DVD, extended checks | 2128169 | 1931416 |
| Baseline GCC | 965290 | 1045448 |
| Baseline Clang | 889765 | 927298 |
| Optimized GCC, initial run | 356800 | 346927 |
| Optimized GCC, extended checks | 674840 | 657584 |
| Optimized Clang, extended checks | 189308 | 190656 |

Every measured run produced offscreen hash `9E6D9B3BF9562AD1` and window
hash `76BFB251E30AFEE2`. These are individual samples on a shared host,
not stable frame-rate guarantees. The extended checks use the same timed
loops, with additional untimed XOR and window assertions.

Build and run from the repository root:

```sh
make -j6 BUILD=build/gcc build/gcc/unholyos-probes.iso build/gcc/Linux/TestBoot
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 \
  build/clang/unholyos-probes.iso build/clang/Linux/TestBoot
taskset -c 14 build/gcc/Linux/TestBoot --lines-demo qemu-system-x86_64 \
  build/gcc/unholyos-probes.iso build/gcc-lines
taskset -c 14 build/clang/Linux/TestBoot --lines-demo qemu-system-x86_64 \
  build/clang/unholyos-probes.iso build/clang-lines
taskset -c 14 build/gcc/Linux/TestBoot --lines-demo-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/reference-lines
```

The reference DVD SHA-256 is
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
