# Scheduled desktop and TreeCheckers frames

The original `Demo/Games/TreeCheckers.HC` draws its map, fills the
background and units, and plots the links on each window-manager
refresh. The desktop case uses 40 lines of fixed terminal text. Neither
workload forces refreshes or changes the refresh deadline.

`Linux/Fixtures/ScheduledFramesProbe.HC` temporarily chains the original
final screen callback. After eight warm-up frames, it records 91
timestamps, refresh-start times, and window update counters. The host
requires consecutive update counters and observes the final update's
completion. The intervals measure the cadence at the final screen
callback; the work interval begins at the window manager's normal
refresh-start timestamp and ends before VGA presentation. This is not
a hardware scan-out latency measurement. The callback is restored after
the game.

The desktop input measurement starts when the host injects the first
key and ends when the character appears in TextBase. The game input
measurement starts when the host releases the already-processed mouse
press and ends when `cur_player` changes. Both include QMP and polling
latency and should be interpreted as host-observed response times.

The game remains byte-for-byte unchanged. The test selects size five
through the actual popup, checks 16 units per player, and verifies the
map hash `C6790E3A6A968265`. While player zero is active, it waits for the
stock blink-off screen crop (pixels x=64..639, y=8..479, RGB FNV-1a
`11B699A32AFA4482`). The clock row and the king/pointer region are
excluded. The original turn, callback, settings, menu, and terminal
restoration checks remain in place.

## Flood-fill traversal

The initial GCC profile at `ce90f9b35989e3acd3c481ea9fdc8c2ca6545d00`
recorded 7,772 samples during 90 TreeCheckers frame intervals. The
leading routines were `GrRayStart` (1,399), `GrFloodFillRay` (1,369),
`GrRayX` (1,276), `GrRayLenMinus` (1,164), `GrPixelVisible` (1,081),
`GrRayLen` (545), and `IsPixCovered0Cpp` (245). Together these account
for 7,079 samples. The desktop profile contained 2,318 idle samples out
of 2,630; no comparable desktop CPU bottleneck was established.

The reference `Adam/Gr/GrPrimatives.HC::GrFloodFillRay` tries each
candidate of a preceding span, from right to left. In
`Adam/Gr/GrBitMap.HC::GrRayLenMinus`, an inaccessible or nonmatching
initial pixel returns zero and makes no changes. The native
`GrSkipRaySeeds` batches those zero results for bounded bitmaps. It checks
a cell's coverage only when the search reaches a matching color. On
multiple CPUs, this optimization applies only to the drawing task's own
offscreen bitmap.

Once the search confirms a visible seed, a fill without a depth buffer
can recover the left count from `GrRayLen`. The reference includes the
seed in the left count, so subtract the distance from the seed to the
right endpoint from the total number of pixels drawn. Both coordinates
include the same scroll adjustment. The child saves that count in its
parent before visiting either adjacent row. Depth can stop a drawing
pass before the color boundary. Those calls and unconfirmed seeds still
use `GrRayLenMinus` before drawing.

`FloodBranchesProbe.HC` varies the seed across 32 columns, normal and
inverted color tests, a scrolled window and a depth buffer. The host
follows the recursive version of `GrFloodFillRay` one pixel at a time.
It checks the count, restored boundary color, all 720 pixels and every
depth value in each of 256 cases. The stock DVD's `branches.bin` has
SHA-256 `9346c7201b150179b97ccd8a49ae9777b0df73da2d4cd4073e333254387d4a62`.

`FloodSpanBench.HC` checks the existing stock counts, full bitmap
hashes, RNG state, covered-window behavior, and restored drawing state.
Two additional patterns exercise rejected seed runs between connected
spans, with target bytes 0 and 128, differing low/high bits and a padded
73-pixel stride. The stock DVD returns 522 pixels and hashes
`A992A6A367132215` and `EAF712775AC6FB15`.

## Horizontal ray ends

