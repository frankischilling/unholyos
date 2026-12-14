# Scheduled ToTheFront frames

The existing `--to-the-front` test can observe scheduled screen updates
during the first turn of the original game. `SCHEDULED_FRAMES=1` records
normal gameplay; `SCHEDULED_LOS=1` holds Shift with the pointer at
(320,240) to draw the line-of-sight overlay. The observer waits until
the game owns the draw callback, has focus and has no popup. For the
line-of-sight case it also waits until Shift is held. After eight warm-up
frames, it records 91 consecutive final screen callbacks, including the
refresh-start times and update counts. The test releases Shift after the
sample, retains the existing artillery and infantry checks, and restores
the previous final-screen callback when the game exits.

`Apps/ToTheFront/TTFDraw.HC::DrawIt` erases the underlying text, blits
the terrain, flood-fills the cursor hex and draws the units. With Shift
held it calculates visibility for the selected hex and draws four lines
per hidden hex. The test uses the original game with seed 12345 and two
human players. The original HolyC and runtime are unchanged.

## Measurements

The runtime revision is `0049754170d1d67a6b94113acc03fce9b22100b0`.
QEMU 8.2.2, `pc`, `qemu64`, one vCPU, 512 MiB RAM, real-time RTC;
GCC 13.3.0 and Clang 20.1.2. Builds ran on host CPUs 0-13 and timings
ran sequentially on CPU 14. The reference checkout is
`c26482bb6ad3f80106d28504ec5db3c6a360732c`; the pinned DVD SHA-256 is
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.

| Workload | Guest | FPS | Frame p50 ms | Frame p95 ms | Max ms | >50 ms | Work p50 ms | Work p95 ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| First turn | GCC | 30.04 | 33.44 | 38.97 | 43.77 | 0 | 9.80 | 17.05 |
| First turn | Clang | 30.08 | 33.77 | 40.13 | 45.91 | 0 | 10.80 | 19.81 |
| First turn | Stock | 30.02 | 33.24 | 39.61 | 42.79 | 0 | 8.08 | 16.14 |
| Line of sight | GCC | 29.97 | 33.14 | 41.04 | 60.72 | 1 | 19.74 | 29.24 |
| Line of sight | Clang | 30.00 | 33.37 | 42.36 | 47.95 | 0 | 19.19 | 27.98 |
| Line of sight | Stock | 29.55 | 33.74 | 45.81 | 55.60 | 3 | 24.06 | 36.13 |

All six runs passed the full game test. Each captured
terrain bitmap is 640 by 464 pixels, with FNV-1a `88DABE733466F129` and
SHA-256 `e6db0435218adae09bbb49356d894010cfe0f84cd6124daae356f9741dfccb23`.
They matched byte for byte. The test verifies 32 units per player,
artillery orders, phase changes, infantry movement, pointer tracking
and restoration of the task. The saved line-of-sight screenshots include
time-dependent text and sprites; no whole-screen pixel equality is
claimed. The pre-presentation intervals measure guest screen work,
not physical scan-out. Shared host activity can affect frame cadence.
All three guests sustained approximately 30 FPS in both workloads. The
native line-of-sight work intervals were shorter than stock in these
samples. The measurements did not establish a scheduled frame-rate
deficit that warranted a runtime optimization.

## Reproduction

```sh
taskset -c 0-13 make -j6 BUILD=build/gcc build/gcc/unholyos-probes.iso build/gcc/Linux/TestBoot
taskset -c 0-13 make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 \
  build/clang/unholyos-probes.iso build/clang/Linux/TestBoot
SCHEDULED_LOS=1 taskset -c 14 build/gcc/Linux/TestBoot --to-the-front \
  qemu-system-x86_64 build/gcc/unholyos-probes.iso build/gcc-ttf-los
SCHEDULED_LOS=1 taskset -c 14 build/clang/Linux/TestBoot --to-the-front \
  qemu-system-x86_64 build/clang/unholyos-probes.iso build/clang-ttf-los
SCHEDULED_LOS=1 taskset -c 14 build/gcc/Linux/TestBoot --to-the-front-reference \
  qemu-system-x86_64 /path/to/TempleOS.iso build/stock-ttf-los
```

Use `SCHEDULED_FRAMES=1` instead of `SCHEDULED_LOS=1` for the normal
first-turn workload. `SCHEDULED_PROFILE=1` enables the optional guest
timer sampler; use it together with `SCHEDULED_LOS=1` to profile the
line-of-sight workload. The unprofiled measurements above do not run
the sampler. Timestamp arrays and captures are retained in each test's
output directory.
