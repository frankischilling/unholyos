# FAT32 buffered stream reads

In `Kernel/BlkDev/DskCFile.HC`, `FBlkRead` assigns the result of
`FSetClus` to its local cluster number. A load calls `ClusBlkRead`, which
returns the next link. A cache hit returns the current cluster. That
difference is visible when a read starts in the cached cluster and spans
a boundary.

For example, on a drive with two sectors per cluster, read block 2 and
then request four blocks starting at block 3. TempleOS returns blocks
3, 2, 3 and 2. The next block number becomes 7. The buffer still holds
blocks 2 and 3, and `file_clus_num` remains 1. A dirty buffer stays dirty
until the stream changes clusters or closes.

UnholyOS uses the same buffer on a hit. For a fresh aligned read,
`Kernel/BlkDev/FileSysFAT.cpp` can copy consecutive whole clusters
directly to the caller. This displaces the previous cached cluster.
The last full cluster of the run still loads into `CFile.clus_buf`,
even if its cluster number matches the one cached before the read.

## Partial clusters and bounded writes

`FSetClus` reads only as far as `max_blk`. The remaining bytes in the
cluster buffer keep their previous values. When a dirty stream changes
clusters, the write also stops at that limit. `FClose` instead calls
`ClusWrite` for one complete cluster.

This can change data past the requested block limit. In the test a
three-block `w+` handle opens a seven-block file. After reading blocks 0
and 1 and writing block 2, closing the handle writes the buffered bytes
from block 1 over block 3. Seeking back to block 0 before closing flushes
only block 2 and preserves block 3. Both guests reproduce this behavior
on the scratch disk.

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

`make test-cluster-entry` includes `Fat32BufferProbe.HC`. The probe
compares every starting block and positive in-range length for a
seven-block file. It tests each request with the starting cluster
already buffered and with another cluster buffered. The 56 combinations
run once on consecutive clusters and once on a fragmented chain. The
probe checks all returned bytes, a guard sector, both cursors and the
physical cluster number. It also covers 15 individual buffer and cursor
checks, four bounded-write checks and four cache checks.

The stock DVD and the native test kernel both return
`FAT32 stream buffer 7FFF 56 56 F F DONE`. The host runs both guests
against a snapshot and compares the original image after exit.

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
