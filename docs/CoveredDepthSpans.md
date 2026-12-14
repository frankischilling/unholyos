# Covered solid depth spans

The pinned TempleOS `Adam/Gr/GrBitMap.HC::GrHLine` and `GrVLine`
check window visibility at the first pixel and at each eight-pixel
character-cell boundary. The solid EQU and MONO depth-span path in
`Adam/Gr/GrBitMap.UCPP::GrSpan` now processes one such run at a time.
It skips covered cells while advancing the same signed 32.32 depth
slope, and writes the color directly for accepted pixels. Clipping,
depth rejection, extents, and the returned count are unchanged.
Dither, XOR, and other raster operations retain their existing paths.

`HorizontalLinesProbe.HC` includes a covered-depth regression that
compares the entire padded color and depth buffers for both axes,
with reversed and clipped endpoints, scroll offsets, covered cells,
depth rejection, and both EQU and MONO operations.

## Deterministic benchmark

`CoveredSpanBench.HC` runs 8,192 reversed and clipped horizontal and
vertical depth-span calls per sample against a 125 by 117 bitmap
with 128-byte padded rows. Modes are fully visible long spans,
checkerboard-covered long spans, and short mixed spans. Each of five
timed samples must reproduce the warm-up's complete color and depth
buffers and return count. Interrupts are disabled while the mock
coverage table is installed; buffer reset, allocation, coverage setup
and restoration, and comparisons are outside the timed interval.
The same host driver uploads and checks the same fixture bytes on
each guest. The driver saves the complete buffers for cross-boot
comparison.

Reference checkout: `c26482bb6ad3f80106d28504ec5db3c6a360732c`.
Stock DVD SHA-256:
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
QEMU 8.2.2, `pc`, `qemu64`, one vCPU, 512 MiB RAM, real-time RTC;
GCC 13.3.0 and Clang 20.1.2. Builds use CPUs 0-13 and timings use
CPU 14, sequentially. CPUs 14 and 15 are reported as siblings in
WSL. The physical Windows host is not isolated.

```sh
taskset -c 0-13 make -j6 BUILD=build/gcc build/gcc/unholyos-probes.iso build/gcc/Linux/TestBoot
taskset -c 0-13 make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 \
  build/clang/unholyos-probes.iso build/clang/Linux/TestBoot
COVERED_SPAN_BENCH=1 taskset -c 14 build/gcc/Linux/TestBoot --horizontal-lines \
  qemu-system-x86_64 /path/to/baseline.iso build/span-baseline-a
COVERED_SPAN_BENCH=1 taskset -c 14 build/gcc/Linux/TestBoot --horizontal-lines \
  qemu-system-x86_64 build/gcc/unholyos-probes.iso build/span-candidate-a
# Repeat in reverse order, with separate capture directories.
COVERED_SPAN_BENCH=1 taskset -c 14 build/gcc/Linux/TestBoot --horizontal-lines \
  qemu-system-x86_64 build/clang/unholyos-probes.iso build/span-clang
COVERED_SPAN_BENCH=1 taskset -c 14 build/gcc/Linux/TestBoot --horizontal-lines-reference \
  qemu-system-x86_64 /path/to/TOS_Distro.ISO build/span-stock
```

Run the normal `--horizontal-lines` and `--horizontal-lines-reference`
tests without `COVERED_SPAN_BENCH` for the full raster regression.

## Paired results

Two A-B-B-A series compared GCC baseline
`0bb9bc7eee5b68cc6dd592c148f578f735730d5a` with the experimental
runtime `e39ba0e844d9b7f0da66552e9137aaec33bfa62d`. The covered-span
implementation and fixture are unchanged in the isolated change.
Each row below contains the median of five samples in guest
microseconds per 8,192 calls.

| Series | Boot | Visible long | Covered long | Short |
| --- | --- | ---: | ---: | ---: |
| 1 | Baseline A | 53599 | 42922 | 14996 |
| 1 | Candidate A | 30279 | 29710 | 6740 |
| 1 | Candidate B | 33107 | 24223 | 6583 |
| 1 | Baseline B | 56541 | 49788 | 8806 |
| 2 | Baseline A | 75794 | 55533 | 11449 |
| 2 | Candidate A | 40276 | 35139 | 11523 |
| 2 | Candidate B | 39477 | 27738 | 7931 |
| 2 | Baseline B | 80254 | 55154 | 12778 |
| 2 | Clang candidate | 36386 | 23444 | 11568 |
| 2 | Stock DVD | 102193 | 70748 | 6618 |

The paired median reductions for visible long spans were 43.5%,
41.4%, 46.9% and 50.8%; covered long spans were 30.8%, 51.3%,
36.7% and 49.7%. Short-span samples overlapped, and one pair had
a 0.6% higher candidate median. The data support a reproducible
long-span improvement, but do not establish a short-span improvement
or a sustained game frame rate. The Clang and stock timings are
individual reference observations, not paired speed comparisons.

The first series ran with WSL one-minute load averages of about
0.7 to 1.3 and CPU 15 busy tick deltas of 0, 4, 3 and 0 over the
four boots. The second series ran at load averages of 2.22 to 3.96
with no reported CPU 15 busy tick changes.

Every boot returned 817,576, 408,887 and 34,107 accepted pixels for
the three modes. The 18 full cross-boot buffer comparisons in the
first series and the 30 in the second series passed, including
the Clang and pinned stock captures. The uploaded source bytes
matched across all boots in each series. SHA-256 of the captures:

| Mode | Color | Depth |
| --- | --- | --- |
| Visible | `94e0a1f89be569fe97e74f0302ba39f13b40fb8b0587a9a58c9526cdd8f400c7` | `4137ea3e3e5d4c51c5593dd86459c975ad6792987ed35cada0b4fb673835c5c7` |
| Covered | `4c910ff821cff79f18520d31c8cdf873be0f314d8f1f1fbc60a86ffe815d1cc1` | `675edf34773398429b057f571c34fb8421d7c3829d03503708cfa4ce46cc7338` |
| Short | `39ff0dd4ff998de0f8a9119311ca2a81dd4e24b71ceba50c2ff67adb1439652c` | `d87c6e147992c15d227530eaf15f4b4ec5ad91bd8702e854fba98b711db1067c` |