`Adam/Gr/GrBitMap.HC::GrRayLen` checks the seed and then checks window
coverage at the start of each eight-pixel cell. A ray can write the
padding at the end of a row even though a seed there would be rejected.
`GrRayLenMinus` walks left from the seed without drawing.

The C++ versions compare the bytes in a cell together. The first
rejected byte ends the run. A partial run writes only its accepted
pixels. The same byte comparison lets `GrSkipRaySeeds` find the next
candidate when the search starts in the middle of a cell. These paths
require the usual padded stride and an aligned window origin. With
multiple CPUs the optimization is limited to a task's own offscreen
bitmap. Depth writes, dithering, collision and XOR drawing, nearest
points and recorded extents keep their existing drawing paths.

`RayEdgesProbe.HC` calls both rays directly. It varies the start, both
ends of the run, the comparison direction and the window offset. Each
of 4,096 records contains the left count, the number of pixels drawn,
the final horizontal coordinate and all 72 bytes of a three-row bitmap.
The host checks them against a pixel-by-pixel calculation. The stock
DVD's 393,216-byte `ray-edges.bin` has SHA-256
`15a571f7667eb90ae38c25f01ddbce74ff8b38de34d2d0568aeec00e86031697`.

## Reproduction

The reference checkout is `c26482bb6ad3f80106d28504ec5db3c6a360732c`.
The DVD SHA-256 is
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
Tests use QEMU 8.2.2, `pc`, `qemu64`, one vCPU, 512 MiB RAM and
real-time RTC, GCC 13.3.0 and Clang 20.1.2. Scheduled samples were run sequentially on host CPU 14
with the same VM settings. Other work on the shared host can still
affect measurements.

```sh
make -j6 BUILD=build/gcc build/gcc/unholyos-probes.iso build/gcc/Linux/TestBoot
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 \
  build/clang/unholyos-probes.iso build/clang/Linux/TestBoot
SCHEDULED_FRAMES=1 taskset -c 14 build/gcc/Linux/TestBoot --tree-checkers \
  qemu-system-x86_64 build/gcc/unholyos-probes.iso build/gcc-scheduled
SCHEDULED_FRAMES=1 taskset -c 14 build/clang/Linux/TestBoot --tree-checkers \
  qemu-system-x86_64 build/clang/unholyos-probes.iso build/clang-scheduled
SCHEDULED_FRAMES=1 taskset -c 14 build/gcc/Linux/TestBoot --tree-checkers-reference \
  qemu-system-x86_64 /path/to/TempleOS.iso build/stock-scheduled
SCHEDULED_PROFILE=1 taskset -c 14 build/gcc/Linux/TestBoot --tree-checkers \
  qemu-system-x86_64 build/gcc/unholyos-probes.iso build/gcc-scheduled-profile
build/gcc/Linux/TestBoot --flood-spans qemu-system-x86_64 \
  build/gcc/unholyos-probes.iso build/gcc-flood-spans
build/gcc/Linux/TestBoot --flood-spans-reference qemu-system-x86_64 \
  /path/to/TempleOS.iso build/stock-flood-spans
```

The optional profile records the guest's timer samples in
`desktop-profile.bin` and `tree-checkers-profile.bin`. Attribute
little-endian 64-bit addresses using the matching kernel ELF's symbols
and disassembly. The unprofiled timing cases do not start the profiler.
The timestamp arrays are saved in each test's capture directory.

## Scheduled measurements

The final paired unprofiled samples were run in this order: GCC
baseline, GCC candidate, Clang baseline, Clang candidate, stock DVD.
Each row covers 90 consecutive intervals, not a draw-only loop.

| Guest | Desktop FPS | Desktop p95 ms | Desktop >50 ms | Game FPS | Game p50 ms | Game p95 ms | Game max ms | Game >50 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| GCC baseline | 30.02 | 39.58 | 0 | 13.79 | 71.81 | 92.06 | 97.68 | 90 |
| GCC candidate | 29.95 | 38.85 | 0 | 29.60 | 33.21 | 44.81 | 51.20 | 1 |
| Clang baseline | 29.96 | 39.73 | 0 | 12.91 | 76.03 | 95.15 | 104.60 | 90 |
| Clang candidate | 29.97 | 37.84 | 0 | 28.73 | 34.45 | 42.96 | 50.24 | 1 |
| Stock DVD | 29.87 | 40.01 | 0 | 20.96 | 46.88 | 60.16 | 69.88 | 26 |

