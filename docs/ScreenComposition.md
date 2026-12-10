# Desktop screen composition

The VGA conversion in `Adam/Gr/GrAsm.asm` retains the forward word order of
TempleOS `Adam/Gr/GrAsm.HC`. Eight unchanged source words can now be skipped
together, while dirty groups still use the original individual comparisons and
writes. Uniform eight-pixel words use a 16-entry plane table; mixed words retain
the existing bit transpose. All eight bits of each pixel remain part of the
cache comparison, but only the low four contribute to VGA.

Foreground glyph drawing stops when the remaining glyph bits are zero, without
a separate highest-bit scan or row counter. If the zero entry of the public
mask table is nonzero, the renderer still visits all eight scanlines. Neither
change moves the window-manager callbacks or changes the frame update sequence.

## Measurement

Run `make test-screen-compose` or invoke the built driver directly:

```sh
build/gcc/Linux/TestBoot --screen-compose qemu-system-x86_64 build/gcc/unholyos.iso build/gcc/screen-compose
build/gcc/Linux/TestBoot --screen-compose-reference qemu-system-x86_64 /path/to/TOS_Distro.ISO build/stock-screen-compose
```

The guest probe constructs a deterministic 640x480 text surface, compares
four-plane output with scalar pixel extraction, and checks the cache and odd
lengths. It also exercises every solid pixel byte and a modified glyph mask.
The stock raster digest is `738E218562952285`.

On QEMU 8.2.2 (pc, qemu64, one CPU, 512 MiB, host CPU affinity 14), the original
baseline at `3dc6fd4af026754fd01da05eb97fb9ddbdf8b28e` and the pinned TempleOS
DVD at `c26482bb6ad3f80106d28504ec5db3c6a360732c` produced that digest.
The following interleaved runs used the same guest workload and CPU affinity;
each value is the median of five samples of 200 calls, in microseconds.

| Stage | Baseline before | Candidate | Baseline after |
| --- | ---: | ---: | ---: |
| Background | 66007 | 63775 | 62102 |
| Foreground | 81527 | 67267 | 79273 |
| Clean plane packing | 90569 | 51365 | 71066 |
| Sparse plane packing | 78498 | 54983 | 72727 |
| Dense plane packing | 1431216 | 982730 | 1029340 |
| Combined composition | 209593 | 188236 | 185969 |

Other builds and virtual machines were running during these measurements;
the variation is visible even in the unchanged background stage. The dense
sample includes forcing the cache dirty. These are isolated rendering stage
measurements, not whole-desktop FPS. The combined composition measurement
does not establish an end-to-end speedup.

The extended probe passed on stock, the baseline and both candidate builds,
with check mask `F` and the same digest. Its timing runs were mixed: the
baseline, GCC candidate and Clang candidate recorded dense packing medians of
1031345, 1690694 and 1257464 microseconds respectively. Clean packing took
65091, 64853 and 67784 microseconds. These runs do not establish a consistent
dense packing improvement under concurrent VM load.
