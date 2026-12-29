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
`Kernel/BlkDev/FileSysFAT.UCPP` can copy consecutive whole clusters
in one transfer. This displaces the previous cached cluster.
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

## Retrying a failed transfer

In Terry A. Davis's `Kernel/BlkDev/DskCFile.HC`, `FSetClus` records
the physical cluster and its file index before it calls `ClusBlkRead`.
When the drive ends halfway through that cluster, the next read of the
same cluster returns the previous buffer contents. On a write, changing
clusters flushes the dirty buffer first. A failed flush leaves the buffer
dirty. In both cases `fblk_num` keeps its value from before the request.

`FAT32StreamRun` in `Kernel/BlkDev/FileSysFAT.UHPP` batches consecutive
guest transfers only while the links are in the selected FAT sector.
The ordinary cluster path handles the
next sector selection and any cluster outside the computed extent.
This also keeps a 64-bit cluster number from aliasing a valid 32-bit link.

`Fat32RunRetryProbe.HC` limits the scratch drive during each transfer
and restores it before retrying. It checks failures in the first three
clusters of an eight-block file, compares the written prefix and untouched
suffix, then retries a read with bit 32 set in the directory entry.
The native driver checks seven `Drv` diagnostics. These tests cover drive
bounds and invalid clusters. They do not inject hardware failures.

## ATA errors inside a stream

Terry A. Davis's `Kernel/BlkDev/DskCFile.HC` copies a cluster to the
caller only after `FSetClus` returns. In `DskATA.HC`, `ATAGetRes` clears
the destination before polling the device. A failed read can leave zeros
in `f->clus_buf` while the caller's buffer keeps its original bytes.

`FAT32StreamReadRun` stages a multi-cluster disk read for a HolyC
stream. On failure, `FReadBuffered` returns to the first cluster of
the failed run and uses `FSetClus` for the rest of the request. Completed
clusters reach the caller. A persistent read error raises `BlkDev` with
the failed cluster selected and `fblk_num` unchanged. A retry at that
position finds the cleared buffer.

After a failed grouped write, `FBlkWrite2` also switches to individual
clusters. When a one-sector flush ends with an idle ATA error, the
stream can advance and leave its final cluster dirty even though the
failed sector kept its old data. Native image and copy callers still
report a failed transfer. The extra grouped attempt can change the
number of device commands. The test covers persistent errors on the
virtual controller.

