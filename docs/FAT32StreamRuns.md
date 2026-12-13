# FAT32 buffered stream reads

`Kernel/BlkDev/DskCFile.HC::FBlkRead` in the pinned TempleOS reference
keeps the last cluster in `CFile.clus_buf` and updates `file_clus_num` and
`fblk_num`. UnholyOS now reads verified consecutive FAT32 clusters directly
into the caller's buffer for aligned read-only stream requests. The final
cluster of each run still passes through the ordinary file buffer. Fragmented
chains, partial clusters, dirty buffers, and writable streams retain the
existing buffered path. The read and write paths share the bounded run
selection in `Kernel/BlkDev/FileSysFAT.cpp`.

## Cluster calls and the selected FAT

`Kernel/BlkDev/DskClus.HC::ClusNumNext` calls `DrvFATBlkSet` and reads
the full 32-bit entry in `CDrv.cur_fat_blk`. A link of `0x1000000C`
ends the chain even though its low 28 bits would point at cluster 12.
The drive keeps the selected FAT copy while the sector number stays
the same. Moving to another sector flushes a pending change to both
copies and loads the new sector from the first FAT.

The C++ cluster calls follow links in the locked sector directly.
`DrvFATBlkSelect` handles a sector change for both the HolyC setter
and the cluster calls. It returns an error code so the caller can
release any lock it acquired before raising the exception. The
separate stream and allocation routines retain their own checks for
malformed chains.

`make test-cluster-entry` runs `Fat32ChainCacheProbe.HC` on a QEMU
snapshot. The probe selects a different link in the second FAT,
follows it through a read and a write, then crosses from entry 127 to
128 with a dirty sector. It checks write protection, lock ownership
and both on-disk copies. The stock DVD prints
`FAT32 chain cache 7FF DONE` with the same fixture. The driver compares
the original disk image byte for byte after the VM exits.

## Verification

The native `--fat32-stream` and `--fat32-tree` tests create a scratch FAT32
ATA disk and reboot it. They check full-file contents, a 300-block stream,
the final cached cluster, forward and backward seeks, unaligned reads, the
next-block argument, fragmented runs, growth, copies, and reclamation.
`--fat32-stream-reference` uploads the same long-stream fixture to stock
TempleOS and executes it on a copied writable disk before and after a cold
reboot. The original disk image is compared byte for byte afterwards.

Samples below are guest `tS` timings in milliseconds for a single 300-block
(153,600-byte) stream read and the subsequent whole-file read. QEMU 8.2.2,
512 MiB RAM, CPU affinity 16; GCC 13.3 and Clang 20.1.2. These are individual
samples, not a percentile estimate; scheduling and cache state vary.

| Build | First boot stream / whole file | Cold reboot stream / whole file |
| --- | ---: | ---: |
| GCC baseline `e1ea6952` | 71 / 9 | 14 / 9 |
| GCC optimized, initial | 10 / 9 | 9 / 8 |
| Clang optimized, initial | 10 / 9 | 11 / 10 |
| GCC integrated `1efce250` | 17 / 16 | 12 / 10 |
| Clang integrated `1efce250` | 14 / 17 | 17 / 17 |
| Pinned stock, first comparison | 9 / 10 | 26 / 5 |
| Pinned stock, second comparison | 30 / 8 | 44 / 6 |

Both native integrated builds passed the stream and tree checks and all
13 malformed raw kernel link rejection checks. Both stock comparisons
passed the long-stream data and cursor checks. The samples show a reduction
in the cost of long buffered reads relative to the original native path;
they do not establish a universal speedup over stock TempleOS.
