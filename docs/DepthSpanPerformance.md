# Probability-dither depth spans

The reference `Adam/Gr/GrBitMap.HC` functions `GrHLine` and `GrVLine`
consume one random sample before drawing and another after each position,
including pixels rejected by the depth test. `Kernel/KMathB.HC` defines the
task-local random sequence and its optional timer mix.

For offscreen or explicitly on-top EQU and MONO spans, `GrSpan` now calls
`GrProbabilityDepthSpan` in `Adam/Gr/GrBitMap.asm`. The loop keeps the raster
pointers, depth slope and random constants in registers. It uses the same
`RAND_STEP` macro as the native `RandU16` entry points, storing the task seed
on every sample and reading the timer in timer mode. The existing clipping
and general window coverage paths remain in C++.

## Measurements

Reference checkout: `c26482bb6ad3f80106d28504ec5db3c6a360732c`.
UnholyOS baseline: `8320edc3c9d65d43de9f36369d4666d27e44ad15`.
Reference DVD SHA-256:
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.

QEMU 8.2.2, PC machine, qemu64 CPU, one vCPU and 512 MiB, headless test
driver on WSL. The first GCC baseline and candidate runs used host CPU 8;
the second pairs used CPU 10. Times below are guest microseconds for
64 seeded renders, including the same preparation in each corresponding
test. Host scheduling and emulation overhead vary between runs.

| Workload | GCC baseline | GCC candidate | Reduction |
| --- | ---: | ---: | ---: |
| RotateTank, first pair | 213490 | 137375 | 35.7% |
| RotateTank, second pair | 222013 | 183673 | 17.3% |
| SpritePlot3D, first pair | 251138 | 154553 | 38.5% |
| SpritePlot3D, second pair | 180997 | 197552 | -9.1% |

The first tank profile collected 3830 samples on the baseline and 2405 on
the candidate. The baseline included 754 samples in `RandU16`; the
candidate collected 557 in the new span loop and none in the separate
`RandU16` leaf. SpritePlot3D collected 1836 and 1193 samples respectively.
The tank improved in both pairs. SpritePlot3D improved in the first pair
but regressed in the second, so its end-to-end speedup is not established.
Both animated demos remained near their approximately 30 Hz refresh limit.

The pinned stock DVD rendered the tank in 668523 us and SpritePlot3D in
780314 us. Both stock tank poses and both SpritePlot3D color frames matched.
The repeated SpritePlot3D depth hash is `d76ef2c651446f56`; the test now
checks it along with the existing color hashes. GCC baseline and candidate
timed color and depth buffers were also compared byte for byte. The stock
tank run timed out subsequently in the existing `TankFillProbe` terminal
command, after completing its mesh checks and timed renders.

The expanded horizontal-lines probe passed on GCC, Clang and the stock
DVD, including timer-mode drawing. The final Clang candidate also matched
both tank poses (146049 us for 64 renders) and the SpritePlot3D color and
depth checks (189460 us for 64 renders).

## Reproduction

Run from the repository root, using separate build and evidence directories
for the baseline and candidate. The following commands show the candidate
run; repeat against the baseline ISO with the candidate test driver for
identical measurement code.

```sh
make -j6 BUILD=/tmp/depth-span-gcc \
  /tmp/depth-span-gcc/unholyos.iso /tmp/depth-span-gcc/unholyos-probes.iso \
  /tmp/depth-span-gcc/Linux/TestBoot
make -j6 CXX=clang++-20 BUILD=/tmp/depth-span-clang \
  /tmp/depth-span-clang/unholyos.iso /tmp/depth-span-clang/Linux/TestBoot

TANK_PROFILE=1 taskset -c 8 /tmp/depth-span-gcc/Linux/TestBoot \
  --rotate-tank qemu-system-x86_64 /tmp/depth-span-gcc/unholyos.iso \
  /tmp/depth-span-gcc/tank
SPRITE3D_PROFILE=1 taskset -c 8 /tmp/depth-span-gcc/Linux/TestBoot \
  --sprite-plot-3d qemu-system-x86_64 /tmp/depth-span-gcc/unholyos.iso \
  /tmp/depth-span-gcc/sprite
/tmp/depth-span-gcc/Linux/TestBoot --horizontal-lines \
  qemu-system-x86_64 /tmp/depth-span-gcc/unholyos-probes.iso \
  /tmp/depth-span-gcc/lines
```

Use `--rotate-tank-reference`, `--sprite-plot-3d-reference` and
`--horizontal-lines-reference` with the pinned DVD instead of the native
ISO. The expanded line fixture checks reversed and clipped spans, depth
rejections, one-pixel spans, row padding, probability boundaries, final
seed state, and timer-mode drawing at probability 65536.
