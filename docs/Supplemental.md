# TempleOS supplemental discs

The standard DVD, bootable FAT32 image and original install DVD include all
three supplemental discs by Terry A. Davis under `/Home/Supplemental`.
The original post-install paths `~/Sup1`, `~/Sup2` and `~/Sup3` are also
installed in the default Home account, preserving original absolute paths,
disc trees and relative includes. These are independent copies because the
original filesystems do not provide directory aliases.

| Source image | Files | SHA-256 |
| --- | ---: | --- |
| TOS_Supplemental1.ISO.C | 294 | `fac6ce2eec2b928384ac9d1fec4d50904980f2af0e42775647afa01db1584923` |
| TOS_Supplemental2.ISO.C | 50 | `5130ab6a6261460d2e437b672cc64fdbedeadc3b92308a7bb61f76092397deaa` |
| TOS_Supplemental3.ISO.C | 2 | `dc1ed4de6f2a3be9ca129417b36d703e3d8831aae16546cec295e6c804442b01` |

Disc 1 supplies `Sup1Bin`, `Sup1Blog`, `Sup1CodeScraps`, `Sup1Distro`,
`Sup1Games`, `Sup1Graphics`, `Sup1HDAudio`, `Sup1Hymns`, `Sup1Snd`,
`Sup1Utils`, `Sup1Videos` and `Sup1Words`. Discs 2 and 3 supply
`Sup2Hymns` and `Sup3Hymns`.

`make test-supplemental-words` loads `~/Sup1/Sup1Words/HappyWords.TXT*`
with `GodInit`, as in Terry A. Davis's `Demo/AcctExample/TOS/TOSHolySpirit.HC`.
It checks all 702 words in order, tries invalid flags and a missing
drive, then reloads the list and restores the startup vocabulary.
The stock comparison uses the same file in a temporary RAM disk account.

To run `Sup1Words/GodDict.HC`, type these commands at the HolyC prompt.

```c
ExeFile("~/Snippets/RunGodDict.HC");
RunGodDict;
```

Each key prints a dictionary word. Esc or Shift-Esc exits. Line 13 of
the original program calls the word bitmap `chars_bmp_word`. Both the
V5.03 DVD and `Kernel/StrA.HC` use `char_bmp_word`. The launcher adds
the older spelling while `ExeFile2` runs the unmodified program and
removes it on exit or exception. A previous definition becomes visible
again. The words test checks both exit paths and hashes the strings,
including terminators, at 2,048 fixed offsets. The VMware document
probe runs the same check with the stock and UnholyOS dictionaries.

The 346 files are checked into their original disc directories under
`Home/Supplemental/` in the source tree.
The 282 original `.Z` archives are stored expanded so their HolyC and
DolDoc source can be read and edited with normal tools. The remaining
64 files retain their original bytes, including scripts and media.
Git does not convert their line endings. These are unmodified reference
assets, not maintained UnholyOS implementation files. Original attribution
and notices are retained in the imported material.

`Linux/SupplementalFiles.mk` records paths relative to `Home/Supplemental/`
and the original compression choices.
The common distribution build restores `.Z` names and compresses their
contents with the native archive format. The rebuilt archives may differ
in their compressed representation, but the expanded bytes must match.
The original images are not required to build UnholyOS.

With all three original images available, compare every imported file against
the discs before building media.

```sh
UNHOLYOS_SUPPLEMENTAL_MEDIA=/path/to/discs make test-supplemental-originals
```

This host check reads the three RedSea images, expands their archives and
compares all 346 payloads against the checked-in files. It also checks the
manifest paths and original compression choices, rejecting missing or extra
manifest entries. The target requires the original images only when requested.

`Misc/OSInstall.HC` already copies the entire DVD tree to each selected
installation partition with `CopyTree`. The supplemental directories
therefore follow the same installation path as the system files.
The native post-install utility skips the manual disc swaps when the
corresponding supplemental directories already exist in the account.

Run the full media check with:

```sh
make -j4 test-supplemental-media
make -j4 test-distro-boot
make -j4 test-post-install
make -j4 test-supplemental-install
make -j4 test-supplemental-raw
make -j4 test-supplemental-memory
make -j4 test-supplemental-binrep
```

