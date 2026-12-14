# Complete RotateTank frames

`Demo/Graphics/RotateTank.HC` renders a transformed, depth-buffered mesh,
refreshes the desktop, and clears its drawing context. The graphics
test verifies the original source bytes, visible animation, completed
refreshes, and two seeded color and depth buffer fingerprints against
the pinned TempleOS DVD.

Set `TANK_FRAME_BENCH=1` to measure complete frames without waiting for
the normal refresh deadline. The test temporarily wraps `Refresh` to
call the original `Refresh(1,TRUE)` and supplies a fixed pose time based
on the completed frame count (approximately 29.97 poses per second).
The original demo still performs every depth reset, matrix transform,
mesh draw, complete desktop refresh and clear. After eight warm-up
frames, the guest measures the elapsed time for 128 more completed
frames and reports the number of window-manager updates. The wrapper
and pose-time macro are removed after the demo exits. The timing
measures forced refresh throughput. For scheduled display FPS, use
the normal refresh policy.
The default test continues to exercise the normal refresh policy and
the separate mesh and buffer-fill probes.

In benchmark and profile mode, `TestBoot` uploads
`Linux/Fixtures/WindowRefreshBench.HC` to a guest buffer on both
systems and checks every byte before running the probe. This keeps
the timer setup and macro cleanup independent of terminal line wrapping.
The probe returns the addresses of the timing results and frame count
together. The host checks that both macros were removed, that `Refresh`
has its original address and that both seeded poses still match.

`TANK_FRAME_PROFILE=1` also starts the guest profiler after warm-up and
stops it at the end of the same 128-frame interval. The captured
`tank-frame-profile.bin` contains little-endian 64-bit sampled instruction
addresses. Use `nm -n -C` and `objdump -d` on the matching kernel ELF to
attribute kernel samples.

## Rejected checked callback experiment

The wallpaper, task drawing, ODE, and final screen callbacks in
`Adam/Gr/GrScrn.UCPP` enter HolyC through checked call bridges. They save
an exception frame so that a callback can throw without leaving the
window manager's state inconsistent. In the baseline GCC profile,
120 of 1,543 samples landed on the `REP MOVSB` in `SysTryCpp`.
The same instruction was responsible for nearly all of the 122
samples in that function.

`CExcept` in the reference `Kernel/KernelA.HH` contains two queue links
followed by 13 consecutive 64-bit handler addresses, stack/frame
pointers, flags, and registers. An experimental `SysTryCpp` implementation
copied those 13 words with `REP MOVSQ` before publishing the queue links,
changing only the granularity of the private state copy.

On the GCC candidate the new instruction received 16 of 1,597 samples,
and `SysTryCpp` received 21 samples in total. The copy's sample share
fell from 7.78% to 1.00%. That sample reduction did not translate into
improved complete-frame timings. The experimental implementation was
rejected; production `SysTryCpp` remains unchanged. The benchmark is
retained to evaluate future rendering and scheduling changes.

## Reproduce

The measurements used main `ae420e0fe0d4a8847023c1941b8fcd8afe38a0b6`,
GCC 13.3.0, Clang 20.1.2, and QEMU 8.2.2 on `pc`, `qemu64`, one CPU,
512 MiB RAM, and real-time RTC. Native baseline and candidate runs were
pinned to host CPU 14; the stock DVD retry used CPU 16. The pinned
TempleOS checkout is `c26482bb6ad3f80106d28504ec5db3c6a360732c` and
DVD SHA-256 is `3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.

```sh
make -j6 BUILD=build/gcc build/gcc/unholyos.iso build/gcc/Linux/TestBoot
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 \
  build/clang/unholyos.iso build/clang/Linux/TestBoot
TANK_FRAME_BENCH=1 taskset -c 14 build/gcc/Linux/TestBoot --rotate-tank \
  qemu-system-x86_64 build/gcc/unholyos.iso build/gcc-complete-frames
TANK_FRAME_PROFILE=1 taskset -c 14 build/gcc/Linux/TestBoot --rotate-tank \
  qemu-system-x86_64 build/gcc/unholyos.iso build/gcc-frame-profile
TANK_FRAME_BENCH=1 taskset -c 14 build/clang/Linux/TestBoot --rotate-tank \
  qemu-system-x86_64 build/clang/unholyos.iso build/clang-complete-frames
TANK_FRAME_BENCH=1 taskset -c 16 build/gcc/Linux/TestBoot --rotate-tank-reference \
  qemu-system-x86_64 /path/to/TempleOS.iso build/stock-complete-frames
```

Unprofiled complete-frame timings (microseconds for 128 updates):

| Compiler | Baseline, first | Experiment, first | Baseline, repeat | Experiment, repeat |
| --- | ---: | ---: | ---: | ---: |
| GCC | 1,655,395 | 2,455,898 | 2,088,523 | 2,315,629 |
| Clang | 1,643,532 | 2,102,293 | 1,907,106 | 2,196,305 |

The stock DVD took 5,551,826 us for 128 updates in the first completed
measurement and 4,090,066 us in the final benchmark-only mode.
The retained baseline kernels took 2,146,342 us (GCC, CPU 4) and
2,107,434 us (Clang, CPU 10) in the final benchmark-only validation.
Every measured run
matched both seeded raster and depth fingerprints. The first stock
benchmark completed the full-frame and seeded checks but timed out
later in the unrelated terminal fill-probe setup. The opt-in mode now
ends after the full-frame and seeded checks, leaving the original
default test's mesh and fill regressions unchanged. Native
normal-policy animation tests passed for both experimental compiler
builds, including the separate mesh, padded color fill, depth reset,
and odd-row reset checks. The host was shared with other tests and
timings varied substantially; there is no demonstrated whole-frame
performance improvement.

During the rejected experiment, a strengthened JIT and AOT
`TryProbe.HC` fixture checked nested saved handler addresses, stack and
frame pointers, interrupt flags, and queue links. Both compilers passed
`test-boot-startup-512` and the three
window exception regressions `test-window-border-unwind`,
`test-window-doc-release-unwind`, and `test-window-grab-unwind`.
The experimental fixture change was also reverted.