| Guest | Desktop key-to-text ms | Game release-to-turn ms | Game pre-presentation p50 ms | Game pre-presentation p95 ms |
| --- | ---: | ---: | ---: | ---: |
| GCC baseline | 73.08 | 212.85 | 71.34 | 91.44 |
| GCC candidate | 104.14 | 110.87 | 29.62 | 39.90 |
| Clang baseline | 138.61 | 216.34 | 75.42 | 94.58 |
| Clang candidate | 110.38 | 79.63 | 33.08 | 40.84 |
| Stock DVD | 109.76 | 158.84 | 46.02 | 59.19 |

Earlier unprofiled samples on the same affinity recorded 9.90 FPS
(GCC baseline), 9.65 FPS (Clang baseline), 15.64 FPS (stock) and
18.49 FPS (GCC candidate). The first GCC candidate sample had a
69.06 ms game p95 and 156.19 ms release-to-turn latency. Its desktop
had two intervals over 50 ms. Shared-host variation is material;
the paired runs support the game improvement, not a claim of better
desktop input response. The refresh policy itself is unchanged.

Both compiler builds passed the complete scheduled test, and the
pinned stock DVD passed the same input, raster, and restoration checks.
The production and test kernel images built with both compilers.
The focused flood suite matched all four fill-mode fingerprints, all
five window cases, and both new rejected-seed cases on GCC, Clang and
the stock DVD. Two initial concurrent native flood-test boots timed
out before kernel entry; the sequential retries passed.
These results cover the measured game and desktop workloads and the
listed fill cases, not all games or all graphics operations.

## BigGuns

The same scheduled observer also supports `--big-guns` and
`--big-guns-reference`. In the original `Demo/Games/BigGuns.HC`, `DrawIt`
blits the opaque scrolling terrain, plots the gun sprites and draws the
moving dust. The test records 90 consecutive intervals while the game is
idle, then checks the active terrain bitmap (2048 by 456 pixels, FNV-1a
`0D130910A2810F49`) before firing. It still checks shot creation, motion,
recoil, restoration of the task settings and the return to the terminal.
The original game and refresh policy are unchanged. The terrain check
does not compare the time-dependent dust or the entire VGA image.

The tested runtime is main `0bff6e5e00491df03e133ac47525ed12856f4b5b`.
GCC 13.3.0, Clang 20.1.2 and QEMU 8.2.2 were used with the same VM
configuration and CPU 14 affinity described above. To reproduce, use the
same build and test commands, replacing `--tree-checkers` with
`--big-guns` (and `--tree-checkers-reference` with `--big-guns-reference`).

| Guest | Desktop FPS | Desktop p95 ms | Game FPS | Game p95 ms | Game max ms | Game >50 ms | Game work p95 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| GCC | 29.98 | 35.76 | 29.97 | 35.97 | 36.67 | 0 | 5.48 |
| Clang | 30.00 | 38.03 | 29.98 | 35.73 | 42.10 | 0 | 7.30 |
| Stock DVD | 29.99 | 38.38 | 29.97 | 36.96 | 43.21 | 0 | 6.88 |

All three sequential unprofiled runs passed. The captured terrain files
matched byte for byte, with SHA-256
`ce0880b524ea2fffd2341e67a245d51c50981e8d380bd91401be8cb5ccb0d316`.
An earlier stock run had one game interval over 50 ms, illustrating
the variation on the shared host.

