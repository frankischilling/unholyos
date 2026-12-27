# VGA scanline checks

Terry A. Davis's `Adam/Gr/GrAsm.HC` has separate routines for changed
words and forced writes. `GrUpdateLine64` skips a word when it matches
the image cache. `GrUpdateLine64FlushCache` writes every word.

The original `XLATB` and `ROR` pairs feed each lookup through the result
of the previous one. In `Adam/Gr/GrAsm.asm`, the input stays in RAX and
the result accumulates in R8. Each byte still indexes the current table.
In the two scanline routines, each word reaches the cache before the VGA
store, which finishes before the next source word is read. This matters
when a caller redirects
VGA to memory that overlaps the source or cache.

## Hardware aperture

The window manager normally writes to the VGA aperture with separate
source and image buffers. A virtual display can trap each individual
store. `GrUpdateVGAWords` follows the changed words for one map mask
backwards, filling a 512-byte stack buffer from the end. Each gap or
full buffer starts a new run. Both paths use 64-bit writes, matching
the store width in `GrAsm.HC`. A single changed word goes straight
from R8 to VGA. Longer runs use `REP MOVSQ` and stop before the first
clean word. On a forced redraw,
`GrUpdateVGAFlushPlane` walks each plane forwards, saves the raw words
in the image cache and sends the translated words to VGA.

`Adam/Gr/GrScrn.HC::GrUpdateVGAGraphics` visits one word at a time.
The rewrite keeps that order for other screen sizes, redirected video,
overlapping buffers and byte tables that can see the writes. For example,
if `rev_bits_table` points into the cache, the first lookup of byte 8
has to happen before the second word changes it.

## Reproduce the checks

Run `make -j5 test-color-planes test-raw-vga test-zoom-planes` with GCC,
then repeat with `BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20`.
The host test checks 4,608 scanline cases, including unaligned overlaps,
clean words, zero length, pointer advances and three byte tables.
The guest tests check the redirected aperture and zoom levels 2 through 8.

The host test also checks 864 lists of changed words and 288 forced
writes, including partial runs, gaps and full 38,400-byte planes.
`Linux/Fixtures/VGARunsProbe.HC` reads back all four planes and checks
the cache and final map mask. It starts with a matching cache and a
custom byte table, changes 66-word runs separated by gaps, then tests
the lookup into the cache. Compare the same fixture on the stock DVD
with `build/Linux/TestBoot --raw-vga-reference qemu-system-x86_64 <stock-iso> build/stock-runs`.
The expected line is `VGA runs 7 DONE`.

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

### Transfer width

I repeated the test with the staged VGA writes, first using byte
transfers, then 64-bit transfers. Each guest ran three batches on each
of six fresh boots. I used all six boot orders for the stock DVD and
the two GCC builds. Each batch started with five forced updates. For
the next 100 updates, I flipped bit 2 of word 802 in plane 0, 812 in
plane 1, 822 in plane 2 and 832 in plane 3 before each update.

| Guest | Five forced updates (ms) | 100 partial updates (ms) |
| --- | ---: | ---: |
| TempleOS 5.03 | 1,028.69 | 11.59 |
| UnholyOS with `REP MOVSB` | 36.53 | 12.66 |
| UnholyOS with `REP MOVSQ` | 32.15 | 11.56 |

These are guest-time medians for the same VMware settings. The sample
ranges overlap for both transfer widths. The plane, cache and mask
checks passed on every boot.

## VGA text

`make test-color-planes` compares the assembly against the operations in
`Adam/Gr/GrScrn.HC::GrUpdateTextModeText`. It checks all 256 attributes
with all 16 flag combinations, both blink phases and both flush states.
Half the cache starts with matching words. The test fills video RAM with
0xFFFF so even an unnecessary write to a clean cell changes the result.
It also checks 96 cases with separate and overlapping buffers.

I booted both DVDs with the VMware settings above. In a maximized terminal
with autocomplete off, I ran the following code on each guest. The first
check covers the text mask, selection and inversion. The second changes
one word in video RAM and another in the source. Only the changed source
word should reach video RAM on the next pass.

```c
U0 TextTime(){
  I64 i,k,n=TEXT_ROWS*TEXT_COLS,t[5],ok=0;F64 start;
  U8 *old=text.vga_text_alias;U16 *v=CAlloc(2*n);
  U32 *s=CAlloc(4*n),*o=gr.text_base;
  Bool b=Suspend(sys_winmgr_task);
  text.vga_text_alias=v;gr.text_base=s;
  s[0]=0x2E58;s[1]=0x40002E58;s[2]=0x20002E58;
  VGAFlush;GrUpdateTextModeText;
  if(v[0]==0x2E58&&v[1]==0x5158&&v[2]==0x6258)ok++;
  v[0]=0xFFFF;s[1]=0x2E58;GrUpdateTextModeText;
  if(v[0]==0xFFFF&&v[1]==0x2E58)ok++;
  for (k=0;k<5;k++) {
    start=tS;
    for (i=0;i<1000;i++) GrUpdateTextModeText;
    t[k]=ToI64((tS-start)*1000000);
  }
  text.vga_text_alias=old;gr.text_base=o;VGAFlush;
  Suspend(sys_winmgr_task,b);Free(s);Free(v);
  "Pass %d\n",ok;
  for (k=0;k<5;k++) "Batch %d us\n",t[k];
}
TextTime;
```

Both guests printed `Pass 2`. The median of five batches of 1,000 cached
updates was 5,762 µs on UnholyOS and 8,945 µs on TempleOS. These calls
used RAM and a suspended window manager.

After restoring the desktop, I measured the window manager separately.
Both guests counted 297 updates in 9,929 guest milliseconds, about 29.9
updates per second. This sample covers the terminal with no game running.

```c
U0 Rate(){
  I64 a=winmgr.updates;
  F64 t=tS;
  Sleep(10000);
  "Count %d %d\n",winmgr.updates-a,ToI64((tS-t)*1000);
}
Rate;
```
