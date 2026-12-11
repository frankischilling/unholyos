# FAT32 buffered stream reads

`Kernel/BlkDev/DskCFile.HC::FBlkRead` in the pinned TempleOS reference
keeps the last cluster in `CFile.clus_buf` and updates `file_clus_num` and
`fblk_num`. UnholyOS now reads verified consecutive FAT32 clusters directly
into the caller's buffer for aligned read-only stream requests. The final
cluster of each run still passes through the ordinary file buffer. Fragmented
chains, partial clusters, dirty buffers, and writable streams retain the
existing buffered path. The read and write paths share the bounded run
selection in `Kernel/BlkDev/FileSysFAT.cpp`.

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
