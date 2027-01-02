# VMware Workstation

VMware Workstation is the default for interactive boots. The build uses
GNU Make, a C++20 compiler with an x86-64 ELF target, GNU binutils and NASM.
On Windows, install Workstation and run Make in WSL. Keep the VM files
on a Windows drive.
On Linux, make sure `vmrun` is on the path. Set `VMRUN` to the full path
of the executable if Workstation is installed elsewhere.

## Boot a DVD

```sh
make -j4 run
```

This builds the live DVD, creates `VMs/UnholyOS-DVD/Boot.vmx` and opens
it in Workstation. From a Linux directory in WSL, run
`make -j4 run VMWARE_DIR=/mnt/c/VMs` instead. Use `make vmware` to
create just the files and open the VMX yourself. The live VM has no writable
hard disk. Answer **No** at the install prompt. Choose **Yes** to take
the tour or **No** to work at `T:/Home>`. Power the VM off before
rebuilding its ISO.

If the ISO and the VM directory live on different volumes in WSL,
Workstation can't follow the relative path between them. The setup tool
copies the DVD to `Boot.iso` beside the VMX and records the input path
in `Boot.source`. When reusing the VM, it checks the source path and
compares the two files. After rebuilding a different ISO, use a fresh
`VMWARE_DIR` to keep the old machine intact. On the same volume the
VM points directly at the ISO. Use `build/Linux/VMware --copy-dvd dvd
build/unholyos.iso VMs/copy` to take a private copy there too.

### Install to a blank virtual disk

```sh
make -j4 run-vmware-install
```

This creates `VMs/UnholyOS-Install/Boot.vmx` with a local copy of the
installer DVD on IDE 1:0 and a blank disk on IDE 0:0. The wizard
partitions that disk. Leave other disks disconnected. Choose **Yes**
at both the install and virtual machine prompts and press a key when
asked. At the reboot prompt, choose **Yes**. Choose **1** for C or **2**
for D at the master boot menu.

Reopen the same VMX file to use the installation. To start over, set
`VMWARE_DIR` to a fresh directory. `make vmware-install` prepares the
VM without launching it and refuses to reuse the installation directory.

