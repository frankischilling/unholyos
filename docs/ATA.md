# IDE addressing

In TempleOS, `Kernel/BlkDev/DskATA.HC` checks IDENTIFY word 86 in
`ATAReadNativeMax`. `ATABlkSel` sends the high count and address bytes
first when `BDF_EXT_SIZE` is set. `ATAReadBlks` and `ATAWriteBlks` then
use the extended multiple-sector commands.

Automatic mounting uses the accessible sector count from IDENTIFY words 100 through
103 when words 83 and 86 report 48-bit addressing. The 28-bit path uses
words 60 and 61. Both paths require 512-byte logical sectors.

Calling `ATAInit` through its HolyC address runs the sequence in
Terry A. Davis's `Kernel/BlkDev/DskATA.HC`. It reads the native maximum
and issues SET MAX or SET MAX EXT when the result is nonzero. This can
change the drive's accessible range. Automatic mounting leaves the
drive limit alone. The command probe uses a private 4 MiB IDE image.

`BlkDevAdd` uses the same IDENTIFY response for capacity and the model
and serial number. It keeps the whole drive size in 64 bits, including
when a drive starts at a nonzero offset. MBR entries retain their
32-bit offsets and lengths. The AHCI and USB drivers keep their own
address limits.

The PIO driver uses READ MULTIPLE and WRITE MULTIPLE when IDENTIFY
word 59 reports an active setting. Before the record is available, with
multiple mode disabled, or on retry after a possible controller reset,
it uses READ SECTORS and WRITE SECTORS with the same address width.

`ATABlkSel` writes the device and head register last. When the requested
unit is already selected and ready, the driver can start that sequence
directly. Switching units or finding a busy drive still requires the
initial selection and readiness check. A guest write waits for both
DRDY and DRQ before each sector. It yields on a missed request and
polls BSY in groups of three after the final word.

## Controller discovery

`Kernel/BlkDev/DskATAId.HC` tries both units on each IDE channel.
`BootDVDProbeAll` checks the controller ports first and tries the legacy
ports last. `ATARep` uses the legacy ports for each missing pair of I/O
registers. The boot probe stops at the first matching kernel timestamp.

With a PCI BIOS, both routines use `PCIClassFind` in programming
interface order. EFI and BIOS AHCI builds read PCI configuration space
directly. They collect up to 64 IDE controllers in one pass and order
them by interface, bus, device and function. Larger lists fall back to
individual class lookups so the report includes every controller.
`make test-ata-report` checks both hint lists and the priorities that
`ATAIDDrvs` gives the boot DVD, unit number and hint number.
`ATACommandProbe.HC` checks the raw device calls through typed HolyC
function pointers. It reads IDENTIFY data, drains an oversized response,
checks the DVD volume descriptor and compares individual and batched
reads. The virtual DVD is read-only. A completed sync or close command
checks the busy flag and stack cleanup. Recording a disc requires
separate testing with writable media.

## DVD identification and retries

On DVD startup, `BootDVDProbe` in `Kernel/BlkDev/DskATAId.UCPP` reads
`sys_boot_blk` and takes the 512-byte offset from the high half of
`sys_boot_src`. It compares the kernel timestamp there with
`sys_compile_time`. Each of the two attempts issues one sector read
with a seven-second timeout, as in Terry A. Davis's `DskATAId.HC`.
`BootRAM` replaces the running kernel header. That path uses the
original DVD values saved in `CRAMBoot` to find the disc again.