`make test-ata-whole-device` runs [AtaStreamProbe.HC](../Linux/Fixtures/AtaStreamProbe.HC)
on a private 12,000-sector image. The probe moves a four-cluster chain
across the failing sector. It checks every byte, both cursors, a retry,
and ownership with and without a caller-held drive lock. On the second
boot it checks the dirty buffer and reads back each sector before
restoring the scratch data. The host compares the full disk after each
boot. See [ATA faults](ATA.md#persistent-pio-errors) for the setup.

## Cached sectors inside a run

`Kernel/BlkDev/DskClus.HC` calls `BlkRead` once per cluster. In each call
`RCache` takes the leading and trailing cached sectors, then `BlkRead`
fetches the rest from disk. A cache hit leaves the eviction order alone.
For example, with two sectors per cluster, a cached block 3 supplies
the second half of cluster 1 even if blocks 2 and 4 are missing.
Combining the clusters into one request used to overwrite block 3.

`DskCacheClusterRun` copies complete cached clusters under the cache lock.
It retains the matching entries for up to 128 sectors so each hit needs
one lookup. It also
groups clusters where both ends miss, since `RCache` skips any interior
hits in that case. A partial hit goes through the ordinary cluster path.
The cache lock covers the lookup and is released before disk I/O.

`Fat32RunRetryProbe.HC` seeds the cache with bytes distinct from the
on-disk data for all 256 subsets of eight sectors. It checks both
`FBlkRead` and `FileRead`, including returned bytes and the last block
inserted on a miss. For streams the probe also checks both cursors
and the last cluster buffer.

The allocation hint puts the data links in FAT sector 1 and the
directory in sector 0. After a disk read, `DirContextDel` calls `Cd`
to restore `C:/SUB`. The probe checks that sector 0 is selected again.
On the first pass the path lookup has already cached that sector.
On subsequent passes the restore fetches it again. The probe checks
the cache entry immediately before that fetch as well.

The probe then shortens the file to six sectors plus 137 bytes and tries
all 128 cache layouts for the seven sectors. It checks the terminator
and the remaining bytes of the seventh sector. The original DVD and the
updated guest both printed `FAT32 run retry 7FFFFF 256 256 128 DONE`.

## Running out of space

Terry A. Davis's `Kernel/BlkDev/FileSysFAT.HC::FAT32AllocClus` scans
from the cluster after the FSInfo hint. At the end of the data area it
wraps once and keeps scanning until it reaches the end again. Each
new selection supplies the link for the previous cluster. Only a
complete chain gets an end marker and a new FSInfo hint.

[StreamOpenErrors.HC](../Linux/Fixtures/StreamOpenErrors.HC) starts with
a 1,024-sector RAM disk. Replacing a three-block file with a 2,048-block
stream raises `Drv`. Both FAT copies then link clusters 8 through 974,
followed by 5, 6 and 7. Slot 7 still contains zero. The hint remains 7.
An unsuccessful `w+` on a missing file leaves that state intact, and
the next one-block file starts at 7. The test discards the RAM disk.
Native image creation still tracks its own allocations for rollback.

## Retrying FClose

In Terry A. Davis's `Kernel/BlkDev/DskCFile.HC`, `FClose` flushes dirty
data before resolving the parent directory in `de.full_name`. An invalid
drive raises `Drv`. A missing parent raises `File`. Either error leaves
the handle open with its timestamp intact. The caller can correct the
path and retry without writing the cluster twice.

Once the parent is open, `FClose` updates the timestamp unless
`FF_USE_OLD_DATETIME` is set. It passes `de.name` to `DirNew` even when
the last component of the path differs. A protected RedSea directory
write raises `BlkDev` at this point. The task stays in the selected
directory and the handle remains open. A successful close restores the
directory current at the start of that attempt.

`FileCloseProbe.HC` exercises these cases on a RAM drive and checks the
five public functions under `File/CFile`. Native image management keeps
its separate commit checks for mounted backing files.

## Directory write protection

`Kernel/BlkDev/DskDirA.HC` dispatches `DirNew` to the RedSea or FAT32
writer. Both return `FALSE` after a successful update. A write to a
protected directory raises `BlkDev`. The native `DirNewChecked` helper
returns the exception code separately so `Touch` can release its lock
and free the directory tree before raising the exception.

`DirWriteProbe.HC` calls `DirNew` on a protected RedSea RAM drive with
and without a lock held by the caller. The caller keeps its lock.
RedSea sets `RS_ATTR_CONTIGUOUS` before the failed write. Setting
`BDF_READ_ONLY_OVERRIDE` lets the same entry reach the RAM drive.
After clearing the override, a failed `Touch` leaves the saved timestamp
and attributes intact. The override change is limited to RAM drives.

`Fat32DirWriteProbe.HC` checks that a protected FAT32 directory write
leaves no entry, releases the drive and block device locks, and leaves
the contiguous flag clear. The test compares the original disk image
byte for byte after the VM exits.

## Calling FSetClus from HolyC

`Kernel/KernelC.HH` leaves `FSetClus` undeclared. Its address comes from
the kernel export table. Declaring it as a public function in the
compiler would change what `HashFind` returns and how HolyC parses a
bare function name.

The four arguments are the file pointer, physical cluster, logical block
and read flag. On a hit, `FSetClus` returns the current cluster without
changing the buffer or its recorded position. A miss first flushes dirty
data. It then records the requested cluster and logical position. With
the read flag set, it returns the result of `ClusBlkRead`. Without a
read, it leaves the buffer bytes alone and returns the requested cluster.

`make test-cluster-entry` runs `StreamClusterProbe.HC` on a RAM drive.
The probe takes the address of `FSetClus` and calls it through a HolyC
function pointer. It checks zero remaining blocks, a failed flush and a
retry. A write-protected drive raises `BlkDev` before the dirty bit or
the old position changes.

`Fat32FlushProbe.HC` writes three consecutive clusters on a scratch
FAT32 volume. The first two reach the block cache while the last stays
in the file buffer. A write-protected close raises `BlkDev` and leaves
the handle open. The probe restores write access, closes the same handle
and reads all six sectors back after invalidating the cache.

## Contiguous files

For a file opened with `c`, `Kernel/BlkDev/DskCFile.HC` passes
`Clus2Blk(dv,f->de.clus)+blk` to `BlkRead` or `BlkWrite`. The guest can
change the selected FAT sector while the file is open. The transfer
still uses the same blocks and leaves the pending edit alone.

UnholyOS validates an existing contiguous FAT32 chain at open, an
additional check for fragmented or damaged files. Each guest transfer
checks the file and volume bounds. Native transfers also recheck the
chain. Mounted images keep their separate backing and prefix checks.

`make test-fat-sector-cache` exercises a five-block file on a drive with
two sectors per cluster. It checks a pending end marker, writes across
cluster boundaries, catches `BlkDev` after enabling write protection and
checks the file position and contents after reopening.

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
buffered read path uses the same selected sector. Allocation, writes
and contiguous images still check the chain before changing a file
or using a contiguous extent.

`make test-cluster-entry` runs `Fat32ChainCacheProbe.HC` on a QEMU
snapshot. The probe selects a different link in the second FAT,
follows it through a read and a write, then crosses from entry 127 to
128 with a dirty sector. It checks write protection, lock ownership
and both on-disk copies. The stock DVD prints
`FAT32 chain cache 7FF DONE` with the same fixture. The driver compares
the original disk image byte for byte after the VM exits.

`make test-fat-sector-cache` also checks the copy selector in
`Kernel/BlkDev/DskDrv.HC`. On a mirrored FAT, selector 2 skips both
writes and leaves the dirty bit set. When the sector changes, the same
selector reads the second copy. A single-copy drive writes its only
copy regardless of the selector. A protected flush raises `BlkDev`,
keeps the pending edit and releases the locks it acquired. The test
then enables writes and checks the edit in both copies.

## Directory lookup and whole files

The original `FAT32FileRead` in `Kernel/BlkDev/FileSysFAT.HC` reads the
number of sectors implied by the directory entry. It looks up the link
in the final cluster but never reads the next cluster just to check
where the chain ends. That distinction matters when another sector
would replace the selected FAT copy. In `Kernel/BlkDev/DskClus.HC`,
`ClusBlkRead` reads the data before calling `ClusNumNext`. A FAT sector
loaded by that call enters the cache after the data blocks.

The HolyC `ClusBlkRead` entry follows the full 32-bit links until it
has read the requested blocks. A self-link can supply the same cluster
twice. A link to 1 selects the sector at `data_area+spc`. A zero or
end marker with blocks still outstanding raises `Drv` in `ClusBlkRead`.
An out-of-range transfer raises it in `BlkRead`. The internal C++ byte
reader still checks the complete chain before transferring any data.
`make test-fat32-reads` runs that reader against the generated image
with and without the drive lock.

On an initialized RAM disk with the block cache off, the guest combines
consecutive clusters whose links are in the selected FAT sector. Each
read covers at most 128 sectors and ends before the next FAT lookup
would switch sectors. `BlkRAMReadRun` keeps individual transfers for
overlapping buffers and ranges that could fail partway through. This
preserves the bytes read before an exception and lets a read into the
FAT buffer itself change the next link. The final cluster still goes
through `ClusNumNext`.

`Fat32WholeProbe.HC` changes only the clean in-memory copy of the FAT.
The 2,501-byte test file normally occupies clusters 5, 12 and 7. After
selecting the second copy, the probe changes the order to 5, 7 and 12.
It checks the bytes returned by `FileRead` and `FAT32FileRead`, including
the terminator and the rest of the final sector. It also tests a link
past the logical end and a long name split between directory clusters
2 and 9. An end marker in the first cluster hides that name.

The final link tests replace the word at cluster 7 with zero, one,
a self-link, a link back to 12, a bad-cluster marker and `0x10000009`
with a reserved bit set. The data still ends in cluster 7. Redirecting
the third cluster to 128 instead puts the last lookup in the next FAT
sector. The probe checks the returned bytes and the order of the two
newest cache entries.

The same probe calls `FAT32FileFind` and `RedSeaFileFind` with the
original five-argument signatures. It checks names, attributes, result
clearing, directory filters and exceptions on invalid flags. The
reference and native guests both print `FAT32 whole reads FFFFFFF DONE`.

`Fat32NamesProbe.HC` changes the long-name slots of the test file that
spans root clusters 2 and 9. It checks a 25-byte name, the discarded
26th character, nonzero high bytes, a zero low byte, a third slot and
a bad checksum. It restores the original root before testing deletion.
In `SUB` it extends a new file's name to 20 slots. The test reads the
directory after deletion and checks all 21 entries, including the short
name, as well as the neighboring file. The test runs on a disposable
snapshot with `make test-cluster-entry`.
The native driver also checks both `FUF` exceptions in the serial log.

## Buffered seeks and failed reads

`DskCFile.HC::FBlkRead` starts a forward seek from the cluster in the
file buffer. A backward seek starts from the directory entry. Each
fresh load follows the last link even when the caller only requested
one sector. A cache hit leaves the selected FAT sector alone. Checking
the whole chain before a read used to select a different sector and
discard a clean change to the second copy.

The C++ path checks the drive geometry and the cluster numbers it
visits. It follows the same links for direct reads of consecutive
clusters. When the selected sector is dirty, the stream loads one
cluster at a time. That keeps the file buffer and both cursors in the
right state if the drive cannot flush the sector.

On the scratch disk the guest can read a cluster, then raise `BlkDev`
on the FAT switch. The new cluster stays in the buffer and the next
block number stays unchanged. Repeating the read serves the buffer.
When a link ends early, changing to `INVALID_CLUS` raises `Drv` after
recording the attempted cluster index. Bytes already copied remain in
the destination. A subsequent request for the same invalid cluster can
reuse the old buffer. On a fresh handle the buffer contains zeros.

`Kernel/KUtils.asm` passes the four HolyC arguments to
`FBlkReadGuestCpp`. The adapter raises after the drive lock goes out
of scope. A lock already held by the caller stays held. Native C++
copies use `FBlkReadCpp` and return failure on a short chain so that
the caller can close the files.

## Empty streams and buffered writes

In Terry A. Davis's `DskCFile.HC`, a new FAT32 stream has directory
cluster zero and buffer cluster `INVALID_CLUS`. On a drive with two
sectors per cluster, reading block 2 follows the link from zero and
gets `INVALID_CLUS`. That matches the buffer, so the read returns its
existing bytes. Reading block 0 selects cluster zero before raising
`Drv`. Retrying block 0 now hits the buffer.

The first write assigns a newly allocated cluster to the buffer.
Writing just block 1 preserves the bytes in block 0. A forward seek
that reaches the end of the chain allocates the missing clusters in
one call. During a multi-cluster write, `FBlkWrite` fills each buffer
before following the next link. A hit on the same physical cluster
keeps `file_clus_num` even when a different logical block selected it.
Writing intervening clusters displaces that buffer. A later return to
the same physical cluster records its new index, including when the
intervening writes used a single transfer.

The HolyC entry follows the selected FAT sector for both single writes
and runs of consecutive clusters. A clean link changed in memory can
redirect a write before the disk changes. With `BDF_READ_ONLY` set on
an open handle's device, the buffered path lets `ClusBlkWrite` check
`BDF_READ_ONLY_OVERRIDE` when it flushes. The native copy path still
checks the full chain and zeroes new space before attaching it.

## Verification

`Fat32WalkProbe.HC` creates a 300-block file on the disposable disk.
It compares all 153,600 bytes, checks the selected FAT sector after
each single-block read and exercises the errors above. It also changes
a clean link in memory, checks seeks and aligned reads, then restores
the link. The original DVD and native kernel both print
`FAT32 stream walk FFFFF DONE`. The timer line reports one sample and
is excluded from the byte comparison. The native driver separately
checks the exception order of `BlkDev`, `Drv`, `Drv`.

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