The preliminary GCC profile recorded 2603 of 2959 instruction samples
at `SYS_IDLE_PT`. The profiled game ran at 29.97 FPS; its pre-presentation
work p95 was 7.46 ms. On the same main runtime the separate forced
RotateTank profile completed 128 updates in 962576 us (133.0 updates/s)
and matched both seeded stock color and depth buffers. Of 959 samples,
185 landed in `_MEMSET_U32.block`, 178 in `_MEMSET.block` and 133 in
`GrProbabilityDepthSpan.next`. These are profile timings, not evidence
of normal 60 Hz display updates. Neither game established a remaining
frame-rate deficit in these samples. No runtime change was made.

## Comparing VM accelerators

Terry A. Davis's `Sup1Bin/QEMU/emu1core` starts QEMU with KVM and the
host CPU. It also requests `kernel_irqchip=off`. That last option depends
on the host. On this WSL machine QEMU 8.2.2 rejected it with
`KVM does not support userspace APIC`. KVM worked with its default
interrupt controller. The normal Linux launcher tries KVM when the
device exists and allows a software fallback. The comparison below
requires the selected accelerator and checks QEMU's `query-kvm` reply.

Keep the same CPU model, VM size and host affinity in all four runs.
Run one VM at a time. KVM requires access to `/dev/kvm`.

```sh
make -j8 all build/unholyos-probes.iso build/Linux/TestBoot
SCHEDULED_FRAMES=1 FRAME_ACCEL=tcg taskset -c 6 build/Linux/TestBoot \
  --tree-checkers qemu-system-x86_64 build/unholyos-probes.iso build/tcg-uh
SCHEDULED_FRAMES=1 FRAME_ACCEL=kvm taskset -c 6 build/Linux/TestBoot \
  --tree-checkers qemu-system-x86_64 build/unholyos-probes.iso build/kvm-uh
SCHEDULED_FRAMES=1 FRAME_ACCEL=tcg taskset -c 6 build/Linux/TestBoot \
  --tree-checkers-reference qemu-system-x86_64 build/TOS_Distro.ISO build/tcg-stock
SCHEDULED_FRAMES=1 FRAME_ACCEL=kvm taskset -c 6 build/Linux/TestBoot \
  --tree-checkers-reference qemu-system-x86_64 build/TOS_Distro.ISO build/kvm-stock
```

The host reads the observation count directly about every 30 ms.
When it sees at least 45 intervals, it reports the rate from the first
nonzero sample to the last, alongside guest elapsed time divided by host
elapsed time over those intervals. Polling adds uncertainty at both
ends. A ratio near one means the guest clock kept pace during that
sample. The original 90 guest intervals still supply the frame
percentiles. Neither clock measures physical display latency.

### Windows

With native QEMU 9.2.0 and WHPX on this Windows host, the UnholyOS
DVD reached the terminal but `winmgr.updates` stayed at 7 for six
seconds. QEMU logged an interrupt injection failure. With
`-accel whpx,kernel-irqchip=off`, the counter advanced and the terminal
accepted keys. The [Windows launcher](Boot.md) uses this setting.
The window manager still uses the period in TempleOS
`Kernel/KernelA.HH`, 1001/30000 seconds. Increasing the refresh target
would change how often programs receive drawing callbacks.

For the interactive comparison I used the distribution build from
`04cc8ad6` and the stock DVD on a Core i7-13700H. I ran the Windows
command in [Boot](Boot.md) with each DVD, once with the WHPX setting
above and once with `-accel tcg`. To read the update counter and send
keys, I replaced `-serial stdio` with
`-serial file:boot.log -monitor none -qmp stdio -no-reboot`.
UnholyOS logged entry to the 64-bit kernel. Both guests opened
TreeCheckers and displayed the board. One initial TCG run of UnholyOS
missed part of the typed command. I repeated it with more time between
keys and checked the resulting screen before counting updates.

| Guest | WHPX updates/s | TCG updates/s |
| --- | ---: | ---: |
| UnholyOS | 30.02 | 29.83 |
| TempleOS | 30.04 | 29.89 |

Each sample covered about six host seconds with one VM running. The
boards were unseeded. Both accelerators kept up in these short samples.
They say little about heavier scenes or how many frames SDL displayed.
