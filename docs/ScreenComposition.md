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