On a diskless VMware Workstation guest, the primary IDE channel
answers both unit probes. Terry A. Davis's `ATAWaitDRQ` tests the data
request bit alone. Both guests print `ATAPI Started Read Read Nope`
twice before finding the DVD on the secondary master. The comparison
checks the pixels in [the raw boot screen](VMware.md#compare-the-raw-boot-screen).
QEMU's empty optical master gives two `NoRead` results when booting from
the slave. The host deadline for that case includes both seven-second
reads.

`make test-ata-report` runs `BootDVDProbe.HC` on an IDE DVD. The probe
changes one boot value at a time and restores all three. A match takes
one sector read and each mismatch takes two. The test checks both the
return value and the change in `blkdev.read_cnt`, in 512-byte blocks.

The same test runs [BootRead.HC](../Linux/Fixtures/BootRead.HC).
`BootDVDProbe` allocates a 2,048-byte buffer before printing the port.
In `DskATAId.HC`, a match returns before `Free(img)`. The caller's heap
therefore grows by `MSize2(img)` on every match. A failed probe releases
the buffer. In five pairs of probes on VMware Workstation, both guests
retained 2,536 bytes per match and zero per failure. The test measures
the allocation on the guest so it also covers a change in heap layout.

[BootWrite.HC](../Linux/Fixtures/BootWrite.HC) follows the probe with
compiler output tests on temporary RedSea and FAT32 drives. A normal
return with a rejected name prints a compiler summary. An exception
must reach the caller without one. The expected results are
`Boot readers 7F 7F 3 3 DONE` and `Boot writes 3FF 3FF DONE`.

### IDE polling and task exit

In Terry A. Davis's `Kernel/BlkDev/DskATA.HC`, `ATAWaitNotBUSY` and
`ATAWaitDRQ` sample one bit up to three times. After three misses they
yield before checking the absolute deadline. This also applies to an
expired deadline. A status of `0xFF` has both bits set. It satisfies
the data request and leaves the controller busy.

`ATAGetDevId` sends IDENTIFY and updates `bd->last_time` before that
first wait. The native implementation uses a temporary sector on the
stack and copies it to Adam's heap only when the caller keeps the
record. `ATAReadNativeMax` first drains a busy disk with one data word
per yield. A timeout there leaves the old `max_blk` and timestamp intact.

Both units on an IDE channel use the same command registers. UnholyOS
keeps a task owner per command port so a command can yield between
polls. A task waiting for that port yields too. The primary and
secondary ports have fixed slots. Other ports reserve a slot for the
duration of the command. A kill can discard the suspended C++ frame,
so task cleanup releases any pending command before an exit callback
can use the port again.

[`ATAPoll.HC`](../Linux/Fixtures/ATAPoll.HC) runs under
`make test-ata-report` and on the VMware comparison DVD. It uses two
unused ports in these VM configurations, `0x1E8` and `0x168`. It checks
the status first and exercises polling, independent channels, two
callers sharing a channel, task death with and without an exit callback,
IDENTIFY and both directions of the busy-disk drain. Only run this
fixture on the test VMs. It issues commands to those ports.

### Disc commands

The IDE command sequences follow `DskATA.HC` from the select write to
the next register write. A DVD read selects the drive for NOP, start
and READ(12). An earlier version sampled status four extra times at
each selection. The driver still polls for readiness and data requests.
The native reset and preflight paths keep their four settling reads.

For normal IDE DVD reads, `ATAPIReadBlks` in `DskATA.HC` and
`DVDImageRead` in `DskCDDVD.HC` allow three timed attempts. Each gets
seven seconds plus four milliseconds per native sector. The fourth
attempt has no deadline. The native PIO path still detects explicit
controller errors and avoids caching failed reads. During early startup
it also bounds timed polling when only the interrupt-driven PIT is
available.

`make test-disc-packets` checks the timeout sequence for one sector,
a full batch and a batch with read-ahead. `make test-atapi-retry-read`
injects three one-shot read errors at the same dictionary sector.
The test checks QEMU's failure count and compares the recovered 2,048
bytes with the ISO.

## Reproduce the checks

`make -j4 test-ata-whole-device` runs HolyC programs on private
raw IDE disks. `AtaWholeProbe.HC` checks a 12,000-sector disk twice,
including a cold boot. `AtaLBA48Probe.HC` uses a sparse file in
`/tmp` with 4,294,967,552 sectors. The host filesystem must support
files slightly larger than 2 TiB. The test writes 130 sectors starting
at LBA 0x0FFFFFFF, writes the last sector, catches a two-sector write
past the end and remounts the drive. The host checks the data, adjacent
sectors and low addresses that a truncated transfer would overwrite.
`make -j4 test-ata-recovery` injects separate read and write errors.

The large-disk test printed `ATA LBA48 3F` on VMware Workstation 17.6.4
with BIOS, one CPU, 1 GiB of RAM, the disk on IDE 0:0 and
`build/ata-lba48-test.iso` on IDE 1:0. QEMU 8.2.2 gave the same result.
The same test now pairs the large disk with a 4 MiB disk on IDE 0:1.
`AtaUnits.HC` writes distinct patterns to sectors 300 through 303 on
each disk and reads them back in alternating order. The host checks
the sectors on unit 0 and every byte on unit 1. A second task observes
the controller after a direct read and write and checks that a caller
can keep its own lock across both operations. The expected results are
`ATA release F DONE` and `ATA units 1F DONE`.

For a QEMU command trace, use two fresh scratch disks with the sizes
and marker bytes from `Linux/TestATAWhole.hpp`. Stop after the serial
result.

```sh
qemu-system-x86_64 -machine pc -cpu qemu64 -smp 1 -m 512 -rtc clock=rt \
  -boot d -cdrom build/ata-lba48-test.iso \
  -drive file=owned.img,if=ide,index=0,format=raw,snapshot=off \
  -drive file=unit1.img,if=ide,index=1,format=raw,snapshot=off \
  -display none -monitor none -serial file:serial.log \
  -trace enable=ide_bus_exec_cmd,file=ata.log -no-reboot
```

The trace showed commands 0x29 and 0x39. On the small image, both
stock TempleOS and UnholyOS printed `Whole ATA device 0F` on each boot
in the same QEMU configuration. The large-disk result covers UnholyOS
in the two VMs. Physical IDE hardware and stock TempleOS on the large
image remain unverified.

## Calling the filesystem initializers from HolyC

`make test-cluster-entry` boots `drive-init-test.iso` with a fresh snapshot
of the writable FAT32 fixture. `DriveInitProbe.HC` clears the in-memory
geometry and calls Terry A. Davis's `RedSeaInit` and `FAT32Init` through
function pointers. It checks the first allocation sector, FAT32 FSInfo,
stack cleanup and ownership with and without a caller-held lock.

`ISOInitProbe.HC` gives a copy of the RAM device its own buffer. It starts
at block 29, partway through DVD sector 7. It checks a supplementary
descriptor, a terminator and a RedSea wrapper with an invalid boot sector.
`FormatEntryProbe.HC` calls `FAT32Fmt` directly and checks
both FAT copies, the root cluster and the allocation hint. Run this test
only with a disposable copy of the generated disk.

`DVDReaderProbe.HC` uses a private RAM file. It checks both starting
buffers, the device's three-block limit and the 128-block copy limit.
It also starts the reader as a task, waits for both buffers to fill and
checks that the reader reuses only the buffer the consumer released.
This tests the file reader without sending commands to an optical drive.

`DriveTableProbe.HC` runs last because `BlkDevsInitAll` replaces the
device and drive tables. It checks all 26 letter mappings, the new RAM
drive and DVD, the old task drive and the shared cache. It restores
the saved block-device globals before returning.

## Changing an optical disc

`Kernel/BlkDev/DskDrv.HC` locks the drive and invalidates its cache
on a disc change. `DskCDDVD.HC` starts `ISOInit` with an empty ISO9660
volume. The C++ driver clears the previous RedSea bitmap, free list,
volume offsets and root before probing the replacement. An open tray can
fail READ CAPACITY before the first descriptor arrives. In that case,
UnholyOS reports `Drv`, leaves the device uninitialized and sets
`max_blk` to -1. A new `DskChg` can mount the next disc in the same slot.

On an initialized IDE drive, `DskChg` calls `ATAInit` before
`DskCacheInvalidate`. The controller lock protects the test for live
images. While an image holds the DVD in the tray, UnholyOS skips the
device reset that could release the tray. It still reads the volume
descriptors and RedSea boot sector again, as in Terry A. Davis's
`Kernel/BlkDev/DskCDDVD.HC::ISOInit`. A direct `DskCacheInvalidate`
keeps the caller's drive lock. With `BDF_READ_ONLY_OVERRIDE` set it
drops enabled cache entries and skips the descriptor reads.

`BlkDevInit` follows `DskBlkDev.HC` when sizing ATAPI reads. It sets
`max_reads` to a quarter of the cache, rounded down to a DVD sector
and limited to 128 through 8,192 logical blocks per batch.

On a `BlkRead` miss, `ATARBlks` splits the uncached range into batches.
Following Terry A. Davis's `DskATA.HC::ATAPIReadBlks`, each read starts
`max_reads` blocks before the request, rounded down to a DVD sector or
clamped to block zero. It spans twice the batch limit plus two DVD
sectors, clipped to the volume end and rounded up to whole sectors.
Overlapping batches count separately in `blkdev.read_cnt`. When caching
is enabled, the driver caches each full read, then `BlkRead` puts the
requested blocks at the newest end of the list.

The internal `BlkRead` path reuses one buffer sized for the first read.
A HolyC call to `ATAPIReadBlks` reserves the full window before it
checks the count or clips the read to the volume. A request for zero
blocks can therefore raise `OutMem`. With `max_reads=4`, a direct
nine-block request at block 64 reads blocks 60 through 75 once.
`ATARBlks` splits the same request into four, four and one, which
costs three overlapping reads of 16 blocks each.

The device argument supplies the controller, lock forwarding and
read-cache flag. Its first drive supplies the end of the volume and
the cache key. Each IDE attempt releases a lock it acquired before
the next retry or cache update. A caller that already holds the lock
keeps it.

Three bounds differ from the reference. UnholyOS reserves whole
sectors even for odd batch limits. It splits a direct request if
copying the requested bytes would overrun the window. If the final
attempt fails, it leaves that batch out of the cache and reports
failure. TempleOS copies the last buffer regardless of the result.

`make test-disk-cache` runs `DVDReadAheadProbe.HC` on one and four CPUs.
With a limit of eight blocks, one miss in the middle reads 24 blocks,
one at the end reads 12 and a 19-block request reads 72. The probe
also checks the first read across the RedSea partition boundary.
`DVDWindow.HC` compares direct and split reads, including a forwarded
device and an empty batch limit. `DVDWindowErrors.HC` requests a
window larger than the 512 MiB guest and checks the exception, read
counter, destination and lock for counts of -1, 0 and 1.

`DiskCacheKeys.HC` tests recovery from a failed reset with the cache
disabled and enabled, then drops the test cache. `CacheFrames.HC` checks
heap callbacks and compares large cache fills with individual inserts.
It restores the disabled state. The DVD window probes leave the cache
off. After both finish, `DiskCacheRestore.HC` checks this state and
calls `DskCacheInit` with 8 MiB, enough to hold the fixture DVD. It
checks the block count and semaphore, then reads the same sector twice.
The second read must return the same bytes without another device read.
Both terminals and AutoComplete can then scan the DVD with caching on.

`make test-dvd-volume-descriptor` rejects a malformed descriptor,
restores the boot DVD, ejects it and checks the empty drive before
reloading RedSea. To check raw and expanded file bytes through three
disc changes, set `UNHOLYOS_SUPPLEMENTAL_MEDIA` to the directory holding
`TOS_Supplemental1.ISO.C` through `TOS_Supplemental3.ISO.C` and run
`make test-supplemental-raw`. The test reads one hymn from each disc.

## Persistent PIO errors

`Kernel/BlkDev/DskATA.HC` gives `ATAReadBlks` three retries. After the
fourth failed attempt, HolyC callers of `BlkRead` and contiguous RedSea
`FBlkRead` catch `BlkDev`. A failed file read leaves `fblk_num` unchanged.
The transfer releases locks it acquired and keeps locks the caller owned.

`ATACmd` records the command time in `CBlkDev.last_time`.
`ATAPIWritePktWord` updates it after each packet word. `ATAGetRes`
clears `BDF_LAST_WAS_WRITE` and zeroes the receive buffer before waiting
for data. `AtaFaultProbe.HC` fills the buffer with 0xAC and sets the
write flag before the first read. It checks the buffer, flag and time
after the read, then checks raw read and write commands on sector 4002.

The default `max_writes` for a hard disk is one sector. `BlkWrite`
uses this limit and `ATAWriteBlks` takes the requested count directly.
The PIO loop checks DRDY and DRQ before each sector. After the last
data word, `Kernel/BlkDev/DskATA.HC` waits for BSY to clear. It issues
no extra FLUSH CACHE command. This leaves write caching up to the
device. A successful command does not guarantee persistence after a
power loss.

The final status matters. An idle ERR after the transfer returns normally
to HolyC. `ATAWBlks` counts the requested blocks and continues with the
next command. With `BDF_READ_CACHE` set, `BlkWrite` also caches the
caller's bytes. On a failed sector, `BlkRead` can therefore return new
data while a direct `ATAReadBlks` sees the old disk contents. Direct
`ATAWriteBlks` bypasses the drive cache and the write counter.
Native byte writes still retry a failed command and report a persistent
failure to the filesystem. An error before the final data phase also
remains eligible for a retry.

A whole-file write to an ATA disk checks completion before publishing
the new name. This differs from the final status check in
`Kernel/BlkDev/DskATA.HC::ATAWriteBlks`. A normal return there can
cause `Move` in `Adam/ABlkDev/ADskA.HC` to delete the only intact
copy. The private file entries use the same transfer limit and
cluster order as `BlkWrite` and `ClusBlkWrite`. They retry the failed
command up to three times. A persistent idle ERR stops the transfer
and the filesystem releases the new allocation. Direct calls and
open streams keep the raw behavior above.

`make test-ata-whole-device` uses a private 12,000-sector image. QEMU
injects a persistent read error at sector 4000 on the first boot and
a persistent write error at sector 4001 on the second. The host checks
the entire image after each boot. Run `TestBoot --ata-whole-device-reference`
with the original DVD for the same probes.

`AtaFinalWrite.HC` checks both views of sector 4001, the next two sectors,
the write count and lock release. On QEMU 8.2.2 the stock DVD gave
`ATA final 3FF 0 DONE` and `ATA final 3FF 1 DONE`. The IDE command trace
covers all six probes on each boot. It requires 20 writes on the first
pass and 45 on the second, with no cache flushes on either pass.

`make test-ata-recovery` checks a one-time failure 70 sectors into a
128-sector command. `AtaWriteGroups.HC` verifies the result and restores
the data with a 32-sector limit. In `make test-boot-storage` the same
fixture runs without injection. The trace checks 141 writes across the
default, grouped, raw and partial-sector cases.

`Kernel/BlkDev/DskClus.HC` passes block errors through to the caller.
`ClusBlkRead` and `ClusBlkWrite` release the drive only if they acquired
it. The test repeats the failed read under a caller-held lock and checks
that the same task still owns both the drive and its controller. It also
reads back the failed write to distinguish its return value from the
bytes on disk. The whole-drive mount has zero sectors per cluster, so
`ClusRead` with a count of one returns the starting cluster without I/O.

`AtaClusterProbe.HC` uses a private drive record to place a RedSea
bitmap over sectors 3999 through 4001 of the test image.
`Kernel/BlkDev/DskDrv.HC` sets the sector number before calling
`BlkRead` in both `DrvFATBlkSet` and `DrvFATBlkAlloc`. After a read
failure the caller catches `BlkDev` and sees the selected number and
the cleared receive buffer. Selecting that sector again skips the read.
The probe also checks the single-copy flush on sector 4001.

Native filesystem operations need to know whether the data reached
the disk. UnholyOS tracks a stale sector outside `CDrv` after a failed
read or an idle write error. A native lookup reloads the primary copy
before using a clean buffer marked stale.

## Drive letters and device slots

In Terry A. Davis's `Kernel/BlkDev/DskBlkDev.HC`, `BlkDevNextFreeSlot`
checks the device type and saves the caller's byte in `first_drv_let`.
For example, a RAM disk requested as `'b'` keeps that value after mounting.
The drive record holds `'B'`. A type mismatch raises `BlkDev`. A byte
outside the drive ranges passes the check if its type is `BDT_NULL`.
The slot still has no valid device signature at that point.

`BlkDevAdd` resolves the letter when it chooses a drive. `MountFile` in
`Adam/ABlkDev/Mount.HC` first asks for a free letter starting at `M`.
Mounting an image twice on an empty set of image drives therefore gives
`M:` and `N:`, with a separate device record for each mount.

One difference concerns partitioning. `DskPrt` in
`Adam/ABlkDev/DskPrt.HC` starts counting from the saved byte. The C++
port resolves that byte and checks the range `C` through `L` before
indexing its fixed partition array. It uses the same letters for the
partition list and the format calls.

Run `make test-cluster-entry` to exercise slot selection and both image
mounts. The same test checks 38 HolyC function records against the
declarations in `Kernel/KernelC.HH`. Eleven other symbols, including
`BlkDevInit` and `RedSeaFmt`, have exported addresses without function
records. `make test-doldoc-help` follows the function links to the original
HolyC files. `make test-supplemental-media` checks those locations and
the corresponding native source paths on the DVD. See
[Percent signs in HolyC paths](DrivePaths.md) for the order of drive
validation, directory lookup and filename formatting.

## FAT directory records

`make test-cluster-entry` runs two record tests before it looks up
directories on the private FAT32 disk and the RedSea DVD. The record
tests also run without a disk. Use the same two HolyC files for both
DVDs from the repository root.

```sh
build/Linux/TestBoot --fat32-entries qemu-system-x86_64 build/fat32-cluster-test.iso
build/Linux/TestBoot --fat32-entries-reference qemu-system-x86_64 "$TEMPLEOS_REFERENCE_ISO"
```

`FATEntryProbe.HC` checks the bytes written by the name, date and
directory routines. `FATRecordProbe.HC` checks the export records, year
rollover, time offset and long-name boundaries. Each prints `3FF DONE`
after ten checks pass. `DirLookupProbe.HC` needs the mounted test disk.
It checks that the two lookup calls reject files and wrong drive types
and leave the caller's current directory alone.

`DirChainProbe.HC` temporarily changes the selected FAT sector in memory.
It checks that a split name disappears from both directory searches
until the link is restored. `DirRawProbe.HC` and `DirCopyProbe.HC`
use the private FAT32 image and a RedSea RAM disk. They check directory
allocation, the on-disk parent, list order, recursive searches,
invalid flags, deletion counts, compression and timestamps. The
nonrecursive deletion test uses a child with a zero-length file so
it leaves no file data allocated.

## Device setup from HolyC

The DVD port prompt calls `SysGetI64` to read a hexadecimal number.
`BlkDevLockFwdingSet` saves the first other ATA or ATAPI device on
the same command port. For a file image it saves the block device
named by the first byte of the absolute path. The lock code follows
these pointers when it acquires the controller.

The raw `DrvTypeSet` entry changes the active byte and the partition
type in a single table sector. It starts at `first_drv_let` and skips
extended links when counting drive letters. In the test image the
three partitions have `prt_num` values 0, 2 and 4 but map to consecutive
letters C, D and E. RedSea selects type `0x88`, FAT32 selects `0x0B`
and an invalid file system type raises `Drv` at the selected entry.

`make test-ata-partitions` runs `DeviceSetupProbe.HC` before and after
a cold boot. The probe calls the three exports through typed pointers,
edits a hexadecimal port number with Backspace and compares each
512-byte table with the expected bytes after each change. It restores
the original sectors on the test disk. The host then compares the
entire disk with the saved image from the first boot.

### Numbered mounts

In Terry A. Davis's [BlkDevAdd](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Kernel/BlkDev/DskAddDev.HC#L80-L152),
the loop processes every nonempty entry through `prt_num`. This differs
from the function's opening comment. The pinned guest mounted the
following volumes on the test disk.

| Requested number | Data partitions mounted | Last entry |
| --- | --- | --- |
| 0 | 0 | Primary partition |
| 1 | 0 | Link to the first extended table |
| 2 | 0, 2 | First logical partition |
| 3 | 0, 2 | Link to the second extended table |
| 4, 5 or either signed 64-bit limit | 0, 2, 4 | Second logical partition |

A link consumes a partition number. When the scan ends there, the
next drive record contains its offset, size and device pointer but
has no signature. `Let2Drv` skips the record and `DrvNextFreeLet` can
reuse its letter. [AtaPartitionLimits.HC](../Linux/Fixtures/AtaPartitionLimits.HC)
also remounts through entry 1 and checks that the last logical volume
keeps its FAT buffer. Negative numbers request the full chain.

For VMware Workstation, set `TEMPLEOS_REFERENCE_ISO` to the V5.03 DVD
and choose a fresh directory on the host filesystem.

```sh
make vmware-ata VMWARE_DIR="$PWD/VMs/partitions"
```

Boot `TempleOS-ATA/Boot.vmx` and `UnholyOS-ATA/Boot.vmx` in that
directory. Each machine has its own IDE 0:0 scratch disk and IDE 1:0
DVD. Wait for `ATA limits FF DONE` in both serial logs, then power
off the test machines and run the comparison.

```sh
make test-vmware-ata VMWARE_DIR="$PWD/VMs/partitions"
```

The test checks the two FATs, the final partition's boot sector and
every earlier byte except the two partition fields that formatting
updates. It also compares the return offset in `DeviceSetupProbe`
after `DrvTypeSet` throws. The native assembly entry and the HolyC
body have different instruction offsets.

## Drive and controller ownership

In [DskBlkDev.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Kernel/BlkDev/DskBlkDev.HC),
`BlkDevLock` checks its argument, then follows `lock_fwding` to the
last device. The device can be a private record. An image can share
a controller lock even before it has a backing file. Registering the
device, checking its geometry and validating its backing file still
apply to block transfers.

[DrvUnlock](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Kernel/BlkDev/DskDrv.HC#L14)
first checks whether the caller owns the drive. A different task
returns false without inspecting the device. For the owner, a missing
device raises `BlkDev` and leaves the drive locked. On success, the
caller releases the controller, yields while it still owns the drive,
clears the drive lock and yields again.

`BlkDevsRelease` checks the owner in the device table and calls
`BlkDevUnlock` with reset enabled. That call follows the link in effect
at release time. If the link changed after acquisition, the controller
loses its initialization flags and the original record keeps its lock.
The scheduler clears locks still held by a dying task without yielding
inside `TaskEnd`.

HolyC `BlkRead` and `BlkWrite` follow the same release order after a
transfer or an error. A caller that owns the drive keeps both locks.
A caller that owns only the controller releases it with the newly
acquired drive. `BlkWriteZero` also yields after each chunk.

`DskDrv.HC::DrvFATBlkClean` issues separate writes for the primary
and mirror. When the caller has no drive lock, another task can run
between those writes. The C++ code rechecks the selected sector after
reacquiring the drive. A chain walk holds the drive across all links.

Reset clears the final controller's initialization flags. The mounted
images keep their own flags and pending bitmap edits. If a read hits
an image's cache, the controller stays idle. On a miss that reaches
the RAM drive, `BlkDevInit` reloads the bitmap and discards cached
blocks. This keeps `TaskEnd` from waiting for
`SEMA_DSK_CACHE` while holding the disk spinlock. The test lets a task
exit owning a RAM drive while another task holds that semaphore. It
checks the old cached byte, changes the backing byte, then verifies
that the next read returns the new byte.

`make test-disk-cache` runs the unlock probe with one and four CPUs.
One task observes the interval between releases. Another tries to
unlock the caller's drive, waits for ownership and releases both locks.
On four CPUs the waiter runs on CPU 1. The final `forward 3FF` covers
a private image and two IDE units, a chain longer than the device table,
a changed forwarding link and a second release with no controller lock.
If a task keeps its drive after releasing the controller, its next
`DrvLock` reacquires the controller and still returns false.

`checks 3FFFF` covers bad signatures, an out-of-range device type and
null pointers. The probe checks each exception and caller in order.
For example, unlocking a drive with a missing device records
`BlkDevChk`, `BlkDevUnlock`, `DrvUnlock` and the probe. The caller
still owns the drive after catching `BlkDev`. During bulk release,
`DrvsRelease` or `BlkDevsRelease` also appears before the probe.

Use `TestBoot --disk-cache-reference` or
`TestBoot --disk-cache-smp-reference` with the original DVD to run
the same fixtures under TempleOS.

## RedSea file writes

In Terry A. Davis's `Kernel/BlkDev/FileSysRedSea.HC`, `RedSeaFileWrite`
writes the file data with `BlkWrite`. `RedSeaDirNew` and `RedSeaFilesDel`
write the directory sectors they change. With `BDF_READ_CACHE` set,
`Kernel/BlkDev/DskBlk.HC::BlkWrite` adds those sectors to the cache and
moves them to the newest end of the LRU list. An unrelated block stays
in the cache unless a new block needs its slot.

The C++ paths hold the drive and controller while changing a file.
Individual block transfers still mask interrupts. Formatting discards
the old device cache. Drives under construction use byte writes until
they have a permanent drive record. For a short final sector, the C++
writer pads with zeros so it never reads past the caller's buffer.

`Linux/Fixtures/RedSeaCacheProbe.HC` uses a temporary RAM drive. It
checks the data and directory sectors after a write, overwrite, delete
and stream close. It also checks the second sector of a preallocated
directory and a directory that grows during a write. Both CPU settings
expect `RedSea cache FFF DONE`. The time for 16 uncached writes appears
separately and has no pass threshold.