To check both boot choices on a [tested install](HDBoot.md#native-installation-wizard),
run `make vmware-installed` after `make test-native-install-wizard`.
Open `VMs/Installed-C/Boot.vmx` and `VMs/Installed-D/Boot.vmx`. Each has
a separate copy of the installed disk. A test floppy queues one BIOS
key and hands control to the installed master boot record. Neither VM
has an optical drive. At the tour prompts, run `make test-vmware-installed`
while both VMs are running. The checker reads each guest's RAM file
and verifies both FAT32 mounts, the selected boot letter, Adam's server
and the startup text.

### Start the supplemental debugger

```sh
make -j4 debug-distro build/Linux/VMware
build/Linux/VMware dvd build/debug-distro.iso VMs/Debug-DVD
```

Open `VMs/Debug-DVD/Boot.vmx`. The debugger stops inside `Panic` on
purpose. Wait for `!!! Welcome to the Debug Distro !!!`, type `6*7;` at
`A:/>`, then use `G;` to resume. The [debug DVD](Boot.md#supplemental-debug-startup)
keeps the compiler and startup files on the embedded RAM drive.

### Choose the IDE port

The DVD defaults to secondary master (`1:0`). Set `VMWARE_DVD_IDE` to
`0:0` for primary master, `0:1` for primary slave or `1:1` for secondary
slave. The setting applies to both DVD targets. Choose a fresh
`VMWARE_DIR` when changing slots. Make checks the existing VM's DVD
path and slot before reusing it.

For the [account profile](KernelConfiguration.md#account-and-staff-dvd-settings)
from `Demo/AcctExample/TOS/TOSCfg.HC`, use primary master.

```sh
make test-native-kernel-image
make run-vmware RUN_ISO=build/native-kernel-image/Account.ISO.C VMWARE_DIR=VMs/account VMWARE_DVD_IDE=0:0
```

With one DVD and no hard disk in Workstation 17.6.4, the IDE report
included ATAPI candidates on the empty channel. Both the original and
native kernels assigned T to primary master. With the DVD on secondary
master, it became U. The account profile tried to boot from T and
stopped before loading the compiler. The staff DVD uses an explicit
DVD probe and can boot on secondary master.

## Compare with TempleOS

To check the same program on the stock DVD, use a separate VM.

```sh
make run-vmware-reference TEMPLEOS_REFERENCE_ISO=/path/to/TOS_Distro.ISO
```

`make vmware-reference` prepares `VMs/TempleOS-DVD/Boot.vmx` without
starting it. Answer **No** to the installation and tour prompts for a
live session. The [catalog](GameCatalog.md) lists the programs and the
[reference notes](ScheduledFrames.md) identify the DVD and source revision.

### Compare live symbols after MakeHome

Use the original 5.03 DVD and a new directory. The tool replaces
`Once.HC.Z` in two private DVD copies with a script that runs
[SymbolTables.HC](../Linux/Fixtures/SymbolTables.HC) and
[GuideFiles.HC](../Linux/Fixtures/GuideFiles.HC) after the usual Home setup.
The script ends with the original `Once.HC` so the search link in
`Customize.DD` can still reach the call to `Type`. The catalog and
symbol tools check the UnholyOS copy of `Once.HC.Z` against the unmodified HolyC source before
replacing it. Neither tool changes the input DVD.

```sh
make -j8 vmware-symbols VMWARE_DIR=VMs/tables TEMPLEOS_REFERENCE_ISO=/path/to/TempleOS.ISO
```

Start `VMs/tables/TempleOS-Symbols/Boot.vmx` and
`VMs/tables/UnholyOS-Symbols/Boot.vmx`. Each writes `Table End` to its
own `serial.log` when the walk finishes. Compare them with

```sh
make test-vmware-symbols VMWARE_DIR=VMs/tables
```

The second walk parses the DolDoc pages under `Doc` and `Home` and in the
root directory. It resolves relative paths from the page that contains
each link. TempleOS has 96 pages with 1,384 file links. UnholyOS has
189 pages with 1,757 file links. Both sets include five links to
`~/Registry.HC`. The test checks their destination even before the guest
saves its first registry.

The probe uses `HashFind` to select the visible definition of each name
and type. The comparison requires all 14,106 stock records and reports
additional native records separately. It also checks that a loader
export no longer exists under the same name as a function or global.
Ten names that TempleOS exposes only as loader exports must keep that
type, including both drive color tables in `Kernel/BlkDev/DskDrv.HC`.

| Records in TempleOS | Count |
| --- | ---: |
| Functions, callback signatures and arguments | 1,562 + 58 + 3,466 |
| Function frames and argument registers | 1,562 |
| Classes, members, metadata and array dimensions | 259 + 2,002 + 200 + 277 |
| Globals and definitions | 159 + 2,252 |
| Opcodes, instruction forms, registers and keywords | 374 + 1,043 + 106 + 73 |
| Help files and exported names | 42 + 671 |

The test checks all four pointer records after each class, function and
callback. It compares instruction forms as 16 bytes, string defaults by
content hash and the screen and font defaults by identity. It checks
the two address definitions against each guest's own image and heap.
`FILEMASK_SRC` includes the native source extensions on UnholyOS.
For help links it keeps the index, name and line while allowing a drive
prefix, compression and a copy in `Doc/Source`.

For each function the probe records the member count, frame size,
negative offset and register assigned to each argument. It calls
`SrcFileName` on the executable address of each nonintrinsic function.
A manual link can point to a declaration even when the code lives in
an assembly file. Only an entry in a native `.asm` file can omit the
HolyC locals. Its member list must contain exactly the arguments, its
size and negative offset must be zero and every argument must use
`REG_UNDEF` (−128).

For those entries, the native used mask can equal the clobber mask
when the stock mask adds only local registers. A change to the
declaration mask, clobber mask, signature or default fails the comparison.
HolyC bodies must keep the original frame and register assignments.
The probe also checks for an entry address and records the operation
number for intrinsics. It does not compare machine addresses across
kernels or call every function.

For each visible source name, the probe resolves `MN:` in the Home task
and calls `Ed(link,EDF_BAIL)`. The editor loads the document and seeks
the requested line without opening a window. The host checker reads the
source from `symbols/rewrite.iso`. Keep that file with the two logs. A module name
must match the exact file and line in `Doc/Source/Symbols.TXT`.
A live HolyC declaration can take precedence over the index. The
checker compares it with TempleOS when available and accepts a
declaration that continues immediately after `(` or `::`.

The stock DVD resolves 4,924 of 4,928 names. The four misses are
`ST_HOST_OSES`, `ST_HOST_VMS`, `ST_RAINBOW_10` and
`ST_RHYTHM_COMPLEXITY`. Ten more names refer to temporary files under
`T:/Home` that the editor cannot open. The checker accepts those exact
stock destinations. On the native DVD it requires every name to open,
including those fourteen. A duplicate name, an invalid line or a missing
module definition fails the comparison.

`make test-symbol-comparison` runs the reader tests and checks live
lookups in QEMU. The paired Workstation run exercises the editor on
both guests.

### Check RAM disks across a reboot

Use a new directory for each pair. This command boots private DVD copies,
waits for each guest to reboot itself and checks its serial log.

```sh
make -j4 run-vmware-ram VMWARE_DIR=VMs/ram VMWARE_CPUS=1 VMWARE_MEMORY=1024 TEMPLEOS_REFERENCE_ISO=/path/to/TempleOS.ISO
```

The test replaces `Once.HC.Z` in each copy with a script that runs after
the home directory loads. It aligns a buffer inside an Adam allocation,
then mounts two RedSea volumes in turn as drive A. The first starts at
sector zero. The second skips eight sectors. Each volume gets a nine-byte
file called `Warm.DD`. The script detaches each drive before using its
letter again, leaving the backing memory allocated until `Reboot`.

The first serial record must start with `RAM reboot 0` and the next with
`RAM reboot 3`. The two bits mean that both boot signatures were present
before the second mount. Each guest must report the same address and
volume IDs on both boots and read the original files. Addresses and IDs
can differ between guests. This tests a warm restart with memory reuse.
A cold power cycle can erase the disks.

### Check the first X-Caliber tip and supplemental drafts

Use a new directory for each pair. Run the first command and start
`TempleOS-Fresh/Boot.vmx` and `UnholyOS-Fresh/Boot.vmx` under
`VMs/fresh`. Run the second command when both serial logs contain
`Fresh XCaliber end`.

```sh
make vmware-fresh VMWARE_DIR=VMs/fresh TEMPLEOS_REFERENCE_ISO=/path/to/TempleOS.ISO
make test-vmware-fresh VMWARE_DIR=VMs/fresh
```

The probe checks [DoXCaliber](OSTestSuite.md) with a writable copy of
the registry and no saved X-Caliber entry. It records the first tip,
any repeated keys and a `RegCnt` of six on that branch after exit. The native
guest must finish with the original keys. Both guests then check the
same three compiler errors from [disc 1](Supplemental.md).

The next check runs Terry A. Davis's account tools after `MakeTOS`.
The native guest copies the account files from `::/Demo/AcctExample` to
its RAM disk. The stock DVD lacks the optional tools, so the harness
supplies those same sources and disc 1's `FileBMP.HC` on the RAM disk.
Both serial logs must report `Fresh account 7FF DONE`. This includes
the original rounding in `TOSNIST.HC`. Converting February 12, 2017
to Unix time and back loses 39,424 units of `CDate` on both systems.

Both guests must also report `Fresh programs FFF DONE`. They run the
original Span and ToTheFront installers twice and use the account's
[LightTable](../Demo/AcctExample/LightTable.HC) to draw a line and a
spline. The stock DVD lacks this program, so the test writes the pinned
copy to `B:/LightTable.HC`. UnholyOS opens the file from the DVD. The
probe checks the pixels in the live screen buffer before Escape and the
restored menu and settings after exit.

### Compare the raw boot screen

Use two fresh DVD machines with one CPU, no disk and IDE 1:0.
For example, from a Windows checkout in WSL, run

```sh
make -j8 vmware vmware-reference VMWARE_DIR=VMs/boot TEMPLEOS_REFERENCE_ISO=/path/to/TempleOS.ISO
```

Start both `Boot.vmx` files. At the install prompt, leave the
machines running and check their flat RAM files.

```sh
make test-vmware-live test-vmware-boot-text VMWARE_DIR=VMs/boot
```

`test-vmware-live` reads each guest's startup flags, checks the RedSea
volume on T and checks that C is still unmounted. It looks for the command
that runs `Once.HC` and the installation question. It prints the
`Boot Time` line from Adam's terminal.
`HomeSys.HC` samples `tS` just before sending the command. The time
excludes the rest of Home setup and the wait for your answer.

For the [boot source tests](Boot.md#rom-and-null-boot-sources), use
`build/Linux/TestVMwareMP --rom 1 Boot.vmem` at the hard drive question
or `--null-source` at the first prompt. Replace `Boot.vmem` with the
path to the running machine's RAM file.

`test-vmware-boot-text` uses the guest's active font, compilation date and mounted
drive ranges to reconstruct the expected 640 by 480 monochrome image.
It checks all 38,400 bytes of `text.raw_scrn_image`, including the
blank rows and the bit order inside each glyph. Workstation 17.6.4
reported IDE subcode 0x8A at 0:7:1 for both machines. This check
assumes that controller and port layout. With an IDE disk at 0:0,
use `build/Linux/TestVMwareMP --boot-text-disk 1 Boot.vmem` for
a single CPU. The primary port probe prints `Nope` for both units.
The disk stays unmounted on the standard DVD.

Repeat in a fresh directory with `VMWARE_MEMORY=480` on the first
command for the low memory warning. The guest may pause there while
`RawPrint` waits.

### Boot the original Adam sources

To run Terry A. Davis's `StartOS.HC` and `Adam/MakeAdam.HC` with the
native kernel and compiler, prepare a separate DVD pair on a Windows
volume. Choose a new directory for each pair.

```sh
make -j6 vmware vmware-reference VMWARE_DIR=VMs/startos VMWARE_MEMORY=512 \
  RUN_ISO=build/unholyos-original-startup.iso TEMPLEOS_REFERENCE_ISO=/path/to/TempleOS.ISO
```

Start both machines. Leave them at the installation question.

```sh
make test-vmware-live test-vmware-boot-text VMWARE_DIR=VMs/startos
grep -F 'UnholyOS: Original StartOS.HC returned' VMs/startos/UnholyOS-DVD/serial.log
```

The serial line confirms that the source file returned. The live check
also requires the window manager, AutoComplete and both Once flags.
See [Original Adam startup](Boot.md#original-adam-startup) for the
corresponding hard-drive and terminal checks.

### Compare storage, document, configuration and graphics behavior

Use a new VM directory for each pair. With the V5.03 DVD identified
below and `vmrun` installed, one command creates both machines, boots
them one at a time and compares the serial logs.

```sh
make -j8 run-vmware-times BUILD=build/doc VMWARE_DIR=VMs/timed TEMPLEOS_REFERENCE_ISO=/path/to/TempleOS.ISO
```

Each guest runs from its own DVD copy. The runner waits up to three
minutes for the last archive result before stopping the guest it started.
The two logs stay in `VMs/timed/TempleOS-Doc` and
`VMs/timed/UnholyOS-Doc`. `make test-vmware-times VMWARE_DIR=VMs/timed`
checks them again.

A stalled virtual clock can report a single tick for 100,000 heap
pairs or 96 ticks for 96 timed compilations. The checker withholds the
whole timing comparison if any interval or batch has fewer than 256
ticks. This includes the single MakeAdam measurement. The cutoff is
a check for obviously bad samples. It cannot rule out host scheduling
noise. Use several cold boots for a performance comparison.

`run-vmware-doc` runs the same pair and allows a skipped timing
comparison. Both modes require complete, ordered samples and passing
functional checks. To prepare the guests for manual startup, use
`vmware-doc`.

The reference DVD has nine sectors for the RedSea allocation bitmap.
The test builder packs the probe source as `StartOS.HC.Z`, checks that
it expands to the original bytes and appends it to a private copy of
the DVD. This leaves room for the same `Embedded.ISO.C` in both guests.

The reference copy runs the HolyC probes after `RegInit` and sends
the document text to COM1. It loads the DVD's `Adam/Opt/Utils/LinkChk.HC` and the optional HolyC sources
needed by the probes. The UnholyOS test DVD runs the same checks with
the native implementations.

```sh
make -j8 vmware-doc BUILD=build/doc VMWARE_DIR=VMs/doc TEMPLEOS_REFERENCE_ISO=/path/to/TempleOS.ISO
```

Boot `VMs/doc/TempleOS-Doc/Boot.vmx` and `VMs/doc/UnholyOS-Doc/Boot.vmx`.
Wait for `Legacy archives 7FF DONE` in both copies
of `serial.log`. Power off both machines and compare the logs.

```sh
make test-vmware-doc BUILD=build/doc VMWARE_DIR=VMs/doc
```

[AdamOrder.HC](../Linux/Fixtures/AdamOrder.HC) checks the six picker
functions, the two `DrawIt` definitions in lookup order, and the layout
of `CTransformForm`. Both systems should print `Adam picker FF DONE`.

The directory probe creates a literal `Bad%s` directory on a RAM drive.
It checks the exception, current directory and silent flag after each
call. The macro probe compares null and empty strings for both mouse
buttons and checks the action flag when neither macro is present.

The graphics probe uses a 648-pixel row, pans the text and hides the
edges. It then sets a two-line glyph, a nonzero mask for a blank
scanline and a color with different bytes in each lane. The hash of
all 311,040 bytes must read `Layout live 95FB2A3140610582` on both
guests. The probe restores the font and both tables before testing
overlapping zoom buffers.

[ImageTransfers.HC](../Linux/Fixtures/ImageTransfers.HC) mounts a
RedSea image inside another image on the RAM disk. A second task
claims the controller during the first unlock and observes the three
drives in turn. Both guests must print `Image transfers FFFFFFFFFFFF DONE`.
The observer runs on the current CPU. During startup, an explicit CPU
number would queue the job on the server that is still running the probe.

[ImageReadEdges.HC](../Linux/Fixtures/ImageReadEdges.HC) reads the last
three sectors of the inner image. It checks all eight combinations of
hits in each of the three caches. A hit in the middle alone gives way
to a full read. Leading and trailing hits shorten the transfer. The
probe compares the bytes, guard bytes, stream positions, timestamps,
lock owners and task switches. Both logs must contain
`Image read edges FFFFFF DONE`.

[ImageReset.HC](../Linux/Fixtures/ImageReset.HC) marks pending bitmap
edits on all three drives. It releases the inner drive with reset set
and checks the three flags, bitmap positions and owners. The first read
ends in the outer cache with the RAM drive still awaiting initialization.
The next read goes through to RAM. Both guests should report
`Image reset 1FFF DONE`.

[ImageTransferTime.HC](../Linux/Fixtures/ImageTransferTime.HC) uses
fresh images for timing. It writes and reads two consecutive sectors
256 times per sample and checks all 1,024 bytes after each read. The
comparator reports the median of nine samples with caching off, then
nine with just the outer cache enabled. The `Image clocks` samples
include task switches. Run the guests one at a time for timing work.

[GrInitMenus.HC](../Linux/Fixtures/GrInitMenus.HC) calls `GrInit3` and
`GrInit4` a second time. It checks that the new definitions share their
source links and string pointers with the old ones, then changes one
character and checks both copies. It restores each character and removes
the new definitions before checking the rainbow palette. Both DVDs
should print `Sprite menus FF FF 3 DONE`.

The document load probe checks the first field in a form, a leading
indent, a form without fields and the saved cursor byte. It also checks
`progress2_max` after `LinkChk` rejects a flag or drive letter.
The file probe uses a fresh RAM drive. It checks malformed compressed
files, an invalid path, and the current directory and locks after
a write to a protected drive.

The storage probes check RAM disk ownership after removal, failures
in the image readers and dictionary generator, and the ten options in
`Kernel/KCfg.HC`. The configuration probe checks both the generated
RAM drive statements and the prompts that follow a change of settings.

The build puts a small RedSea volume in `Embedded.ISO.C` on each test DVD.
`OpticalImageProbe.HC` mounts it twice and reads the same file through
both drives. It calls `DskChg` before and after each unmount. It also
checks a caller-held drive lock, the read-only override and a disabled
filesystem. Both guests must print `Optical image 3FFFFF DONE`.

The FAT32 tests format scratch RAM disks, cross a FAT sector and
reopen a file after mounting the volume again. The retry cases check
the selected drive, filesystem type, allocation cache and disk bytes
after write protection blocks formatting, allocation or file creation.
The comparator expects `FAT32 RAM FFFF FFFF DONE` and
`RAM write retries FFF FFF FFF DONE`.

After the reference guest loads `MakeBoot`, `FormatProgress.HC` creates
a 4,097-sector image on a new RAM drive. A second task checks the three
zeroing batches at file positions 2,136, 4,184 and 4,185. It also checks
quick formats, the direct FAT32 entry, the RedSea fallback in `Fmt` and
the mounted position across `RedSeaISO9660`. The failure cases check
the last successful sector count, both locks, the selected drive and every
byte of the protected volume. The expected line is
`Format progress FFFFFF DONE`. No physical disk is used.

[DVDReaderProbe.HC](../Linux/Fixtures/DVDReaderProbe.HC) runs the original
two-slot reader on RAM files. [DVDHeapProbe.HC](../Linux/Fixtures/DVDHeapProbe.HC)
checks the order of opens and drive errors, heap usage, the Burn ISO
callers and a device limit that changes while the reader waits. The worker
runs on the current CPU as in `DskCDDVD.HC`. The expected lines are
`DVD reader F F 3 DONE`, `DVD transfers 3FFFF 1FFF DONE` and
`DVD heap 3FFF DONE`. These cases use virtual media and issue no burn
commands.

[RawSectorState.HC](../Linux/Fixtures/RawSectorState.HC) writes to the
bitmap on a fresh RedSea RAM disk and the FAT and FSInfo on a second
RAM disk. It compares the media, block cache and working sectors before
and after a flush, a cache toggle and an explicit reload. The last two
values also check drive locks, cached read order and a directory entry
deleted while caching was off. Both guests should print
`Raw sectors 7FF 1FFF FFF FFF DONE`.

[Fat32Time.HC](../Linux/Fixtures/Fat32Time.HC) times 16 cycles per
sample on a separate FAT32 RAM disk. Each cycle writes a file, reads it,
compares every byte and deletes it. The comparator reports the median
of nine samples each for 4 KiB and 64 KiB. These timings exclude
formatting and data generation. They cover RAM storage only.

The same run times 32 calls to `Now` separately from the two `FClose`
calls in each replacement and update pair. The clock reads follow
`Kernel/KDate.HC::NowDateTimeStruct` in register order, with the update
checks on either side. Each file test checks that reopening an
eight-block file with a request for 16 blocks keeps its size and cluster.
Timing includes the guest's port I/O and the cost of emulating the clock.

[MacroInputFrames.HC](../Linux/Fixtures/MacroInputFrames.HC) checks
quoting, message text and the heap callbacks during playback.
[MacroTime.HC](../Linux/Fixtures/MacroTime.HC) converts the same 128
alternating key presses and releases 32 times in each of nine samples.
Each conversion must match the first and the task must recover all
the temporary storage.

[FrameDates.HC](../Linux/Fixtures/FrameDates.HC) checks GR conversion
at five pairs of signed dates. The core utility reads the GR headers.
[SupplementalFrames.HC](../Linux/Fixtures/SupplementalFrames.HC) loads
the original disc 1 utility in a separate task and compiles the same
probe against it. This time only the filenames contain the input dates.
The expected frame counts are 3, 4, 4, 2 and 3. Each case reads back
the two GR timestamps and the red and green pixels, checks the black
background and verifies that conversion stopped at the expected frame.
The results are `Frame dates 3FFFFFFF DONE` and
`Supplemental frames 3FFFFFFF DONE`.

[TSSAlloc.HC](../Linux/Fixtures/TSSAlloc.HC) gives a worker a private
heap and runs out of space at each of the four allocations in
`Kernel/MultiProc.HC::TSSNew`. It repeats the calls through
`CPUStructInit`. The worker checks the exception callers, partial
stack records, idle task, heap accounting and two untouched GDT entries.
It releases the test heaps and idle tasks before exiting. Both guests
should print `TSS allocation F F FF 0 DONE`.

[SortTime.HC](../Linux/Fixtures/SortTime.HC) reports nine samples each for
8,192 `QSortI64` values and `QSort` records of eight, four, seven and
sixteen bytes. The first four paths start from the same 64 KiB buffer of
`i*757%541` I64 values. The eight-byte paths compare complete signed
values. The four- and seven-byte paths compare the first byte of each
record. Each sample copies its input before reading
the timestamp counter and times only the sort call.
After timing, the probe checks sorted order, the exact multiset of complete
records and untouched bytes after the sorted range. The record check uses
full keys and occurrence counts, so equal sort keys can exchange positions.
For the first sample of those four paths, it also verifies that duplicating
a record fails validation while preserving order.

The fifth and sixth paths repeat the value and eight-byte sorts using
the same assembly comparators on both guests. This keeps changes in
compiler output for the callbacks out of those timings.

The seventh path uses two words per record, the width of a two-line entry
in `Adam/Opt/Utils/StrUtils.HC::Sort`. Only the first word participates in
comparisons. The second holds the original index. A bitmap checks that
each index appears once and still belongs to its original key.
The final line is `Sort timing DONE`.
The comparator reports seven median tick counts.

The AutoComplete probes check a damaged source archive, two failed
dictionary loads, the cursor bit in the character map and the order
of text from nested input filters. The comparator expects
`AC scan errors FFFF F DONE` and `AC queue 3F DONE`.
[ACScanTime.HC](../Linux/Fixtures/ACScanTime.HC) times nine scans of
65,536 words on a RAM disk. Each scan includes the directory lookup,
file read and additions to an empty table. After each sample the probe
checks the 2,051 spellings, bucket order, hits and use counts against
the original DVD's digest, `8D5EB8099C9CF2B3`.

The UnholyOS test DVD starts before `MakeHome`, so `LoadBootMaps.HC`
loads the kernel and compiler maps for this run. The damaged archive in
`ACScanErrors.HC` must report `FileReadGuestCpp`, `ACScanFilesCpp`,
`ACScanFilesHC` and `CallHolyC1` in order. The address and disassembly
checks in `PrivateMapProbe.HC` must print `Private source maps 3F 3F 1 DONE`.
The original DVD has no C++ adapters and skips these two native probes.

The graphics probe checks the six screen contexts, palette hook, pen
bitmaps and padding, circle spans, glyph masks, color and zoom tables.
The comparator requires the UnholyOS test kernel to report native setup.
The second graphics probe calls the initializers again with a shorter
sprite list, then checks window clipping and an empty window queue.
The timing probe calls `&GrSetUpTables` nine times with fresh buffers.
On UnholyOS it checks that the address is the native adapter. It seeds
two rows with wide and narrow limits before each call.
It compares each result with the live tables and restores the original
graphics state before enabling interrupts. Each `Table clocks` line
reports a sample in timestamp counter ticks. The comparator reports
the median for each guest. Host load can affect these measurements.

`PrintPaths.HC` must report `Print paths FFFF DONE` in both guests.
`PrintPathTime.HC` times 8,192 calls to `CatPrint` with a literal path,
then the same path with a string field. It also times 256 calls to
`FileNameAbs`, including copying and freeing each result. All three
loops must produce `T:/Home/Directory/STREAM.BIN`. The first pass
warms up the guest and the remaining nine provide the samples.

`MakeAdam ticks` reports one startup interval per boot. The comparison
DVD reads the timestamp counter on either side of the stock
`/Adam/MakeAdam` include. The UnholyOS test kernel times its native
`MakeAdam()` call. Both intervals exclude loading Compiler.BIN and
starting the window manager. The stock guest compiles all of Adam.
UnholyOS compiles the startup includes listed in
[the source map](SourceLayout.md#adam-source-namespace) and uses native
implementations for the rest. Repeat cold boots to measure variation.

The dictionary probe runs the original `Sup1Words/GodDict.HC` through the
[dictionary launcher](Supplemental.md). It checks when the temporary
name disappears and compares 2,048 dictionary lookups.

[HeapReuse.HC](../Linux/Fixtures/HeapReuse.HC) checks the registers
returned by the two assembly entries, rounded sizes and the private
heap's page and byte counts. It measures nine runs of 100,000
`Free(MAlloc(39,hc))` pairs after warming the free list. The reported
median covers small, repeated allocations on one CPU.

[DiskLockTime.HC](../Linux/Fixtures/DiskLockTime.HC) runs five batches
of 16,384 requests on private records. The first two repeat `BlkDevLock`
and `DrvLock` on a controller the task owns. The next two follow an
image and a second IDE unit to that controller. The last batch calls
both unlock routines with no lock held. Each batch starts with one
warmup run. The comparator reads nine `Lock clocks` samples per batch.
The guest checks return values and final ownership. These intervals
exclude transfers, changes of owner and the yields on release.

[SegFields.HC](../Linux/Fixtures/SegFields.HC) puts 19 unrelated headers
ahead of an export. A function occupies the last bucket. The first link
points at the requested address. The probe changes names, flags and
addresses between calls, including an unsigned bound that admits an
offset of `U64_MAX`. Both systems should print `Segment fields 3FF DONE`.

[SegTime.HC](../Linux/Fixtures/SegTime.HC) alternates the entry address
and the next byte of `Size` and `FF`. For each name it measures 64
`FunSegFind` calls and 64 `MStrPrint("%,p",addr)` calls in separate
batches. The first checks the symbol and offset. The second compares
the name and frees each string. Each batch runs once to warm up and
nine more times for the median. These times include the guest's live
symbol tables. Pointer formatting also reads the guest clock.

The next two checks use editable function records. `Ui source` checks
the line chosen for a DolDoc link and the two address columns in a
listing. `Ui address` checks two symbols at the same address, a format
error on the second line and 18,432 calls to `Ui`. The three checksums
cover the decoded lengths and text in 16-, 32- and 64-bit mode. The
probe subtracts the next instruction address from a RIP-relative target
so the two guests can allocate their code at different addresses.

The [compiler tests](Boot.md#holyc-operands-and-number-scanning) run
nine passes. Each `Compiler clocks` sample adds the ticks spent in
96 calls to `ExePrint`. Code inspection and execution happen outside
that interval. Each `Lex clocks` sample covers 4,096 calls returning
numeric tokens, the final end of input and the checksum arithmetic.
The guest then checks lookahead, including a number split across an
include and its parent. These cases run outside the timed loop.
The comparator checks both sets of results before reporting the
medians. The timing samples can vary with host load.

The [Paintings comparison](Supplemental.md#run-the-complete-paintings-macro)
uses separate DVDs to run the full 1,000-record editor macro.

The [supplemental memory test](Supplemental.md) runs the four disc 1
sources on the installed DVD and on the stock guest's scratch drive.
The comparator checks for four cached and four uncached timings,
`Heap reuse 7F FF DONE` and `Supplemental memory FF F DONE`.

The last probe runs the original `Sup1CodeScraps/Rezip.HC` on three
[legacy archives](Supplemental.md). The converter replaces the task's
file routines. Boot a fresh machine before running other file tests.

### Resident file callbacks

`make -j6 run-vmware-doc VMWARE_CPUS=1 VMWARE_MEMORY=1024 VMWARE_UI=nogui`
ran [ResidentFrames.HC](../Linux/Fixtures/ResidentFrames.HC) on the V5.03
DVD and on the GCC and Clang builds. Both pairs produced
`Resident frames FFFFF DONE` and `Resident spellings FF DONE`. Each digit
checks the stack, the operation's result, the table entry and the heap
callbacks for one operation. From right to left the cases are creation,
a cached read, a read from disk, replacement and removal. The allocation
hook can read the same file before the outer read returns.

A separate run recorded 492 allocation and free events. Both builds
matched the original caller names, sizes and order. With four CPUs and
1,024 MiB, both native builds also returned `Resident file native F` in
three runs each of [ResidentFileNativeProbe.HC](../Linux/Fixtures/ResidentFileNativeProbe.HC).
Each run checks two failed writes and races 32 plain and compressed
updates against 256 pairs of reads.

For a separate timing check, each guest read the same file 512 times
per trial and compared the contents and trailing zero. The table gives
median ticks over 21 trials with one CPU and 1,024 MiB. Each build has
its own reference run.

| Cached read | V5.03 | GCC | V5.03 | Clang |
| --- | ---: | ---: | ---: | ---: |
| 53 bytes | 3,442,843 | 3,083,756 | 3,400,532 | 3,257,306 |
| 53 bytes via the alternate name | 3,122,606 | 2,923,366 | 3,168,096 | 3,562,888 |
| Compressed | 3,367,138 | 3,083,256 | 3,322,590 | 3,356,822 |
| Compressed via the alternate name | 3,720,262 | 3,522,114 | 3,645,556 | 3,567,222 |
| 4,096 bytes | 4,925,517 | 3,816,039 | 4,771,156 | 3,349,070 |

These totals include filename handling, lookup, copying and freeing.
To isolate the read routine, a second check alternated the native entry
and Terry A. Davis's `Kernel/BlkDev/DskFile.HC::FileRead` in the same
guest. They shared the filename and heap routines. The native entry
took 9.9–12.9% longer on GCC. On Clang the paired medians ranged from
5.6% faster to 29.4% slower. The workload and VM clock both matter.

### Disk cache resets and read-ahead

Run `make -j6 run-vmware-doc VMWARE_CPUS=1 VMWARE_MEMORY=1024 VMWARE_UI=nogui`.
[CacheFrames.HC](../Linux/Fixtures/CacheFrames.HC) checks the callers,
sizes, addresses and visible cache fields when a task enables, replaces
and disables the cache. It compares 89, 90, 91 and 264 blocks inserted
in one call with the same blocks inserted one at a time. The expected
result on both DVDs is `Cache frames 7F DONE`.

A separate Workstation run used a 16 KiB allocation with 30 cache
slots. It alternated the native entry and Terry A. Davis's
`Kernel/BlkDev/DskCache.HC::DskCacheAdd` in each guest. Both used the
same lookup and queue functions. These are median ticks over
15 pairs with one CPU and 1,024 MiB. The final slots and bytes matched
the V5.03 run in all 180 batches per build.

| Blocks per call | Calls | HolyC on GCC | Native GCC | HolyC on Clang | Native Clang |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 16,384 | 3,526,352 | 2,713,410 | 2,812,816 | 2,324,525 |
| 30 | 1,024 | 3,379,072 | 2,628,788 | 3,142,020 | 2,372,504 |
| 60 | 512 | 4,505,095 | 3,326,710 | 3,051,660 | 2,341,222 |
| 90 | 384 | 3,791,222 | 2,033,398 | 6,716,806 | 3,504,052 |
| 264 | 128 | 3,639,128 | 906,954 | 3,452,650 | 907,446 |
| 1,024 | 64 | 7,263,664 | 337,922 | 6,578,548 | 311,476 |

These timings cover insertion only. The DVD still transfers the full
read-ahead window and updates the device counters.

### Compare direct IDE writes

Use a fresh directory on a drive Workstation can read. From WSL, choose
a Windows path under `/mnt/c`. The example assumes the checkout is on C.

```sh
make -j8 vmware-fat VMWARE_DIR=VMs/fat TEMPLEOS_REFERENCE_ISO=/path/to/TempleOS.ISO
```

Start `VMs/fat/TempleOS-FAT/Boot.vmx` and `VMs/fat/UnholyOS-FAT/Boot.vmx`.
Each machine boots its own test DVD on IDE 1:0. Each also has a separate
flat copy of the generated FAT32 test disk on IDE 0:0. Use only these
disposable disks. The probes overwrite a FAT sector and FSInfo on C.
`AtaWriteGroups.HC` also writes a 128-sector pattern near the end of
the volume, reads it back and restores the original data in four writes.

Wait for `Restore FSInfo 7 DONE` in both serial logs, power off both
machines, then run the comparison from the same build directory.

```sh
make test-vmware-fat VMWARE_DIR=VMs/fat
```

The comparator checks six results in order and compares both disks
byte for byte with the 68,699,136-byte original. Use a new VM directory
for each run. The helper rejects an existing scratch machine.
`make test-vmware-fat-media` boots the UnholyOS DVD under QEMU in CI.

### Echo the supplemental serial example

Use a fresh VM directory. `VMWARE_COMM_PIPE` connects COM1 to a local
Windows pipe in place of `serial.log`. COM2 remains available for
[host paste](HostPaste.md) with a different pipe name.

```sh
make run-vmware VMWARE_DIR=VMs/echo VMWARE_COMM_PIPE=uos-echo
```

After the desktop appears, run these commands in a Developer PowerShell
at the project root. Leave the helper running.

```powershell
cl /nologo /std:c++20 /EHsc /W4 /Fo:build/CommEcho.obj /Fe:build/CommEcho.exe Linux/CommEcho.cpp
.\build\CommEcho.exe '\\.\pipe\uos-echo'
```

In a new guest terminal, run Terry A. Davis's original example.

```c
ExeFile2("::/Home/Supplemental/Sup1CodeScraps/Comm/CommTest.HC.Z");
```

Both windows should print `Testing` repeatedly. Press and release a letter
inside the VM to end the example. Press Ctrl+C in PowerShell to stop the
helper. The example installs interrupt handlers owned by the guest task.
Use a disposable VM and power it off before reusing COM1.

To compare the original DVD with UnholyOS, build a pair of probe DVDs.

```sh
make -j8 vmware-comm BUILD=build/comm VMWARE_DIR=VMs/comm TEMPLEOS_REFERENCE_ISO=/path/to/TempleOS.ISO
```

Open `VMs/comm/TempleOS-Comm/Boot.vmx` and
`VMs/comm/UnholyOS-Comm/Boot.vmx` in Workstation. Power on each VM,
then run its corresponding command in PowerShell.

```powershell
.\build\CommEcho.exe '\\.\pipe\UnholyOS-Comm-stock' --test
.\build\CommEcho.exe '\\.\pipe\UnholyOS-Comm' --test
```

The helper waits for two complete messages, then echoes the next two.
[The guest probe](../Linux/Fixtures/CommEcho.HC) checks the printed
characters through `KeyDevAdd`. It sends the two key events that
`ScanChar` waits for and reports success over COM1 after the example
returns. Power off both VMs after reading the results.

### Compare the PCM mixer

Use the TempleOS V5.03 DVD with SHA-256
`5d0fc944e5d89c155c0fc17c148646715bc1db6fa5750c0b913772cfec19ba26`.
Choose a fresh build directory and VM directory on a drive that
Workstation can read.

```sh
make -j8 vmware-snd BUILD=build/sound VMWARE_DIR=VMs/sound TEMPLEOS_REFERENCE_ISO=/path/to/TempleOS.ISO
```

The test writes a separate `build/sound/snd-reference.iso`. The copy
uses the original kernel, compiler and Adam. Its startup script runs
the probes after registry initialization, before the install prompt.
The DVD loads `ASnd.HC` by default. The test adds the controller
declaration from `MakeSnd.HC` and the pinned `Adam/Snd/SndMath.HC`
by Terry A. Davis. It writes the results to COM1.

Start `VMs/sound/TempleOS-Snd/Boot.vmx` and wait for `Mix DONE` in its
`serial.log`. Power off that VM and boot `VMs/sound/UnholyOS-Snd/Boot.vmx`.
Wait for `kernel entered in 64-bit mode` in the second log and power it
off. Keep the same host, CPU count and VM settings for both runs.

```sh
make test-vmware-snd BUILD=build/sound VMWARE_DIR=VMs/sound
```

The comparison checks sample boundaries, four waveform checksums, x87
stack depth and control word, and all 28 PCM hashes and final phases.
It prints the median guest timestamp counter ticks across seven runs
per format. Timing varies with host load. The probes work in memory
and leave audio hardware disabled.

### Check multicore startup

New machines default to one CPU and 1024 MiB of memory. Set
`VMWARE_MEMORY` in MiB to change the RAM size. An explicit size checks
the setting on an existing machine. Set `VMWARE_CPUS` when creating either
DVD or the hard drive. The kernel supports up to 128 CPUs, subject to
Workstation and host limits. Choose a fresh directory for each CPU count.
An explicit count also checks the setting before reusing an existing VM.

```sh
make run-vmware VMWARE_DIR=VMs/four VMWARE_CPUS=4
make run-vmware-reference VMWARE_DIR=VMs/four VMWARE_CPUS=4 TEMPLEOS_REFERENCE_ISO=/path/to/TOS_Distro.ISO
```

Once both desktops have started, leave the VMs running and run
`make test-vmware-mp VMWARE_DIR=VMs/four VMWARE_CPUS=4`. The test reads
the flat `.vmem` files in the DVD directories. It checks the copied
startup instructions, the far jump into each kernel, the processor count,
the CPU records and the task-state descriptors in the GDT. It also
checks that each Seth task points back to its own CPU and each idle
task retains its Core 0 pointer. For each idle task and each secondary
CPU's Seth task, it checks the stack's data heap, page count and usable
size. CPU 0 runs Adam on its bootstrap stack.

### Boot-time disk sizes

`make test-native-kernel-image` produces a DVD in the guest with two RAM
drives and an expression for the disk cache. Boot the same file twice
to check the values that the kernel calculated. Run the following from a
directory Workstation can read. Keep the two guests running for the last
command.

```sh
image=build/native-kernel-image/Distro.ISO.C
make run-vmware VMWARE_UI=nogui VMWARE_DIR=VMs/small VMWARE_MEMORY=512 RUN_ISO="$image"
make run-vmware VMWARE_UI=nogui VMWARE_DIR=VMs/large VMWARE_MEMORY=1024 RUN_ISO="$image"
make build/Linux/TestVMwareMP
build/Linux/TestVMwareMP --boot-sizes 1 VMs/{small,large}/UnholyOS-DVD/*.vmem
```

The check reads Adam's exports, the DVD ports, the address and final
block of A, the final block of B and the cache size. The 512 MiB guest
uses a 32 MiB request for B and disables the cache. The 1024 MiB guest
requests 64 MiB for B and a 16 KiB allocation for the cache. Thirty
sectors fit after accounting for each cache record's metadata.

## Keep files on C

```sh
make -j4 run-vmware-hd
```

The first build creates a C drive in `VMs/UnholyOS`. Select the first
partition, **1. Drive C**, in the boot menu. The disk contains its own installation and
boots without a DVD. Use `make vmware-hd` to prepare it without starting
Workstation. The descriptor and its flat extent belong together. Back
up the whole VM directory while the guest is off.

The C drive uses a separate kernel build under `build/ide-c`. The
standalone QEMU image still uses D. Rebuilding keeps existing VMware
disks and settings, including guest edits. To try a new installation,
choose another directory, for example `make run-vmware-hd VMWARE_DIR=VMs/new`.
The same option selects a new set of machines when changing DVD paths
with `RUN_ISO` or `TEMPLEOS_REFERENCE_ISO`.
Keep persistent VMs outside the disposable build directory.

For the original 171-stage test, use the [suite disk](OSTestSuite.md#vmware-workstation).
It boots a fresh copy of the C drive and selects the first partition
automatically. The result check reads the serial log and the file that
LoadTest wrote to that copy.

## Machine settings

The three configurations use BIOS, one 64-bit CPU, 1 GiB of memory,
VGA graphics, and a serial log in the VM directory. The boot disk is
the primary IDE master. A DVD defaults to secondary master. These are
the channels probed in Terry A. Davis's `Kernel/BlkDev/DskATAId.HC`.
The guest writes planar VGA, so these machines leave 3D acceleration
off. Network adapters, USB, floppy and sound cards are disabled.
The VM files do not enable remote control or require VMware Tools.
See [host paste](HostPaste.md) to add a clipboard pipe to an UnholyOS VM.

Use `VMWARE_UI=nogui` for a background boot. Check `serial.log` for the
UnholyOS kernel entry and `vmware.log` for the virtual CPU monitor.
Confirm the desktop separately. The guest's FPS display uses the last
window refresh interval. Sampling it can miss stalls and repeated frames.

## File Manager keyboard check

Build both DVD configurations with the pinned DVD available locally.

```sh
make -j12 vmware vmware-reference TEMPLEOS_REFERENCE_ISO=/path/to/TOS_Distro.ISO
vmrun -T ws start /path/to/VMs/TempleOS-DVD/Boot.vmx nogui
vmrun -T ws start /path/to/VMs/UnholyOS-DVD/Boot.vmx nogui
```

The comparison used Workstation 17.6.4 build 24832109 in ULM mode
with the settings above, `build/unholyos.iso` and the
[stock DVD](ScheduledFrames.md). The UnholyOS serial log reached
`UnholyOS: kernel entered in 64-bit mode`. Both desktops showed two
terminals. The test sent keys through temporary loopback-only display
connections. Use the Workstation console instead for a manual run.

Maximize the terminal with `WinMax;`. Enter the `fm_keys` declaration,
`FMWatch` definition and `KeyDevAdd` call from
[`RunFileManager`](../Linux/TestFileManager.hpp). Enter `FileMgr;0;`,
press Z, Alt+R, Down and Shift+Escape, then enter the line that calls
`KeyDevRem` and prints the counter. Both guests returned to `T:/Home>`
and printed `FM keys 111`. The [automated test](Boot.md#file-manager-and-pickers)
also checks the selected filename on a scratch RAM disk.

## Measure window updates during a game

On each live DVD, paste or type this helper at the HolyC prompt. It
waits five seconds for startup, then measures the window update count
over about twelve guest seconds. It writes the count and elapsed guest
milliseconds to the VM's COM1 log after the measurement.

```c
U0 VMMark(U8 *z)
{
  U8 *s,*p;
  Sleep(5000);
  I64 a=winmgr.updates;
  F64 t=tS;
  Sleep(12000);
  s=p=MStrPrint("Test %d %d\n",winmgr.updates-a,ToI64((tS-t)*1000));
  OutU8(0x3FB,3);
  while (*p) {
    OutU8(0x3F8,*p++);
    Sleep(1);
  }
  Free(s);
}
```

Run this line for Talons. Keep the game open until the log records the
sample. The unused argument warning is harmless.

```c
Spawn(&VMMark);PopUp("WinMax;Seed(12345);#include \"::/Demo/Games/Talons\";",Fs);
```

For the idle desktop, run only `Spawn(&VMMark);`. In `serial.log`, a line
like `Test 357 11915` means 357 updates in 11.915 guest seconds, or
29.96 updates per second. Check that the program is drawing throughout
the interval. A dialog or an early return to the terminal invalidates
a gameplay sample. Guest time can drift from wall time. A window
update can repeat the previous picture. Use the [catalog](GameCatalog.md)
for a separate measurement against a host clock.

## QEMU

`make run-qemu` selects QEMU. An explicit `QEMU_ACCEL` on `make run`
also selects QEMU. The [DVD guide](Boot.md) covers KVM, WHPX and the
software fallback. The automated boot and raster checks continue to
use QEMU.
