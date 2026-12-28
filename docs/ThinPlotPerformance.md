# Thin 3D point rendering

`Adam/Gr/GrPrimatives.HC::GrPlot3` sets the current depth even if
`GrPlot1` clips a point. For a thin unbrushed point without a
transformation or symmetry, `GrPlot1` clips against the bitmap and
calls `GrPlot0`. The latter applies the selected raster operation.

The native `GrPlot3Cpp` handles the ordinary offscreen EQU, MONO and
XOR cases directly. It retains the return value, color, current depth
and padded bitmap layout. Screen coverage, brush, depth buffer, dither,
transformation, symmetry, extent recording, nearest-point and disabled
drawing cases still follow the general path.

Native arrow, curve and sprite routines call this function. The
separately loaded original HolyC graphics implementation is unchanged.

## Verification

Reference: `c26482bb6ad3f80106d28504ec5db3c6a360732c`.
Stock DVD SHA-256:
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
Baseline: `76db90d72eb970101583e8624803c3955d7e6189`.
GCC 13.3.0, Clang 20.1.2, QEMU 8.2.2, `pc`, `qemu64`, one vCPU,
512 MiB RAM, real-time RTC, host CPU 14.

```sh
taskset -c 14 make -j1 BUILD=/tmp/w3-1936-base-gcc CXX="ccache g++" \
  HOSTCXX="ccache g++" /tmp/w3-1936-base-gcc/unholyos-probes.iso \
  /tmp/w3-1936-base-gcc/Linux/TestBoot
taskset -c 14 make -j1 BUILD=/tmp/w3-1936-candidate-clang CXX="ccache clang++-20" \
  HOSTCXX="ccache clang++-20" /tmp/w3-1936-candidate-clang/unholyos-probes.iso \
  /tmp/w3-1936-candidate-clang/Linux/TestBoot
THIN_PLOT_BENCH=1 THIN_LINE3_BENCH=1 taskset -c 14 /tmp/w3-1936-base-gcc/Linux/TestBoot --horizontal-lines \
  qemu-system-x86_64 /tmp/w3-1936-baseline-gcc.iso /tmp/w3-1936-baseline-gcc-b
THIN_PLOT_BENCH=1 taskset -c 14 /tmp/w3-1936-base-gcc/Linux/TestBoot --horizontal-lines \
  qemu-system-x86_64 /tmp/w3-1936-base-gcc/unholyos-probes.iso /tmp/w3-1936-candidate-gcc
THIN_PLOT_BENCH=1 taskset -c 14 /tmp/w3-1936-candidate-clang/Linux/TestBoot --horizontal-lines \
  qemu-system-x86_64 /tmp/w3-1936-candidate-clang/unholyos-probes.iso /tmp/w3-1936-candidate-clang-capture
THIN_PLOT_BENCH=1 taskset -c 14 /tmp/w3-1936-base-gcc/Linux/TestBoot --horizontal-lines-reference \
  qemu-system-x86_64 /tmp/unholy-worker3-801-stock.iso /tmp/w3-1936-stock
taskset -c 14 make -j1 BUILD=/tmp/w3-1936-base-gcc CXX="ccache g++" \
  HOSTCXX="ccache g++" test-thin-plot
THIN_PLOT_BENCH=1 taskset -c 14 /tmp/w3-1936-base-gcc/Linux/TestBoot --horizontal-lines \
  qemu-system-x86_64 /tmp/w3-1936-baseline-gcc.iso /tmp/w3-1936-baseline-gcc-reverse
```

`ThinPlotBench.HC` uses [KernelImageEntry.HC](../Linux/Fixtures/KernelImageEntry.HC)
to find the original `GrPlot3` entry in the kernel patch table. Stock
TempleOS uses the public HolyC function. The driver checks that
selection, return counts and reference raster hashes. The fixture
runs a warm-up and five timed samples of 65,536 calls per mode with
mixed EQU, MONO and XOR. The third mode uses depth and checkerboard
dithering. It also checks clipping, final Z, extent recording without
drawing, depth rejection and repeatability. `make test-thin-plot`
runs the correctness checks without imposing a timing threshold.
Both GCC pairs and the Clang candidate matched all four stock buffers
and the uploaded fixture byte for byte, with 65,536 successful calls
in each mode.

Stock raster SHA-256 values:

| Buffer | SHA-256 |
| --- | --- |
| Ordinary | `45ea7f6132dc74dd1f2a4f8d43bd3a0b6dfe406f13411f515589d547f8682368` |
| Clipped | `922a0322cf6b7831afd1f5b4b013aecb01638848f688dce006192305e3ee3708` |
| Depth/dither color | `6017d78671a6e462cc802f7a3e313a4d047b6da046bacd05209bfa99ce78a05c` |
| Depth/dither depth | `62ef486fae072d285fbb81b265bba67a3ce4f0cdc129d956d6349dee253afacc` |

Median guest elapsed microseconds per 65,536 calls:

| Boot | Ordinary | Clipped | Depth/dither |
| --- | ---: | ---: | ---: |
| GCC baseline | 129960 | 131176 | 150092 |
| GCC candidate | 89052 | 79656 | 125226 |
| GCC candidate (reverse order) | 76510 | 88069 | 122645 |
| GCC baseline (reverse order) | 121866 | 124313 | 141313 |
| Clang candidate | 134323 | 141198 | 184280 |
| Stock DVD | 28191 | 23942 | 22226 |

The GCC ordinary and clipped medians fell by 31.5% and 39.3%.
The unchanged depth/dither path also ran 16.6% faster on the shared
host. Relative to that control, the ordinary median ratio fell from
0.866 to 0.711 and the clipped ratio fell from 0.874 to 0.636.
Repeating the GCC pair in reverse order yielded reductions of 37.2%
and 29.2%, with a 13.2% improvement in the unchanged control.
Relative to that control, the ordinary ratio fell from 0.862 to
0.624 and the clipped ratio from 0.880 to 0.718. There is no Clang
baseline timing in this comparison.
These are native point microbenchmarks, not whole-application frame
rates. Stock's public HolyC function remains faster in this workload.
