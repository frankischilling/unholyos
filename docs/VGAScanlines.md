# VGA scanline checks

Terry A. Davis's `Adam/Gr/GrAsm.HC` has separate routines for changed
words and forced writes. `GrUpdateLine64` skips a word when it matches
the image cache. `GrUpdateLine64FlushCache` writes every word.

The original `XLATB` and `ROR` pairs feed each lookup through the result
of the previous one. In `Adam/Gr/GrAsm.asm`, the input stays in RAX and
the result accumulates in R8. Each byte still indexes the current table.
Each word reaches the cache before the VGA store, and that store finishes
before the next source word is read. This matters when a caller redirects
VGA to memory that overlaps the source or cache.

## Reproduce the checks

Run `make -j5 test-color-planes test-raw-vga test-zoom-planes` with GCC,
then repeat with `BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20`.
The host test checks 4,608 scanline cases, including unaligned overlaps,
clean words, zero length, pointer advances and three byte tables.
The guest tests check the redirected aperture and zoom levels 2 through 8.

For the RAM measurements, I linked the same GCC test driver with the old
and new assembly objects and alternated five runs on logical CPU 4 in WSL.
Each run took the median of eleven batches of 100,000 calls. These are
the medians across runs for one ten-word scanline.

| Cache state | Previous assembly (ns) | Revised assembly (ns) |
| --- | ---: | ---: |
| Clean | 10.13 | 7.27 |
| One word changed | 23.25 | 10.35 |
| Forced write | 38.84 | 22.06 |

## VMware DVD comparison

I used VMware Workstation 17.6.4, BIOS, one x86-64 CPU, 1 GiB RAM and
VGA with 3D disabled. Build the DVDs with
`make -j8 vmware vmware-reference VMWARE_DIR=build/scanline TEMPLEOS_REFERENCE_ISO=<stock-iso>`.
The UnholyOS VM uses `build/unholyos.iso`. Start each `Boot.vmx` with
`vmrun -T ws start <vmx> nogui` and run this code in a terminal.

```c
WinMax;DocClear;
U0 TimeVGA(){
  I64 i,k,a[5];F64 t;Bool old=Suspend(sys_winmgr_task);
  for(k=0;k<5;k++){t=tS;
    for(i=0;i<10;i++){VGAFlush;GrUpdateVGAGraphics;}
    a[k]=ToI64((tS-t)*1000000);}
  Suspend(sys_winmgr_task,old);
  for(k=0;k<5;k++)"Flush %d us\n",a[k];
}
TimeVGA;
```

| DVD | Median time for ten forced updates (ms) |
| --- | ---: |
| TempleOS | 1,036.8 |
| UnholyOS before the change | 1,239.5 |
| UnholyOS with separate loops | 1,038.8 |

The difference between the revised and reference medians was smaller
than the variation between samples. This workload suspends the window
manager and forces every plane through the VGA aperture. It cannot
measure interactive frame rate.
