# Thin 3D lines

In `Adam/Gr/GrPrimatives.HC::GrLine3`, the pinned TempleOS implementation
transforms and optionally reflects the endpoints before drawing a thin,
unbrushed, unit-step line without a depth buffer. That branch clips the
line and calls `Line` with `GrLinePlot0` and zero Z coordinates, as in
`GrLine`.

The native `GrLine3Pass` now tries the existing `GrLineSolidCpp` after
transformation and reflection. The latter rejects unsupported raster
operations, dither, extent recording, nearest-point searches, and
disabled drawing. Rejected calls still use the original clipped pixel
walk. Brush, depth-buffer, thickness, and step handling are unchanged.

`ThinLine3Bench.HC` looks up `GrLine3` in the kernel patch table with
[KernelImageEntry.HC](../Linux/Fixtures/KernelImageEntry.HC). Stock
TempleOS uses its public HolyC function. The fixture checks a
custom transform callback, symmetry and mirror-only drawing, clipping,
XOR, dither, and extent recording without drawing. Three modes draw
4,096 lines per timed sample: offscreen axis-aligned lines, offscreen
diagonal lines, and diagonal lines through a checkerboard window
coverage table. Each mode includes reversed endpoints and clipping,
and EQU and XOR raster operations. Three timed samples must reproduce
the warm-up's complete 128-by-117 padded raster, count and final Z.
The host captures each raster and checks the stock hash and count.
`make test-thin-line3` runs those checks as part of the test suite;
the elapsed times are reported without imposing a host-dependent limit.

Reference checkout: `c26482bb6ad3f80106d28504ec5db3c6a360732c`.
Stock DVD SHA-256:
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
GCC 13.3.0, Clang 20.1.2, QEMU 8.2.2, `pc`, `qemu64`, one vCPU,
512 MiB RAM, real-time RTC. The runs were sequential on CPU 14 of
a shared WSL host; other host activity was not isolated.

```sh
make -j4 BUILD=build/gcc build/gcc/unholyos-probes.iso build/gcc/Linux/TestBoot
make -j4 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 \
  build/clang/unholyos-probes.iso build/clang/Linux/TestBoot
THIN_LINE3_BENCH=1 taskset -c 14 build/gcc/Linux/TestBoot --horizontal-lines \
  qemu-system-x86_64 /path/to/baseline.iso build/line3-baseline-a
THIN_LINE3_BENCH=1 taskset -c 14 build/gcc/Linux/TestBoot --horizontal-lines \
  qemu-system-x86_64 build/gcc/unholyos-probes.iso build/line3-candidate-a
# Repeat in reverse order with separate capture directories.
THIN_LINE3_BENCH=1 taskset -c 14 build/clang/Linux/TestBoot --horizontal-lines \
  qemu-system-x86_64 build/clang/unholyos-probes.iso build/line3-clang
THIN_LINE3_BENCH=1 taskset -c 14 build/gcc/Linux/TestBoot --horizontal-lines-reference \
  qemu-system-x86_64 /path/to/TOS_Distro.ISO build/line3-stock
```

The GCC baseline was `cfa75546bf50f2e85ab7aad80a55cbf73a462fa7`.
Medians of three guest timing samples (microseconds per 4,096 calls):

| Boot | Axis | Diagonal | Covered window |
| --- | ---: | ---: | ---: |
| Baseline A | 47975 | 63991 | 71227 |
| Candidate A | 5995 | 35293 | 40844 |
| Candidate B | 5405 | 32300 | 42828 |
| Baseline B | 56782 | 86269 | 74500 |
| Clang candidate | 4667 | 21753 | 32971 |
| Stock DVD | 90728 | 145577 | 137308 |

The GCC pairs reduced axis drawing time by 87.5% and 90.5%, diagonal
time by 44.8% and 62.6%, and covered-window time by 42.7% and 42.5%.
All four GCC captures and the Clang capture matched the stock's three
complete rasters and uploaded source bytes. The accepted line counts were 3,670, 4,096,
and 4,096. These timings isolate the native drawing routine; they do
not measure a game's frame rate or performance of the separately
loaded HolyC implementation.

| Mode | Raster SHA-256 |
| --- | --- |
| Axis | `c3ef30ed7cce96efa7b05eedd4b7df474c6cdda356a69b99dc59e727fa18a574` |
| Diagonal | `e3c97f5d444d3bd5279ff5e745322022a0409bca028b8960b45bcc2269b8b650` |
| Covered | `9206450944db438063ee49379616b282406fa27f698ea2b55e494de3f1c0e234` |
