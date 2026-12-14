# Desktop screen composition

Foreground glyph drawing in `Adam/Gr/GrAsm.asm` stops when the remaining glyph
bits are zero, without a separate highest-bit scan or row counter. If the zero
entry of the public mask table is nonzero, the renderer still visits all eight
scanlines as in TempleOS `Adam/Gr/GrAsm.HC`. The change does not move the
window-manager callbacks or change the frame update sequence. The four-plane
conversion is unchanged from the baseline.

## Measurement

Run `make test-screen-compose` or invoke the built driver directly:

```sh
build/gcc/Linux/TestBoot --screen-compose qemu-system-x86_64 build/gcc/unholyos-probes.iso build/gcc/screen-compose
build/gcc/Linux/TestBoot --screen-compose-reference qemu-system-x86_64 /path/to/TOS_Distro.ISO build/stock-screen-compose
```

The guest probe constructs a deterministic 640x480 text surface, compares
four-plane output with scalar pixel extraction, and checks the cache and odd
lengths. It also exercises every solid pixel byte and a modified glyph mask.
The stock raster digest is `738E218562952285`.

On QEMU 8.2.2 (pc, qemu64, one CPU, 512 MiB, host CPU affinity 14), the original
baseline at `3dc6fd4af026754fd01da05eb97fb9ddbdf8b28e` and the pinned TempleOS
DVD at `c26482bb6ad3f80106d28504ec5db3c6a360732c` produced that digest.
An earlier experiment with grouped clean-word scans and a solid-color table
gave inconsistent dense packing timings, so those changes were removed.
The plane conversion checks remain in the probe. Its six timing cases separate
background and foreground drawing, clean, sparse and dense packing, and
combined composition. The dense sample includes forcing the cache dirty.
These measure rendering stages, not whole-desktop FPS.

The foreground-only build was measured in sequential runs pinned to host CPU
14. Each value below is the median of five samples of 200 calls, in
microseconds. Both compiler builds and both baseline runs returned check
mask `F` and the stock digest.

| Stage | Baseline GCC before | GCC | Baseline GCC after | Clang 20 | Stock DVD |
| --- | ---: | ---: | ---: | ---: | ---: |
| Background | 45231 | 53515 | 56411 | 45709 | 56397 |
| Foreground | 66364 | 58791 | 54644 | 43485 | 115273 |
| Clean plane packing | 48653 | 43392 | 41855 | 43432 | 148051 |
| Sparse plane packing | 40291 | 42738 | 42857 | 36242 | 161188 |
| Dense plane packing | 804245 | 762521 | 719061 | 731042 | 948186 |
| Combined composition | 139307 | 132758 | 150675 | 136003 | 390029 |

Both builds rendered the foreground faster than stock. The GCC candidate
falls between the adjacent GCC baseline measurements, so these timings do
not establish a repeatable improvement over the already optimized baseline.
No Clang baseline was measured.

## Graphics overlay and flood fills

`DCBlotColor8` overlays the graphics canvas on the text surface before
the final screen callback. The sparse case changes one byte every 128
pixels. The mixed case cycles through all 256 byte values. The opaque
case copies a solid color. The driver checks the native entry address
on UnholyOS and compares every output pixel with the expected value.
After timing, it checks all 256 ways to arrange transparent and opaque
pixels in a word. An opaque pixel has value 254 so a carry from a
neighboring 255 would change the result.

Run each guest separately. The stock DVD and VM settings are listed in
[Scheduled frames](ScheduledFrames.md). The production DVD runs the
overlay and window pump tests. The probe DVD also carries the fill and
frame fixtures.

```sh
make -j6 BUILD=build/final build/final/unholyos.iso \
  build/final/unholyos-probes.iso build/final/Linux/TestBoot
taskset -c 6 build/final/Linux/TestBoot --screen-overlay qemu-system-x86_64 \
  build/final/unholyos.iso build/final-screen-overlay
taskset -c 6 build/final/Linux/TestBoot --window-pump qemu-system-x86_64 \
  build/final/unholyos.iso build/final-window-pump
taskset -c 6 build/final/Linux/TestBoot --flood-spans qemu-system-x86_64 \
  build/final/unholyos-probes.iso build/final-flood-spans
SCHEDULED_FRAMES=1 taskset -c 6 build/final/Linux/TestBoot --tree-checkers \
  qemu-system-x86_64 build/final/unholyos-probes.iso build/final-tree-checkers
```

For stock runs, append `-reference` to the test mode, pass the stock DVD
and use a separate capture directory. Compare the fill records in
`rays.bin`, `ray-edges.bin` and `branches.bin` and the window results in
`checks.bin` and `messages.bin`. The overlay timings cover 400 calls per
sample. Only the scheduled test measures desktop and game frame intervals.

### Results for 0160d8c2

GCC 13.3.0 and NASM 2.16.01 built the images above. QEMU 8.2.2 booted
each DVD separately with `-machine pc -cpu qemu64 -smp 1 -m 512 -rtc
clock=rt -boot d -cdrom IMAGE -display none -monitor none -serial
file:serial.log -qmp stdio -no-reboot`. The window pump, fill and stock
tests also use the driver's debug console and GDB socket. The UnholyOS
serial log reached `UnholyOS: kernel entered in 64-bit mode`.

With both revisions pinned to WSL CPU 6, the median time for 400 blits
fell in all three cases. Each run checked all 307,200 destination bytes
per case and all 256 transparency masks.

| Overlay | Parent e537106c, ms | 0160d8c2, ms |
| --- | ---: | ---: |
| Sparse | 47.81 | 37.01 |
| Mixed | 113.85 | 97.39 |
| Opaque | 80.99 | 72.37 |

The scheduled runs used 90 consecutive frame intervals per workload.
The TreeCheckers map and the blink-off board crop matched the stock
hashes. All three fill captures and both window pump captures matched
the stock DVD byte for byte.

| Guest | Desktop FPS | TreeCheckers FPS | Game work p50, ms | Game work p95, ms | Game intervals over 50 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| TempleOS | 29.89 | 21.24 | 44.46 | 65.52 | 26 |
| e537106c | 29.47 | 29.96 | 15.22 | 24.79 | 1 |
| 0160d8c2 | 29.33 | 29.61 | 14.83 | 26.13 | 3 |

Another run of 0160d8c2 measured 29.71 desktop FPS and 29.29 game FPS.
Median game work took 13.18 ms and four intervals exceeded 50 ms. These
samples show lower median work and a slightly worse tail than the parent.
They do not establish a sustained FPS gain over the parent. Earlier runs
with competing VMs had startup timeouts and much longer frame times.