The media check reads all 346 supplemental files in each layout from the
generated RedSea DVD and FAT32 boot image, expands the archives, and compares
the bytes against the checked-in files. It also checks every file shared by
the two images and compares the hard disk kernel and map with their build
outputs. The boot test reads examples from each
disc in both layouts, including the large uncompressed
`Sup1Blog/NumBible.TXT` file.
The post-install test checks that bundled accounts skip disc swaps and
accounts without the supplemental trees retain the original prompts.
The installation test copies the DVD tree to a disposable FAT32 disk in
QEMU using the installer's `CopyTree` operation. On this disk the test
raises `max_writes` from one to 128 sectors, enough for one `CopySingle`
buffer. It checks that the drive started at one and that the original
setting is back in place after the copy. The test compares every copied
file with the DVD, then checks the supplemental payloads against the source.
`make test-native-install-wizard` keeps the default limit for both
partition installs.

Terry A. Davis's `Misc/DoDistro.HC` selects the directories to ship.
The UnholyOS distribution DVD and hard disk leave out `Linux/Fixtures`.
The installer copies the whole disc, and some test filenames exceed the
25 characters accepted by `Kernel/BlkDev/FileSysFAT.UCPP` in `FAT32NameValid`.
Tests that read these files use `build/unholyos-probes.iso` with the same
kernel. Run `make test-distro-probes` to compare its contents with the
distribution DVD and the original test inputs.

The raw-file test executes the original `Sup1Utils/FileRaw.HC` and checks raw
archive reads, writes, exact-name lookup, file sizes, attributes and termination
on RedSea and FAT32. The same probe can be transferred to the pinned stock
DVD using `TestBoot --supplemental-raw-reference`; place a copy of the writable
FAT32 test image at `owned.img` in the capture directory first. On UnholyOS the
test also swaps in a Joliet DVD and reads a file through `ISO1FileRead`.
The probe checks that `DirContextNew`, `FileReadRaw` and `FileWriteRaw`
raise `Drv` when given an invalid drive letter, as on stock TempleOS.
Set `UNHOLYOS_SUPPLEMENTAL_MEDIA` to the directory containing all three
verified original disc images to extend either raw-file test. The guest
swaps each disc into drive `T:`, reads a hymn with and without archive
expansion, and writes a disposable raw copy on the RAM disk. The test
checks its raw and expanded bytes against the original read and checks
the expanded length and fingerprint against the checked-in source.

