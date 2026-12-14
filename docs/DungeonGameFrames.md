# Scheduled BlackDiamond and DunGen frames

The optional scheduled observer in `Linux/TestDungeonGames.hpp` measures
the existing window manager's refresh cadence while running the original
`Demo/Games/BlackDiamond.HC` and `Demo/Games/DunGen.HC`. It uses the same
91 timestamps and consecutive update counters as [ScheduledFrames.md](ScheduledFrames.md).
BlackDiamond continues scrolling and accepts movement; DunGen is sampled
before the first movement. Neither game nor the refresh policy is changed.
The packaged game files are the unchanged expanded DVD payloads documented
in [OSTestSuite.md](OSTestSuite.md), rather than the Git checkout variants.

The tests retain the game-state and VGA world-color checks. BlackDiamond's
128 sorted obstacle heights have stock FNV-1a hash `31152E0527E10699`;
DunGen's 34 by 26 tile map has hash `CE36A7DC29BD67D6`. Both tests check
movement, score saving, task restoration, and the restored final-screen
callback. DunGen also checks attacking and restarting. These checks do
not establish byte-for-byte parity of the animated VGA frames: the games
depend on time and independently scheduled updates.

## Reproduction

The runtime revision is `84f0d59ead03e832747a7aca5cdc8da7914d561f`.
Reference source: `c26482bb6ad3f80106d28504ec5db3c6a360732c`.
The stock DVD SHA-256 is
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
Build and test with GCC 13.3.0, Clang 20.1.2, and QEMU 8.2.2 (`pc`,
`qemu64`, one vCPU, 512 MiB RAM, real-time RTC), as in ScheduledFrames.md.
Run each sample sequentially on CPU 14. Other work on the shared host
can affect individual intervals.

```sh
make -j6 BUILD=build/gcc build/gcc/unholyos-probes.iso build/gcc/Linux/TestBoot
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 \
  build/clang/unholyos-probes.iso build/clang/Linux/TestBoot
SCHEDULED_FRAMES=1 taskset -c 14 build/gcc/Linux/TestBoot --black-diamond \
  qemu-system-x86_64 build/gcc/unholyos-probes.iso build/gcc-black-diamond
SCHEDULED_FRAMES=1 taskset -c 14 build/clang/Linux/TestBoot --black-diamond \
  qemu-system-x86_64 build/clang/unholyos-probes.iso build/clang-black-diamond
SCHEDULED_FRAMES=1 taskset -c 14 build/gcc/Linux/TestBoot --black-diamond-reference \
  qemu-system-x86_64 /path/to/TempleOS.iso build/stock-black-diamond
```

Replace `black-diamond` with `dun-gen` for the corresponding DunGen
measurements. `SCHEDULED_PROFILE=1` additionally collects the sampled
instruction pointers in `<game>-profile.bin`. Ordinary tests do not
install the observer.

## Unprofiled measurements

| Game | Guest | FPS | Frame p50 ms | Frame p95 ms | Max ms | Intervals >50 ms | Work p50 ms | Work p95 ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| BlackDiamond | GCC | 30.01 | 33.09 | 42.68 | 58.02 | 1 | 21.62 | 30.95 |
| BlackDiamond | Clang | 29.96 | 33.46 | 39.98 | 43.43 | 0 | 18.26 | 26.52 |
| BlackDiamond | Stock | 29.89 | 33.87 | 38.51 | 43.14 | 0 | 17.22 | 23.13 |
| DunGen | GCC | 29.91 | 33.68 | 38.70 | 39.26 | 0 | 3.27 | 9.62 |
| DunGen | Clang | 30.00 | 33.36 | 43.47 | 48.70 | 0 | 3.43 | 10.22 |
| DunGen | Stock | 29.57 | 34.20 | 43.46 | 80.72 | 1 | 9.81 | 22.86 |

An earlier unprofiled stock BlackDiamond run reached 27.44 FPS,
with frame p95 48.40 ms, work p95 39.78 ms, and three intervals over
50 ms. The final sequence shows that all tested native BlackDiamond
and DunGen samples maintain approximately 30 FPS; the work intervals
vary across runs. No comparative speedup is claimed.

All six runs passed. The obstacle and map captures matched byte for
byte on GCC, Clang, and stock, with SHA-256 values
`c1a37c97bd71d5cce0edf82386484c572734f1d8046c7848e998cabaf018f8f7`
and `c73242b7c2540ed52ba4da813da57674c76a3035811e03c1d06c1aee180132ed`,
respectively.

## Profile observations

The preliminary GCC BlackDiamond sample reached 30.06 FPS, with frame
p95 38.98 ms, pre-presentation work p95 25.01 ms and no interval over
50 ms. Of 2,723 sampled instruction pointers, 1,030 landed at `SYS_IDLE_PT`;
243 landed at two adjacent instructions in `GrUpdateVGAWords`. The
unresolved JIT addresses are not assigned to functions here.

The GCC DunGen profile reached 29.85 FPS, with frame p95 41.51 ms, work
p95 15.17 ms, and two intervals over 50 ms. Of 2,595 samples, 1,722 were
at one instruction in `GetMsgCpp` and 275 at one in `ScanMsgCpp`. This
sample is dominated by message polling, rather than a measured graphics
bottleneck. No runtime optimization was justified by these profiles.