The kernel exposes the five original low-level read/write interfaces from
`Kernel/BlkDev/FileSysRedSea.HC`, `FileSysFAT.HC` and `FileSysISO.HC` through
HolyC stack adapters. The reads bypass archive expansion and the resident-file
cache, and writes use the existing filesystem's allocation and bounds checks.
The three raw readers validate the drive before clearing the size and
attribute outputs.
Once the reader locks the drive, it calls `DrvUnlock` on a hit or miss,
even if the task already held the lock. `Raw read locks F DONE` covers
both cases on RedSea and FAT32. The stock kernel omits the ISO9660
reader. The [Joliet comparison](ISO9660.md#directory-lookup) loads
that reader from Terry A. Davis's original source on the stock DVD.

`Raw resident F F DONE` checks how the original `Sup1Utils/FileRaw.HC`
and `Kernel/BlkDev/DskFile.HC` share Adam's cache on RedSea and FAT32.
`FileWriteRaw` inserts an archive. `FileRead` expands it through the
name without `.Z`. A resident `FileWrite` then replaces the payload in
the same entry. `FileReadRaw` returns the new compressed bytes, and a
nonresident raw write removes the entry.

`Raw write sectors 3F 3F 1 DONE` checks Terry A. Davis's
`RedSeaFileWrite` and `FAT32FileWrite` with buffers from `MAlloc`, `AMAlloc`
and `MAllocAligned`. The directory records the exact length. `FBlkRead`
sees the full last sector, including the byte that `FileReadRaw` replaces
with a terminator in its copy. On FAT32 the test reuses a two-sector
cluster and checks that a five-byte write leaves the second sector intact,
as in `Kernel/BlkDev/DskClus.HC` (`ClusBlkWrite`).

TempleOS reads complete sectors from the supplied pointer. UnholyOS
copies the last sector directly when the current task's or Adam's data
heap holds the entire rounded buffer. If it cannot verify that extent,
it copies the remaining file bytes and clears the rest of that sector.
The native check `Raw short buffers 1 1 1 DONE` covers a literal, a local
array and a short allocation with a misaligned start.

`make test-supplemental-raw` also boots a fresh guest for Terry A. Davis's
[`Sup1CodeScraps/Rezip.HC`](../Home/Supplemental/Sup1CodeScraps/Rezip.HC).
The [probe](../Linux/Fixtures/RezipProbe.HC) checks the 5,195-byte source
against its FNV-1a checksum, then builds three old archives on a disposable
FAT32 RAM disk. Each has a 20-byte header and a zero-based compression type.
`Rezip` converts the stored, seven-bit and eight-bit cases. The probe
compares the new bytes with `CompressBuf`, reads the expanded data and
checks that the temporary files are gone. Both guests print
`Legacy archives 7FF DONE`. Use `TestBoot --supplemental-rezip-reference`
with the stock DVD and a fresh capture directory to repeat the comparison.

Keep these utilities in separate tasks. Both declare the FAT32 externs.
Loading `Rezip.HC` after `FileRaw.HC` in the same task raises `UndefExt`
in `FileRead` on both systems. The converter also replaces `FileRead` and
`FileWrite` in its task and deletes the intermediate uncompressed file.

`make test-supplemental-memory` runs the four original sources in
[`Sup1CodeScraps/Mem`](../Home/Supplemental/Sup1CodeScraps/Mem).
The [probe](../Linux/Fixtures/SupplementalMemory.HC) checks the expanded
bytes, then runs `UncachedAlloc.HC.Z` and `UncachedAlias.HC.Z` in place.
The first program loads `Mem2Meg.HC.Z` relative to its own directory.
It uses the 2 MiB page tables selected by `Kernel/Mem/PageTables.HC`.
The test checks both cache bits, free-list reuse, a private heap on
an uncached page and both directions of the uncached alias.

`PageTableEntries.HC.Z` installs a page-fault handler and clears the
present bit for the VGA alias. The test repeats `PageTableDemo` with
a pending VGA flush so even a static screen gets a write. It checks
error code 2, the reported address inside the aperture, the present
bit and the restored interrupt entry. The result is
`Supplemental memory FF F DONE`. Use `TestBoot --supplemental-memory-reference`
to run the same files on the V5.03 DVD's RAM disk.

The same test compiles three unchanged drafts from `Sup1CodeScraps` in
order with `CCF_JUST_LOAD`. Both systems report the following errors.

| Source | Reported line | Diagnostic |
| --- | ---: | --- |
| [KUSB.HC](../Home/Supplemental/Sup1CodeScraps/KUSB.HC) | 92 | Invalid member at `uncached_heap` |
| [USB.HC](../Home/Supplemental/Sup1CodeScraps/USB.HC) | 75 | Undefined identifier at `;` after `NewLine` |
| [DocIDE.HC](../Home/Supplemental/Sup1CodeScraps/DocIDE.HC) | 275 | Invalid lvalue at `DOCT_BPT` |

[SupplementalScraps.HC](../Linux/Fixtures/SupplementalScraps.HC)
checks each exception, opens the reported line with `Ed` and checks
which declarations survive. `USB.HC` uses types from the first draft.
The expected result is `Supplemental drafts 3FFFFFF DONE`. The compiler
stops before these drafts can run as drivers.

The VMware document test runs [PaintingsProbe.HC](../Linux/Fixtures/PaintingsProbe.HC)
with the original [Paintings1.HC](../Home/Supplemental/Sup1Blog/Paintings1.HC)
and [Paintings2.HC](../Home/Supplemental/Sup1Blog/Paintings2.HC).
It loads the first script with `CCF_JUST_LOAD`, calls `Main` with a missing
HTML file and checks the message. It supplies three title and ID pairs
in the saved editor format for the second script. The test compares the
input, two-line sort and generated links byte for byte. A second input
has eight records with repeated headings. Two runs must keep each ID
with its title and produce the order D, G, F, B, C, H, A, E from the
original sort. Both guests print `Equal paintings 3F DONE` and
`Paintings FF DONE`.

## Circuit layout

`make test-supplemental-point-records` loads Terry A. Davis's original
[Circuit.HC](../Home/Supplemental/Sup1CodeScraps/Circuit.HC) from the
installed archive. It checks the integer and floating-point records,
then runs [CircuitLayout.HC](../Linux/Fixtures/CircuitLayout.HC).
The test covers rotations, bounding boxes, terminal positions, dragging,
node merges, wire connections, traversal, nearest points and route scores.
It checks the original behavior when a second connection goes upward.
The editor's interactive loop stays closed.

The VMware document test loads the same two sources in a child task.
The expected result is `Circuit layout FFF 1 DONE`.

## Run the complete Paintings macro

[PaintingsMacro.HC](../Linux/Fixtures/PaintingsMacro.HC) supplies
1,000 local HTML records in reverse order. The original first script
converts the file and posts 23,027 key messages. The test checks the
queue, consumes the opening editor command and calls `Ed` on the named
document. The remaining messages drive the editor through the repeat
searches and the final save. The second script reads that file, sorts
the records and generates the links. The guest compares every byte of
the three outputs, including the cursor in the last opening tag.
It never requests the website.

Set `TEMPLEOS_REFERENCE_ISO` to the unmodified V5.03 image and choose
a new directory on the host.

```sh
make vmware-paintings VMWARE_DIR=VMs/gallery
```

Start `TempleOS-Paintings/Boot.vmx` and `UnholyOS-Paintings/Boot.vmx`
in that directory. Leave the keyboards alone until both serial logs
reach `Gallery done 1`. The stock guest reads copies of the two original
scripts from B. The native guest reads them from `::/Home/Supplemental` on
the DVD. Each guest leaves its results in `B:/Gallery`.

```sh
make test-vmware-paintings VMWARE_DIR=VMs/gallery
```

The expected editor file is 79,894 bytes. The sorted file is 22,000
bytes and the links occupy 94,001 bytes. The reader also requires the
key checksum `BDC148E9AEE06966`, 2,001 scan codes, no unconsumed
messages and a return value of 2,000 from the second script.

## Other supplemental tests

`make test-supplemental-boot` runs two BIOS examples from the first disc.
It copies Terry A. Davis's original files to B and saves the guest output
in `build/supplemental-boot/`. The reference mode copies those same files
to a new RAM disk in V5.03.

```sh
build/Linux/TestBoot --supplemental-boot-reference qemu-system-x86_64 \
  /path/to/TempleOS.ISO build/supplemental-boot-reference
```

* [Dbg16.HC](../Home/Supplemental/Sup1CodeScraps/Dbg16.HC) provides
  real-mode routines for BIOS text output. The [caller](../Linux/Fixtures/Dbg16Boot.HC)
  sets up the stack and video mode, calls `DBG16_INIT` and prints
  `Dbg16 ready` with `DBG16_PUTS`. The test checks all 272 bytes of
  the compiled module, including its patch records. It boots the code
  from `Dbg16.iso` and compares the eleven VGA cells with the copy
  at physical address `0x500`.
* [NewOS.HC](../Home/Supplemental/Sup1Videos/NewOS.HC) supplies two
  boot stages. The [caller](../Linux/Fixtures/SupplementalBoot.HC)
  checks that A is a new 512 KiB RAM disk, formats it as FAT32 and
  calls `WriteKernel` and `InstallBoot`. The test boots the captured
  `NewOS.img` in a fresh VM. The BIOS loads the first stage at
  `0x7C5A`. That code reads sector `0x33` into `0x10000` with
  `INT 13h`. The test compares both code ranges with the disk and
  checks the `BR` and `OS` marks on the VGA page.

`make test-dictionary-marker` loads Terry A. Davis's unmodified
[`ACMisspell.HC`](../Home/Supplemental/Sup1CodeScraps/ACMisspell.HC)
from the supplemental files on the probe DVD. The
[probe](../Linux/Fixtures/ACReloadProbe.HC) checks that the search
wraps to the first misspelling, preserves both text entries and leaves
a caller's document lock in place. It then uses a RAM drive to check
missing and repeated word list loads and numbered definitions.
The expected results are `AC spelling F DONE` and `AC reload FF DONE`.

To run Terry A. Davis's
[`FileSysISO3.HC`](../Home/Supplemental/Sup1CodeScraps/FileSysISO3.HC),
open a new terminal and enter the following lines.

```c
ExeFile("~/Snippets/LoadISO3.HC");
sizeof(CISO3Tag);
```

The tag occupies 16 bytes. The [launcher](../Home/Snippets/LoadISO3.HC)
loads the original scanner into this task. It maps eight older names,
including the list and descriptor constants, and removes those definitions
on success or exception. `ISO3ClassRep` passes the data pointer before
the class name to the current `ClassRep`. The sample's volume routine is
available as `SupplementalISOInit`, leaving the kernel's `ISOInit` in place.
Read [the guest guide](../Home/Snippets/LoadISO3.DD) before scanning a
partition. The scanner changes the drive's recorded size in memory.

`make test-dvd-supplementary` checks the names and calls the
[scanner probe](../Linux/Fixtures/ISO3Probe.HC) after loading the
installed launcher. The [stock comparison](../Linux/Fixtures/ISO3Ref.HC)
also supplies the [full volume descriptor](ISO9660.md#volume-descriptors)
and reads the original supplemental file from the RAM disk.

The scanner reads synthetic descriptors from a disposable DVD. Both
guests check a terminated sequence with no partition and a second
sequence that points to a file set, a file, an extended file and a
file identifier. The test checks the five calls to `ClassRep` including
the partition itself, then verifies that the scanner released its locks.
The launcher maps the unused ISO13346 drive type to `FSt_UNKNOWN`. The
test calls the partition scanners directly. The sample's ISO13346 root
assignment is commented out, so mounting that filesystem remains open.

The [serial example](../Home/Supplemental/Sup1CodeScraps/Comm/CommTest.HC)
includes [Doc/Comm.HC](../Doc/Comm.HC) and runs `CommTest(1)`. It sends
`Testing` over COM1 at 9600 baud and prints the bytes that come back.
Follow [the Workstation setup](VMware.md#echo-the-supplemental-serial-example)
to run it with a local Windows echo program. Press and release a letter
to return to the prompt.

The BinRep test runs the original `Sup1Utils/BinRep.HC` against a small
guest-compiled TOSB module. The compiler seeds the patch-table `IET_*`
tags and `IEF_IMM_NOT_REL` flag from the pinned `Kernel/KernelA.HH`.
The AOT fixture asserts every value, and BinRep must report the absolute
address record and both exports before the module is loaded and its function
called. Both guests compile the same RAM disk project. It includes
`T:/Kernel/KernelA.HH` before the patch fixture. The stock comparison
(`--supplemental-binrep-reference`) transfers the original BinRep source
and the fixture to the RAM disk.

These checks establish packaging, file access and the exercised utility
behavior; they do not establish execution compatibility for every supplemental
application.

`make test-supplemental-hd-compile` runs the original
`Sup1HDAudio/HDInstall.HC` in a guest without an HD Audio controller.
It checks all semaphore numbers and the cache line size. Both Adam and
the caller change to the installer directory. Adam loads `Mem2Meg.HC`
and `HDAudio.HC`, and the caller defines `HDAudioScan`. The test checks
the three source links, the empty scan and both restored directories.

The stock comparison uses `--supplemental-hd-compile-reference`. With
`UNHOLYOS_SUPPLEMENTAL_MEDIA` set, it mounts the first supplemental
disc and copies the original files to a RAM disk. Without the images,
it transfers the same sources from `Home/Supplemental`. Stock Adam
loads the split waveform library with the class from `MakeSnd.HC`.
UnholyOS reads the installed files directly from its boot DVD.

The test checks twelve steps of the configuration graph, then runs
`Sup1HDAudio/HDCfg.HC::HDCfgSave` with an empty graph and a temporary
Home on the RAM disk. It reopens `HDAudioCfg.HC.Z` and reads the link
from the saved document. The tag still names
`::/TempleOS/Adam/Snd/HDCfg.HC.Z`. When that file is missing on the
boot drive, `DocLinkFallbackModule` looks for the installed source under
`::/Home/Supplemental/Sup1HDAudio`. The test reads the destination
and checks the link with `DocLinkChk`. The stock DVD keeps the same tag
without the installed destination. This check needs no audio hardware.

The example check loads `BeatFreq`, `Chords`, `Echo`, `Guitar`,
`PolyPhonic`, `SndScope` and `Synth` without starting playback.
`PolyPhonic` and `SndScope` use their own `#if __CMD_LINE__` guards.
The others use `CCF_JUST_LOAD`. The test supplies `PmtF64` as a
task-local name for `GetF64` while loading `BeatFreq` and removes it
afterward. In `Record.HC`, line 54 redeclares the `filename` argument
from line 51. Both compilers report a duplicate member at `=` with
the callers `&LexExcept MemberAdd PrsVarLst PrsStmt`. The test checks
that diagnostic and its source link. Recording remains untested.

`make -j6 test-supplemental-synth` exercises Terry A. Davis's original
`Sup1HDAudio/Examples/Synth.HC`. The example reads `msx` and `msy`.
Both guests reported an invalid lvalue at `msx` when compiling it directly.
The test uses `DefineLoad` to name `ms.pos.x` and `ms.pos.y` in the
current task and removes the two definitions after loading the example.
The file on the disc stays unchanged.

The probe draws four lines through the original waveform, frequency
and envelope callbacks. It runs `SynthFillBuf` eight times and
calls `DrawIt` on a 320 by 200 bitmap with the blinking labels disabled.
The three tables, eight stereo buffers and bitmap matched all 145,920
bytes from the pinned DVD. The guest loads the sources with `CCF_JUST_LOAD`
and skips codec initialization, the menu loop and hardware playback.

```sh
build/Linux/TestBoot --supplemental-synth-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/synth-stock
cmp build/synth-stock/waveform.bin build/supplemental-synth/waveform.bin
cmp build/synth-stock/frequency.bin build/supplemental-synth/frequency.bin
cmp build/synth-stock/envelope.bin build/supplemental-synth/envelope.bin
cmp build/synth-stock/samples.bin build/supplemental-synth/samples.bin
cmp build/synth-stock/drawing.bin build/supplemental-synth/drawing.bin
```

Running `make test-supplemental-runtime` compiles the original
`DblSpaceScan`, `Reindent`, `SortHeaders`, `CvtCmp` (including `FileRaw`)
and `CvtSong500` utilities. It also compiles `age.HC`, `deemed.HC` and
`allowed.HC` without starting playback. The original `CvtCmp1` and
`CvtCmp2` convert two legacy archives. The test checks the header and
payload of each 21-byte result.

`SupplementalHymnCheck.HC` runs the utilities on all 172 hymns. It counts
blank lines with `DblSpaceScan`, checks the edit count from
`CvtSong500Doc` against the count from `CvtSong500` and reads the saved
file. It then runs `UnzipCmp270` and checks that the uppercase name holds
the same bytes and the old name is gone. All writes go to a RedSea RAM
disk. The host reads one 80-byte record per file from guest memory. It
sorts the records by filename and compares the counts, lengths, content
fingerprints and rename results with TempleOS. Long utility output can
scroll past the left edge of the terminal without hiding the results.

For the full comparison on the stock DVD, set
`UNHOLYOS_SUPPLEMENTAL_MEDIA` to the directory containing the three
original discs and run the following command.

```sh
build/Linux/TestBoot --supplemental-runtime-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/stock-supplemental-runtime
```

Without that variable the stock test uploads the utilities and checks
only the three sample hymns from the source tree.

`make test-supplemental-reindent` runs the original public `Reindent` command
on a two-function file on a disposable RedSea RAM disk. It checks the saved
229-byte file (fingerprint `B1143E1D3AE47D08`) and the spawned Reindent
Servant's window bounds (1, 13, 78, 58) against stock TempleOS. The fixture
closes the servant after the command returns.

`make test-supplemental-editing` loads the original `SortHeaders.HC` and calls
`SortHeader` on a disposable RedSea RAM-disk header. It checks the exact
bytes of both help sections and their declarations. The original probe
reports `1 103 CF69814E91ED21A` with a blank line between them. When the
empty section falls in the middle, it reports `0 102 FBD2D1D5D157C03E`.
The zero means the result differs from the probe's 103-byte string. The
driver reads back `B:/Sort.HH` and checks every byte for the reported case.
`TestBoot --supplemental-editing-reference` transfers the original source
and the fixtures to the stock guest.

Both guests also run `SortHeaders` on disposable copies of all six files
under `B:/Kernel`, `B:/Compiler` and `B:/Adam`. The test saves every result
and compares it with the corresponding installed source. The original
`SHCompareSection` sorts the empty initial section by address. If it lands
between named sections, `SortHeader` skips one blank separator. We observed
this before `Debugging/Unassemble` in the stock guest and before `Bit` in
UnholyOS. The test checks every declaration and accepts at most one missing
blank line immediately before a help section in each file.

The same test runs Terry A. Davis's `Sup1Utils/CmpChk.HC` with its
default `~/Sup1/*` mask. It points Home at a temporary directory on B
and restores the old path after the scan. The directory contains plain
and compressed HolyC sources, a text file, one invalid source and an
unchanged copy of `Sup1Utils/PressKeyHelp.HC` in a subdirectory.

`CmpChk FF DONE` means the scan loaded the commands without running
their top-level statements, skipped the text file and produced one
file link to `B:/Check/Sup1/Missing.HC.Z`. In particular, the terminal
can find `PressKeyHelp` without entering its keyboard loop. This tests
the default search and error handling on a small tree. It does not
check every project on the disc.

`make test-supplemental-cyrillic-font` copies the original
`Sup1Utils/CyrillicFont.HC` to a RedSea RAM disk, verifies its expanded bytes
and executes it through both bitmap views. It checks the generated
`CyrillicFont.DD` against the stock length (2,209 bytes) and rolling
fingerprint (`78C169672F1909B7`). A separate HolyC probe reads those 96
definitions from the RAM disk, temporarily installs the font and draws
characters 0xA0 through 0xFF at all eight horizontal alignments. The
driver checks that the previous font returns and compares the 192 by 96
image with the individual bits of the generated definitions. It saves
the document and `cyrillic.raw` for byte comparisons.
For `TestBoot --supplemental-cyrillic-font-reference`,
set `UNHOLYOS_SUPPLEMENTAL_MEDIA` to the directory containing the verified
original disc images.

`make test-supplemental-movie-bmp` compiles the original
`Sup1Utils/FileBMP.HC` after verifying its expanded bytes. Unlike the
core version, its `GR2BMPLst` reads timestamps from hexadecimal GR
filenames. Two GR files with equal record timestamps but filenames 9,942
ticks apart produce three BMP frames at 10 fps. The test checks the final
640-by-480 composite, both source deletions and the absence of a fourth
frame. The reference mode uses the verified supplemental disc.
The [Workstation comparison](VMware.md) also runs the original
supplemental utility with fractional frame intervals. It deliberately
writes different timestamps into the GR headers so that using the
wrong date source changes the results.

`make test-supplemental-bmp-view` runs Terry A. Davis's original
`Sup1Graphics/VanGogh/BMPView.HC` with its relative include of
`Sup1Utils/FileBMP.HC`. With `Seed(12345)`, the test checks all four
dithered buffers for each image, including row padding. It also checks
the 300 by 215 pixel interior at (40,40) in all four VGA phases of each
view. Space advances from Cafe to Elephants and returns to the terminal.
The test checks the saved task settings and draw callback after exit.

To repeat the comparison on the pinned stock DVD, set
`UNHOLYOS_SUPPLEMENTAL_MEDIA` to the directory containing the original
disc images and run the following command. It copies the viewer, both
bitmaps and FileBMP from disc 1 to a temporary RedSea RAM disk.

```sh
build/Linux/TestBoot --supplemental-bmp-view-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/stock-bmp-view
```

`make test-bling` runs the original `Sup1Graphics/Bling.HC` with
`Seed(12345)`. The test drags the mouse beyond the control's upper edge,
then across all three sliders before releasing it. It compares the full
640 by 480 bitmap at startup, after the drag and after Space. Escape
restores the control list and task settings. `TestBoot --bling-reference`
transfers the unchanged program to the stock guest.

`make test-fill-tri` runs Terry A. Davis's `Sup1Videos/FillTri.HC` with
three mouse clicks at (160,120), (172,124) and (163,130). The program
times two passes each of 10,000 floating-point and fixed-point fills.
The test checks the bitmap before and after Space, then draws two larger
triangles that extend beyond the window. The floating-point version
colors 81,906 pixels and the fixed-point version colors 82,206. Each
640 by 480 bitmap has its own stock fingerprint. The test also checks
the x87 comparison, argument conversion and increment in both scanline
loops. `TestBoot --fill-tri-reference` runs the unchanged source on the
stock DVD.

`make test-supplemental-theme` plays Terry A. Davis's complete
`Sup1Graphics/TOSTheme.HC`. It checks the tempo and staccato, the order
of all 252 speaker events, silence at exit and restoration of the desktop
callbacks and task settings. The window update count covers live playback.
After playback the test calls the original `DrawIt` at beats 0, 6, 12 and
28 with `Seed(12345)` and the seven birds back at their initial offsets.
It checks every pixel and depth value in the four 640 by 480 buffers.

For a hardware comparison set `FRAME_ACCEL=kvm` for both runs. On a
Core i7-13700H with QEMU 8.2.2, stock TempleOS produced different
color and depth hashes under KVM at beats 12 and 28, when the title
appears. The KVM test uses those DVD captures. The original TCG
expectations remain in place. UnholyOS matched all four KVM color
buffers and all four depth buffers byte for byte on that host.

`make test-supplemental-hymns test-supplemental-hymns-hd` runs all 172
hymns on the RedSea DVD and a snapshot of the FAT32 boot image. Each preview
uses `SingleSong` from `Apps/Psalmody/JukeBox.HC` in a fresh task. The
test checks for the compiled `Song` function, records the first sounding
note, stops the task and checks that the speaker falls silent. It compares
the sorted filenames and opening notes with the stock results for each
disc. The previews stop before the rest of each score plays.

`HymnDrawProbe.HC` also starts `abiding.HC` and `mightest.HC` with seed
12345. At the first note it suspends the preview task and calls the song's
own drawing function on a 640 by 480 canvas. The test checks the 256 beams
and the rotating flower against the original DVD at beats 0, 0.125, 0.625
and 3.375. The raw captures contain four consecutive indexed frames per
song. The preview resumes before the test stops the task.

`Sup1Hymns/battlehymnsolo.HC` reads binary 1 from
`::/Demo/Graphics/SpritePut.HC.Z` through `DocBinPtrRst` in
`Adam/DolDoc/DocBin.HC`. The distribution includes that source and its
companion `SpritePutExt.HC.Z` on the boot volume. The guest reads both
archives and the test compares their expanded bytes. The stock test copies
each hymn directory to a RedSea RAM disk, then restores the boot DVD
before starting the previews.

To run both comparisons on TempleOS with the original discs, use

```sh
export UNHOLYOS_SUPPLEMENTAL_MEDIA=/path/to/discs
build/Linux/TestBoot --supplemental-theme-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/stock-theme
build/Linux/TestBoot --supplemental-hymns-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/stock-hymns
```

All nine `Sup1Games` projects have interactive regression tests using their
unmodified HolyC sources:

```sh
make -j4 test-sup1-b17 test-sup1-coach test-sup1-flappy \
  test-sup1-missile-defense test-sup1-rocks test-sup1-chess \
  test-sup1-dining-stars test-sup1-pilgrims test-sup1-after-egypt
```

They exercise steering, bomb release, sprite animation, flapping and collision,
missile launch and restart, Rocks' ODE-driven movement and shield toggle, and
Chess's player selection and cursor. DiningStars exercises the floor-plan
editor, wall rendering jobs and forward and backward movement. Pilgrims loads
its original map and vector-map source, sails, zooms and restarts. AfterEgypt
loads its original `Run.HC` project and sprite data, renders two camp scenes,
opens the court menu, selects Show Mercy and quits through the turn menu.
The test checks that the animation, drawing and music tasks and saved task
settings return to their initial state, and that the terminal still evaluates
HolyC expressions. These projects run from `/Home/Supplemental` on UnholyOS.
B17, Coach and Flappy additionally
render fixed poses into a 640-by-480 device context. The tests compare the
entire pixel buffer against fingerprints captured from stock TempleOS 5.03,
including Flappy's zero and 363 collision counts. These checks do not cover
every game state, Chess's AI or AfterEgypt's other turn choices.

Five launch commands on the first disc refer to an older installation.
The original macros and the commands in `DoChess`, `DoRocks` and `DoBling`
can still use those names. The editor and the HolyC include reader first
look for the requested file. If it is missing on the boot drive, they use
the corresponding source under `::/Home/Supplemental`.

| Original path under `::/TempleOS` | Installed source under `::/Home/Supplemental` |
| --- | --- |
| `Demo/Games/Chess` | `Sup1Games/Chess.HC.Z` |
| `Demo/Games/MissileDefense` | `Sup1Games/MissileDefense.HC.Z` |
| `Demo/Games/Rocks` | `Sup1Games/Rocks.HC.Z` |
| `Apps/Pilgrims/Run` | `Sup1Games/Pilgrims/Pilgrims.HC.Z` |
| `Demo/Graphics/Bling` | `Sup1Graphics/Bling.HC.Z` |

The include reader uses the installed filename for `__DIR__`. Pilgrims
then finds `GrVectMap.HC` and `NewEngland.GR` beside its source.
The tests repeat the input and display checks from the direct launches.
They type the commands from `DoChess`, `DoRocks` and `DoBling` at the
prompt. For Missile Defense and Pilgrims they pass the popup macro text
to `ExePutS` in the test task. Both macros end at the closing quote.
At an interactive prompt the compiler waits for another line.

```sh
make -j4 test-sup1-chess-include test-sup1-missile-defense-include \
  test-sup1-rocks-include test-sup1-pilgrims-include test-bling-include
```

For a stock comparison, append `-reference` to the direct launch mode
in `TestBoot` and supply the pinned `TOS_Distro.ISO` (SHA-256
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`).
The test transfers the original expanded game files, including their sprite
data and Pilgrims' map dependencies, into a guest RAM disk. For AfterEgypt,
set `UNHOLYOS_SUPPLEMENTAL_MEDIA` to the directory containing the verified
`TOS_Supplemental1.ISO.C`; the reference test mounts that disc, copies the
entire 24-file project with `CopyTree`, then restores the stock boot DVD.
Both systems use QEMU's `pc` machine with one
`qemu64` CPU and 512 MiB of RAM.

To reproduce the import in an empty directory, build the host
`SupplementalMedia` tool and extract each of the three verified images:

```sh
make build/Linux/Bootstrap/SupplementalMedia
build/Linux/Bootstrap/SupplementalMedia extract /path/to/TOS_Supplemental1.ISO.C /path/to/empty-directory
build/Linux/Bootstrap/SupplementalMedia extract /path/to/TOS_Supplemental2.ISO.C /path/to/empty-directory
build/Linux/Bootstrap/SupplementalMedia extract /path/to/TOS_Supplemental3.ISO.C /path/to/empty-directory
```

The tool refuses to replace existing files and prints the corresponding
manifest entries. The filesystem layout follows `CRedSeaBoot` and
`CDirEntry` in the pinned TempleOS `Kernel/KernelA.HH`.
