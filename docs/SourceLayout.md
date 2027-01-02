# Source layout and translation

The reference is [TempleOS commit c26482bb6ad3f80106d28504ec5db3c6a360732c](https://github.com/cia-foundation/TempleOS/tree/c26482bb6ad3f80106d28504ec5db3c6a360732c). Each subsystem should remain recognizable by its path, symbols, data records, and division of work. The current tree implements part of that design; matching a filename does not establish behavior or complete structural parity.

Keep the reference in a separate checkout outside the UnholyOS source tree. Verify its revision with the Git Human Workflow helper before comparing it, and leave its files unchanged. Reference source paths in this document are relative to that checkout.

Compare imported HolyC and DolDoc files by Git blob ID. A Windows checkout
can add carriage returns even when its working tree is clean. The opcode
dictionary, Adam startup sources, TimeClock and the imported text demos
retain the pinned line endings. The graphics demos `Extents.HC`,
`SpriteText.HC`, `SpritePlot.HC`, `RotateTank.HC`, and `EdSprite.HC` use the original DVD
files to preserve their embedded records. The Personal Menu also uses the DVD copy.

Terry A. Davis's `Demo/Graphics/EdSprite.HC` is the byte-for-byte expansion
of `EdSprite.HC.Z` on the TempleOS DVD. The pinned Git copy lacks eleven
`0x05` bytes in the binary section, leaving its DolDoc attachment lengths
out of step with the file. The DVD copy retains all twelve input records
and has SHA-256 `493c50b17bcb0009b5ffbaf75e35ffd0c01bc499fec246bf35009359870b1efa`.
`make test-sprite-outline` checks the twelve bitmap attachments from the
original source. On both systems `Cmp` reports two errors at the first
embedded sprite on line 53. The test also writes a separate copy with
parentheses around each binary token. Both systems compile that copy
and produce the same twelve bitmaps when they load the module.

`Adam/MakeAdam.UCPP` compiles Terry A. Davis's original `Adam/AExts.HC`
first, following `Adam/MakeAdam.HC`. Startup calls it through the loaded
compiler module, leaving room below the relocated DVD loader. The compiler keeps existing typed
native bindings where available. `Adam/DolDoc/DocNew.asm` adapts
`DocEntryDel`, `DocEntryCopy` and `DocInsEntry` to the HolyC stack ABI.
The loaded compiler module exports the adapters and calls the native
DolDoc routines. `DocNew.UCPP::DocInsEntryCpp` holds the document lock,
removes soft line breaks up to the next hard break, and advances the
cursor when its soft break is removed. Inserting before the document
sentinel skips the empty scan. The compiler reuses the typed functions
when it reads the unchanged forward declarations in `Adam/AExts.HC`.

After the graphics includes succeed, `MakeAdam` publishes the declarations
in Adam's original table. It calls `AdamServices` in `StartOS.UCPP` with
Adam still in `/Adam`. The compiler module supplies the caller. The kernel
owns the devices.
The callback finishes graphics and sound, sets up windows and God input,
then calls `Adam/DolDoc/MakeDoc.UCPP`. As in `Adam/DolDoc/MakeDoc.HC`,
the clipboard exists before the keyboard and output hooks go live.
`RLf_DOC` follows those hooks. The callback then initializes controls,
installation lists and AutoComplete. Back in the compiler module, Adam
runs `MakeGod` before loading `ADefine`. The mouse callbacks are in place
before `DocTermNew`.

The kernel and compiler module each assemble their part of `DocNew.asm`
and `DocFile.asm`. The compiler registers the 28 HolyC signatures in
`RuntimeDocNew.inc` and `RuntimeDocFile.inc`. Their source links point to
the declarations in Terry A. Davis's original files. `DocEntryNewBase`
takes all six arguments and combines the caller's flags with the defaults
for the low byte of the entry type. Before DolDoc starts, the early text
writer supplies `DOCEF_TAG`. The editor uses the live defaults for new
text and for the suffix after a selection.

`Kernel/KernelChar.inc` lists the character codes, scan codes and bit
positions from `Kernel/KernelA.HH`. The C++ header uses the values directly.
The compiler keeps the original expression text for `Define` and links
each name to the corresponding line under the Char help heading.

The `winmgr` declaration uses the existing native record, and the DolDoc
declarations use `RECALCt_NORMAL` from `Kernel/KernelA.HH`.

The nine routines in Terry A. Davis's `Adam/AutoComplete/ACFill.HC` link
to the installed definitions. The dictionary routines use the
`AutoComplete/Dictionary` help index. `ACFillIn` and `ACMan` use
`AutoComplete`. The native headers keep these definitions and
`WinCursorPosSet` visible when Adam reads the forward declarations in
`AExts.HC`. The slider template functions and the three button and slider
records are private to match `CtrlsSlider.HC` and `CtrlsBttn.HC`.
The editor can open both `MN:ACMan` and the native implementation at
`FF:::/Adam/AutoComplete/ACFill.UCPP,void ACMan(`.

The compiler module also supplies HolyC stack adapters for `WinCursorPosSet`,
`DocUpdateTaskDocs`, and `DrawCtrls` in `Adam/WinMgr.asm`,
`Adam/DolDoc/DocRecalcLib.asm`, and `Adam/Ctrls/CtrlsA.asm`. The cursor routine
uses the document's previous viewport offsets and the task scroll to place
the cursor. Its lookup-only mode leaves both in place. In `Adam/Ctrls/CtrlsA.HC::DrawCtrls`, the alias
exists even for an empty queue. A visible border control expands the window,
updates its derived coordinates and releases the lock before calling its
drawing routine. The reverse adjustment and `DCDel` run only on return.
If the callback throws, the border stays expanded and the alias stays
on the window owner's heap.

`Adam/AutoComplete/ACFill.asm` binds `ACDFillin`, `ACDDef`, `ACFillIn`, and
`ACMan` to the native routines in `Adam/AutoComplete/ACFill.UCPP`. The original
declarations supply the optional popup parent. Dictionary choices start at
zero and symbol choices start at one, as in `Adam/AutoComplete/ACFill.HC`.
`Adam/AutoComplete/ACTask.UCPP::ACDocRst` now resets the document with
`DocRst`, preserves the task's existing right and bottom bounds when setting
the new origin, and hides the cursor, following `ACTask.HC`. The
`test-autocomplete-reset` boot test exercises a stale form flag and visible
cursor before typing a new prefix. Both native toolchains and the original
DVD report the same reset flags (`0x1000400C00`); the test checks the form,
minimum-size and cursor flags, not exact pane dimensions.

UnholyOS extends `Adam/DolDoc/DocRecalc.HC::DocRecalc` for C++, UnholyC++
and NASM. Files ending in `.UCPP` or `.UHPP` use C++ highlighting plus
guest types such as `U64`, `I64` and `F64` and constants such as `TRUE`.
Extension matching ignores case.
`DocSource.UHPP` selects the mode by the last extension. `DocSource.UCPP`
uses the existing cell palette and carries comment and quote state between
entries. In these source modes the comment depth byte holds the opening quote
while a string is active. HolyC keeps the original `DocHighlight` interface
and nested comments. `DocFile.UCPP::DocRead` treats dollars as text, omits
cursor markers and chooses LF or CRLF from the first newline. Saving a file
with mixed line endings normalizes them to that choice.

`Adam/DolDoc/DocBin.asm` and `Adam/DolDoc/DocPutS.asm` supply the stack adapters
for `DocBinFindNum`, `DocBinFindTag`, `DocBinDel`, `DocBinPtrRst`, `DocDump`,
`DocD`, `DocDm` and `DocPutLine`. The binary delete
operation releases the resource when the last user drops it. `DocHex.UCPP`
implements the hex paths from `DocRecalc.HC` and `DocChar.HC`. It clips each
row once using the window and screen bounds from
`Adam/Gr/GrTextBase.HC::_TEXT_CHAR`. Spaces between hex pairs leave the
underlying cells intact. The cursor search checks the closest full row and
the last row. `DocChar.HC::EdCharIns` subtracts ASCII `0` from the key as a
signed value, so typing `/` over a low nibble writes `0xFF` and advances the
cursor. Edits outside the backing range are ignored. `DocHex.UCPP` and
`DocPutSExtras.UCPP` run in the loaded compiler module to keep the kernel below
the relocated DVD loader.

`DocPutSExtras.UCPP` also contains `DocDm` and `DocD`. Both call `DocPut`,
`DocLock`, `DocPrint` and `DocRecalc` through the HolyC frame. They leave
the live buffer in the new hex entry, advance the cursor past it and
unlock the document only if they acquired its lock.

The nine output and dump functions from `Adam/DolDoc/DocPutS.HC`
carry their definition lines and help indexes. `DocD` is public and
`DocDump` stays local to Adam. Their earlier declarations in `AExts.HC`
leave the definitions visible. The three variadic print functions keep
the two named arguments before the HolyC argument count and values.

[DocPutS.UCPP](../Adam/DolDoc/DocPutS.UCPP) selects one writable
delimiter table per call. `DOCF_PLAIN_TEXT_TABS` takes precedence over
`DOCF_PLAIN_TEXT`. The rich text table also recognizes the dollar sign.
With `DOCF_NO_CURSOR`, a run before a delimiter drops only cursor bytes.
The final run follows Terry A. Davis's [StrUtil](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Kernel/StrA.HC#L519)
with `SUF_REM_CTRL_CHARS`. It keeps control characters marked as white
space, including tabs in the default table. The scanner stops at a NUL
or the end of its input and copies the filtered bytes into the document
task's heap. This lets callers pass a read-only slice.

`DocPrintPartial` sends the whole buffer through `DocPutKey` when the
cursor starts in a data field. Elsewhere it checks the current flags
and `char_bmp_safe_dollar` between runs. A key callback may move the
cursor or change the flags before the next character.

The distribution includes Terry A. Davis's original `Demo/Graphics/SpriteRaw.HC`
from the pinned source. It matches the stock DVD's 808-byte uncompressed file.
`make test-sprite-raw` runs it from the ISO and checks the raster produced by
`Sprite` for the packed stack record, including the lines and flood fill.

`make test-sprite-collision` runs Terry A. Davis's original
`Demo/Graphics/Collision.HC`. It checks that Esc restores the draw callback.
At the centered and separated pointer positions, the original callback
produces collision counts of 236 and 0 and matches both 284,544-byte stock
rasters. Use `build/Linux/TestBoot --sprite-collision-reference qemu-system-x86_64
/path/to/TOS_Distro.ISO build/sprite-collision-reference` to repeat the stock
PC test with one qemu64 vCPU and 512 MiB.

`make test-lattice` runs Terry A. Davis's original `Demo/Graphics/Lattice.HC`
from the pinned source. It checks the turtle preview after setting width,
speed, turn angle and layer, then compares the raster after Space, left
click placement, and right drag aiming. Startup and Enter both reach the
same stock idle raster with reset controls. Esc restores the terminal's
menu and draw callback.

The DVD also includes Terry A. Davis's unmodified `Demo/Graphics/LowPassFilter.HC`.
`make test-low-pass-filter` compares the five plots with stock TempleOS and
checks the result bits of `Adam/AMathODE.HC::LowPass1` for a rounding-sensitive
input. The UnholyOS assembly rounds the first product to binary64 and keeps
the second product on the x87 stack until the addition, as the stock compiler
does.

Terry A. Davis's original `Demo/Graphics/Bounce.HC` animates 16 points using
fixed-point coordinates. The packaged file matches the pinned Git blob and
the 782-byte file read from the stock DVD.
`make test-bounce` checks that the animation changes the canvas, Esc returns
control to the shell, and all 16 velocity pairs match stock TempleOS for the
same seed.

The distribution preserves Terry A. Davis's original `Demo/Graphics/ScrollBars.HC`,
including its embedded tree bitmap. `make test-scroll-bars` drags both thumbs
and compares the map origins and tree and border rasters with stock TempleOS.
`Kernel/KTask.HC::TaskDerivedValsUpdate` uses the `fp_update_ctrls` hook installed
by `Adam/Ctrls/CtrlsA.HC`. UnholyOS exposes the same HolyC callback slot and
calls the native routine directly when the slot points to its default adapter.
Window stacking, resizing and border changes call this hook with the task lock
held, as do the scrollbar and view-angle control constructors. Exceptions from
derived-value and hit-test callbacks unwind through their HolyC caller.

## File mapping

Preserve the spelling and case of the reference directories and basenames. Use `.UCPP` for UnholyC++ implementations, `.UHPP` for declarations, and `.asm` for extracted assembly. A mixed HolyC source file can map to both an UnholyC++ file and an assembly file when it contains both kinds of implementation.

| TempleOS source | UnholyOS location | Responsibility |
| --- | --- | --- |
| `Kernel/KernelA.HH` | `Kernel/KernelA.UHPP`, `Kernel/KernelA.inc` | Runtime records and constants, with assembly declarations where needed |
| `Kernel/KStart16.HC`, `KStart32.HC`, `KStart64.HC` | Corresponding `.asm` files under `Kernel/` | Firmware entry and CPU mode transitions |
| `Kernel/Mem/PageTables.HC` | `Kernel/Mem/PageTables.asm`, `PageTables.UCPP` | Early page tables and memory mapping |
| `Kernel/KMain.HC` | `Kernel/KMain.UCPP` | Kernel initialization and startup |
| `Kernel/KCfg.HC` | `Kernel/KCfg.UCPP`, `KCfg.asm`, `KCfg.HH`, `KCfgImage.UHPP`, `KCfgExpr.UHPP` | Guest configuration prompts, HolyC declarations, boot records and size expressions |
| `StartOS.HC` | `StartOS.UCPP` | Boot-volume script or native Adam startup after the compiler loads |
| `Kernel/KLoad.HC` | `Kernel/KLoad.UCPP`, `KLoadRecords.UHPP`, `KLoadExports.UCPP`, `KLoad.asm` | TOSB loading, patch records, module registration, kernel exports, and the public HolyC `Load` adapter |
| `Kernel/KDefine.HC` | `Kernel/KDefine.UCPP` | String and list definitions, lookup, formatting, undefined-name exceptions, and packed color conversion as implemented |
| Compiler imports in `Kernel/Kernel.PRJ`, guarded-import guidance in `Kernel/KExts.HC` | `Kernel/KExts.UHPP`, `KExts.UCPP`, `KExts.asm` | Typed native reverse imports and guards for the separately loaded compiler |
| `Kernel/BlkDev/*.HC` | Corresponding `.UCPP` files under `Kernel/BlkDev/` | Block devices, paths, files, and filesystems as implemented |
| `Compiler/*.HC` | Corresponding `.UCPP` and `.asm` files under `Compiler/` | HolyC scanning, parsing, code generation, execution, and explicit C++ ABI adapters as implemented |
| `Adam/DolDoc/*.HC` | Corresponding `.UCPP` files under `Adam/DolDoc/` | Native document records and operations as implemented |
| `Adam/ADefine.HC` | `Adam/ADefine.UCPP` | Startup document name definition |
| `Adam/Opt/Boot/BootDVD.HC` | `Adam/Opt/Boot/BootDVD.asm` | DVD boot loader |
| `Adam/Opt/Boot/BootRAM.HC` | `Adam/Opt/Boot/BootRAM.UCPP`, `BootRAM.asm` | High-memory copy and HolyC software reboot command |
| `Adam/Opt/Boot/BootMHD.HC`, `BootMHD2.HC`, `BootHD.HC` | Corresponding `.asm` files under `Adam/Opt/Boot/` | BIOS master boot record, partition menu, and volume boot record. See [hard-drive boot](HDBoot.md) for the handoff and remaining installer work. |
| `Adam/Opt/Boot/BootHDIns.HC` | `Adam/Opt/Boot/BootHDIns.UCPP`, `BootHDIns.asm`, `BootHDInsCmd.UCPP`, `BootHDInsCmd.asm` | Builds the HolyC projects or configures the native kernel and installs the partition record |
| `Adam/Opt/Boot/BootDVDIns.HC` | `Adam/Opt/Boot/BootDVDIns.UCPP`, `BootDVDIns.asm` | Shares the installer build sequence and stages the DVD kernel |
| `Adam/Opt/Boot/MakeBoot.HC` | `Adam/Opt/Boot/MakeBoot.UCPP`, `MakeBoot.mk` | Loads HolyC boot path definitions and groups the native installer sources |
| `Adam/Opt/Utils/MakeUtils.HC` | `Adam/Opt/Utils/MakeUtils.UCPP`, `MakeUtils.mk` | Groups the native utilities and binds HeapLog and MemRep from the original source files |
| `Adam/Opt/Utils/TOS.HC` | `Adam/Opt/Utils/TOS.UCPP`, `TOS.asm` | Post-install registration, supplemental media, account setup, and deferred boot |
| `Adam/Opt/Boot/BootMHDIns.HC` | `Adam/Opt/Boot/BootMHDIns.UCPP`, `BootMHDIns.asm` | Guest installation, backup, restoration, and clearing of the master boot record |
| `Adam/Opt/Boot/DskISORedSea.HC` | `Adam/Opt/Boot/DskISORedSea.UCPP`, `DskISORedSea.asm` | RedSea ISO construction and the guest's stage-one image |
| `Adam/Opt/Boot/DskISO9660.HC` | `Adam/Opt/Boot/DskISO9660.UCPP`, `DskISO9660.UHPP`, `DskISO9660.asm` | ISO construction, path records and HolyC stack adapters |

Use `Kernel`, including its capital K, in the filesystem, include paths, and build definitions. An existing Windows checkout can retain an older lowercase directory name even when Git tracks the correct case. Check actual directory names when preparing a Linux build.

`Linux/` holds C++ host support and verification programs. `Linux/BootProbe.cpp` runs inside the guest and contains the boot reports and fixture checks consumed by the host's `TestBoot.cpp`. Module loading and import checks live in `Linux/BootModuleProbe.cpp`. Kernel configuration checks live in `Linux/BootKernelCfgProbe.cpp`. Speaker and recording checks live in `Linux/BootSoundProbe.cpp`. These files share declarations in `Linux/BootProbe.hpp` and build with the freestanding guest flags through `GUEST_TEST_SRC`. `Linux/Fixtures/` holds HolyC source and binary inputs. `Kernel/SerialDev/Serial.UCPP` and `SerialBoot.asm` provide serial diagnostics without a matching reference file. `Adam/DolDoc/DolDoc.UHPP` and `Kernel/Compress.UHPP` are additional C++ declarations. These additions support the translation and its tests; they do not represent completed TempleOS subsystems.

`Compiler/Compiler.bindings` is an explicit ELF-to-guest symbol manifest
for the host build. The Makefile builds the compiler's 17 C++ and four
assembly objects separately from the kernel and converts their combined
object to `build/Compiler/Compiler.BIN`. Every ISO includes that file at
`/Compiler/Compiler.BIN`. The pinned `Compiler/Compiler.PRJ` instead
uses HolyC's project compilation and import directives.

## Structure and style

Keep each source function's responsibility with its corresponding subsystem. Retain the reference's function and record names and relative order where possible. Use explicit adapters for C++ entry points that must cross the HolyC ABI. Some current internal entry points have a `Cpp` suffix while the guest exports retain the reference names.

C++ requires declarations, casts, and calling-convention adapters that HolyC does not. Use the closest valid C++20 form while preserving the reference behavior and binary layouts. Keep the implementation procedural. Hosted tools can use the C++ standard library for filesystem and process access.

The reference uses two-space blocks, opening function and class braces on the next line, compact operator and comma spacing, and tabs for alignment. NASM files preserve uppercase Intel instructions and registers. The formatter expresses only part of this style. Existing C++ still uses standard type spellings such as `int64_t`, `uint8_t`, and `double`; these have not been converted throughout the tree to TempleOS-style names. Type spelling changes need explicit size and layout checks where records cross the guest ABI.

## ISO records

The RedSea ISO writer maps to `Adam/Opt/Boot/DskISORedSea.HC`. Its reference symbols include `FillU16Palindrome`, `FillU32Palindrome`, `CElTorito`, `RedSeaISO9660Stage1`, and `RedSeaISO9660`. The shared descriptor records come from `Kernel/KernelA.HH`. The host tool in `Linux/Bootstrap/MakeISO.cpp` and the guest use the same descriptor and loader patch functions.

`Adam/Opt/Boot/DskISO9660.HC::ISO9660ISO` takes a file mask and preserves
the selected names and the reference's order of file and directory
extents. The pinned source uses undefined `CISO1*` record types and
`Adam/Opt/Boot/MakeBoot.HC` leaves the writer unloaded. The native
implementation uses ECMA-119 root offsets and volume timestamp
fields and marks the wide-name descriptor as Joliet. The optical drive
reader accepts that root offset alongside the older descriptor layout.
The writer runs in the loaded compiler module to leave room for the
relocated DVD loader in low memory.
`Compiler/KernelRecords.UCPP` registers the CD/DVD classes and
[`KernelISORecords.inc`](../Compiler/KernelISORecords.inc) lists their
members. `DskISO9660.UHPP` supplies the 32-byte `CCDVDUserData` and the
inferred ten-byte `CISO1PathEntry`. `Kernel/BlkDev/FileSysISO.UHPP`
supplies the seven-byte `CISO1Date`, 34-byte `CISO1DirEntry` and
2,048-byte `CISO1PriDesc`. The nine-argument `DVDFileCreate2`
and the image writer share the [directory encoder](ISO9660.md#directory-records).
The reader accepts both packed and padded names. The four-argument
`DVDTableLen` and eight-argument `DVDFillPathTable` use the original
parameter order. The [path table checks](ISO9660.md#path-tables) compare
their output with the routines compiled in the stock terminal.
The compiler's `File/CD DVD` help entries open the original declarations
of `CCDVDUserData`, `DVDFileCreate2`, `DVDTableLen`, `DVDFillPathTable` and `ISO9660ISO`
in `/Adam/Opt/Boot/DskISO9660.HC.Z`. The DolDoc symbol index
opens the native definitions in `DskISO9660.UHPP` and `DskISO9660.UCPP`.
See [ECMA-119](https://ecma-international.org/wp-content/uploads/ECMA-119_5th_edition_december_2024.pdf)
and [guest DVD authoring](ISO9660.md) for the format and runtime checks.

`Kernel/BlkDev/FileSysISO.UCPP` reads single-extent Joliet files and
walks directories one sector at a time. It follows
`FileSysISO.HC::ISO1FromName` by exposing the single-byte identifier and
discarding its version suffix. `DskCDDVD.UCPP::ISOInit` records the
identifier format in the native drive table. This distinguishes Joliet
from primary byte identifiers on SATA and from raw optical media.
`CDrv.file_system_info_sect` stays zero on the optical drive, as in
TempleOS. Changing or ejecting the disc clears the old format.

`FileSysISO.asm` exposes the HolyC entries for date conversion, names,
directory records, lookup, file reads, directory selection and enumeration.
`FileSysRedSea.asm` and `FileSysFAT.asm` also keep the lookup, read and
write adapters beside their respective filesystem implementations.
The seven adapters moved from `Kernel/KUtils.asm` use the same
`HOLYC_CPP` frames and remove five arguments for lookup and read or
seven for write. The kernel symbol map records their new addresses.
The [directory probes](ISO9660.md#directory-lookup) compare lookup
results with the original routines compiled on the stock DVD.

`Adam/Opt/Boot/MakeBoot.UCPP` registers the definitions in the include order
of Terry A. Davis's `MakeBoot.HC`. The DVD and hard drive installers each
declare a private `MakeAll`. They have separate entry points and source links.
Both build the compiler before the kernel. A lookup by name finds the hard
drive version first. The same rule leaves the two-block `MODULE_SIZE` from
`BootMHD2.HC` in scope. Later expansions of `BOOT_HIGH_LOC_HD` and
`BOOT_HIGH_LOC_MHD` yield segment `0x96A0`. The earlier `DefinePrint` calls
recorded the one-block address `00096C00` in both document definitions.

The exported `BHD_CODE`, `BHD_BLK_CNT`, `BHD_DAP_BLK` and `BHD_END` labels
point into the writable loader template from `BootHD.asm`. An eight-byte
trailer after the 512-byte sector supplies the maximum block count and
the offsets of the count, disk address and end of code. The installer
patches the template and copies the code through `BHD_END` under one lock.
It releases the lock before writing the sector. The trailer stays in memory.

`Linux/Fixtures/BootLabels.HC` checks the duplicate definitions, paths,
addresses and label order. The partition test reads the patched count and
block address through those labels and compares them with the installed
sector. `Linux/Fixtures/BootMakeAll.HC` calls both entries on a RAM disk
and checks a different pair of output bytes after each build. It also
checks the 48-byte output files, patch offsets and terminators when
both projects are missing and when only the kernel project is absent.
The [disk installers](HDBoot.md) check the inputs before calling `MakeAll`.

The distribution also carries Terry A. Davis's unchanged `BootDVDIns.HC`,
`BootDVD.HC`, and `DskISORedSea.HC` from the pinned reference at their
original paths. `make test-dvd-installer-source` loads the installer and
its includes through the guest compiler and checks the DVD loader labels,
boot constants, and ISO record layout exposed to HolyC. The installer
writes a RedSea image, and the test checks its loader and the patched
sector address of the stage-two file.
The test boots `build/unholyos-test.iso` with QEMU using `-machine pc
-cpu qemu64 -smp 1 -m 512 -boot d` and expects `DVD installer 7F DONE`.

The startup dictionary also exposes the six functions and the 64-byte
`CElTorito` class from `DskISORedSea.HC`. Only `RedSeaISO` is public.
The [RAM disk probe](../Linux/Fixtures/RedSeaBootProbe.HC) checks the
catalog fields, both byte orders of each palindrome and the loader
patch for a file on the RAM disk. `RedSeaISOPass1` adds the file sizes
and directory records in bytes. Its unsigned rounding wraps as in
`Kernel/KMathB.HC::CeilU64`. When creating an image, the builder also
needs the root allocation and entry count for the copy. It counts the
tree that `FilesFindReadDir` has already checked for cycles. It rejects
negative file sizes and volumes that exceed the descriptor's 32-bit
count of 2,048-byte sectors.

The six commands and the BootDVD template load with `Compiler.BIN`.
`DskISORedSeaImage.UCPP` keeps the sector layout available to the
host ISO builder and the kernel's writable image mount. The native
commands in `DskISORedSea.UCPP` call the HolyC entries for drive lookup,
open, block writes and close. The descriptor command clears DVD sectors
up to the device offset, then writes sectors 16 through 20. The loader
command patches the cluster shift even for an empty stage-two file.

`Kernel/BlkDev/DskCFile.UCPP` allows `FOpen("wc+")` on the backing file
of a writable mounted image. `RedSeaISO9660Stage1` uses that handle to
patch the boot area before unmounting. Writes through the handle are
limited to blocks before the mounted volume so its filesystem metadata
continues to be managed by the mounted drive. The two handles keep
independent block positions. [ISOCommands.HC](../Linux/Fixtures/ISOCommands.HC)
checks both positions, nested directories, sector contents and the
exception frames for invalid drives and missing output files.

`RedSeaISO` reserves a drive letter and a device slot before testing
the source directory, in the order used by `DskISORedSea.HC`. The
HolyC frames identify the failed lookup when the drive is invalid,
Q through S are busy or the device table is full. For a missing
directory, the original prints an error and leaves its result
uninitialized. The rewrite prints the same error and returns zero.
[ISOLayout.HC](../Linux/Fixtures/ISOLayout.HC) checks 33 loader patches,
all four block offsets and the exception stacks from image creation,
slot selection and `ATAMount`. Its deep tree spans blocks 90 through 156.
`RedSeaFmt` writes `.` in the root. `RedSeaMkDir` writes the child's
own name in that slot. The test checks both forms, the directory flags,
every parent and child cluster, and the first empty entry in each block.
The root points back to itself and the last directory has no child.

[ISOCopyFrames.HC](../Linux/Fixtures/ISOCopyFrames.HC) puts a 65,539-byte
file in a subdirectory, builds a DVD and copies the same file to a
compressed name. It checks 148 allocations and frees by requested size
and caller, including the two `FClose` calls, the loader's temporary
sector and the compression control. It compares the payload at block
92 with the source and reads back the compressed copy and its timestamp.

The `PRS1B_CLASS` case in `Compiler/PrsVar.HC` assigns consecutive member offsets without inserting alignment padding. As a result, `CISODirEntry` occupies 34 bytes and `CISOPriDesc` occupies 2,044 bytes. Its `root_dir_record` starts at byte 152, `publisher_id` at byte 314, and `file_structure_version` at byte 877. C++ representations need packed fields and assertions for these sizes and offsets.

`RedSeaISO9660` passes the address of the entire `root_dir_record` to `FillU32Palindrome`, so the root-cluster palindrome starts at byte 152. The writer and its media checks must use that location. The reference allocates and writes a full 2,048-byte sector with `CAlloc(DVD_BLK_SIZE)`, leaving four zero bytes after the descriptor. These details follow from source review; boot and compatibility evidence belongs in [Boot.md](Boot.md).

## Ahead-of-time HolyC

`CmpJoin` and `Cmp` in `Compiler/CMain.UCPP` follow the reference's
isolated compilation and TOSB patch-table stages. The current compiler
uses RIP-relative references within the module. It emits
`IET_REL32_EXPORT` for public definitions, `IET_IMM_I64` for typed
runtime calls, and `IET_MAIN` for top-level statements. The existing
loader consumes those records. `MapFileWrite` in `Compiler/CHash.UCPP`
stores DolDoc source links and binary `CDbgInfo` tables at the supplied
path. As in `Compiler/CMain.HC`, `Cmp` supplies the default `MAP.Z`
extension. Direct calls, `CmpJoin` and `CmpBuf` retain the caller's path.
Following Terry A. Davis's `Compiler/CHash.HC`, the writer prints each
link with `DocPrint`, validates the binary entries and calls `DocWrite`.
It deletes the temporary document before propagating a drive exception.
[MapFileErrors.HC](../Linux/Fixtures/MapFileErrors.HC) checks the 195-byte
listing, two binary ranges and the original source names after a drive
override. Both guests throw `Drv` for an absent output drive.
`PrsLib.UCPP` records lexer lines on intermediate code.
`BackCNative.UCPP` records addresses
for the emitted statement nodes in the final pass. It stores code-heap
addresses for JIT functions and payload offsets for AOT functions. The
table starts at the function entry and ends with the code-size sentinel
used by `Compiler/OptPass789A.HC`. Expression-level addresses and assembly
source maps still need coverage.

`Compiler/PrsStmt.HC::PrsFun` emits `IC_ENTER` after parsing the
arguments. It emits the common exit label and `IC_LEAVE` after
`PrsStmt` consumes the closing brace. `CPrsStmt` saves the lexer line
for entry before parsing the body. In both compiler modes, `PrsFun`
takes the exit line after lookahead. A following `#include` can make
this the parent file's line, outside the function's range.
`EmitFunction` in `Compiler/BackCNative.UCPP` associates the prologue
with the saved line. This lets a split signature and its opening brace
share an address. As in `Adam/AHash.HC::MapFileLoad`, a zero offset
stays zero when a module loads. `FrameLineProbe.HC` checks both the
first function at offset zero and a later function with a split header.

`Compiler/PrsStmtNative.UCPP` follows `PrsFunJoin` and `PrsGlblVarLst` for
typed declarations. The expression parser and back end retain the
declared types at call and data access sites. The AOT writer uses
`IET_IMM_I64` for `import` and `_import` fixups. A forward JIT call
reads the function address from its declaration, and the later
definition updates that slot. `Compiler/CExcept.UCPP` and its assembly
adapter implement the reference's `UndefinedExtern` path. The assembly entry saves
RBP and reads the original return address at `[RBP+8]`. `PrintErr` can then
name the handler and the three HolyC callers while `%P` links to the instruction
after the unresolved call. The exception remains `UndefExt`.

For an unresolved source `extern` in the current hash table,
`PrsFunJoin` keeps the original `CHashFun` through repeated declarations
and the definition. The body supplies the argument list, help index and
source link. This leaves one entry for `MapFileWrite` and keeps calls
compiled before the body bound to the same record. `AOTRelResolve`
converts pending references through a runtime header into local address
fixups even when the record address stays the same.

Unlike `Compiler/PrsStmt.HC::PrsFunJoin`, the C++ parser reads arguments
into a temporary record. It can restore the declaration if compiling the
body fails. Imports, inherited symbols and runtime headers without a
source link keep their separate binding paths. `ExternMapProbe.HC` checks
record identity, the links in the saved map, calls across declarations
and a retry after a syntax error.

In `Compiler/PrsStmt.HC`, only the first declaration sets the flags in
`FSG_FUN_FLAGS1`. Both parsers keep those flags when an unresolved
function gets another declaration or its body. An earlier caller and
the final return instruction must agree on who removes the arguments.
`ClassMemberLstDel` clears the counts and leaves `Ff_RET1` and
`Ff_DOT_DOT_DOT` intact. As in `Compiler/PrsExp.HC::PrsFunCall`, the
member following the fixed arguments determines whether to push a count.

`PrsTopLevel` follows the `sm_import` and `sm_underscore_import` paths
in `Compiler/PrsStmt.HC` when `OPTf_EXTERNS_TO_IMPORTS` is enabled.
Typed `extern` and `_extern` declarations use the existing import paths.
Forward class and union declarations still use the type parser. During
JIT compilation, the converted declaration reports `import not needed at`.

`PrsGlobal` follows `PrsGlblVarLst` in `Compiler/PrsStmt.HC` when
`OPTf_GLBLS_ON_DATA_HEAP` is set. AOT declarations reject initializers
and record the allocation in `CAOTHeapGlbl`. The generated address uses a
64-bit placeholder, as in `Compiler/OptPass789A.HC::IC_HEAP_GLBL`. `Cmp`
emits `IET_DATA_HEAP` for referenced globals, and the existing loader
allocates storage and patches each reference. Unreferenced declarations
produce no record.

`Compiler/PrsVar.UCPP::PrsVarInit` follows `Compiler/PrsVar.HC` for scalar
initializers of global and static storage. Fixed-size arrays read the
declared number of elements and accept each initializer brace independently.
Source execution evaluates the
expression as the declaration is compiled. With `OPTf_GLBLS_ON_DATA_HEAP`
enabled, `Cmp` evaluates static initializers in the compiling task and
writes the results into the module. With the option disabled, a runtime
expression becomes an `IET_MAIN` assignment to the relocated destination.
The loader runs those assignments in declaration order. A direct string
initializer of a character pointer retains its `IET_ABS_ADDR` relocation.
Compile-time evaluation rejects references to unlinked module functions
and storage that has no runtime address.

`make test-aot-data-heap` tests both option settings and existing data-heap
globals in QEMU. `Linux/Fixtures/HeapStaticInit.PRJ` uses `GetTSC` to
bracket the static initializer between the start and end of either
`Cmp` or `Load`. It also checks narrow array elements initialized by a
string intrinsic and a relocated character pointer. The same project runs
on the pinned TempleOS DVD with `TestBoot --aot-heap-static-init-reference`.

## Public HolyC module loading

`Kernel/KLoad.UCPP::LoadCpp` follows `Kernel/KLoad.HC::Load`, sharing the
native image-loading core with the existing C++ boot callers.
`Kernel/KLoad.asm::LoadHC` adapts its three HolyC stack arguments and
24-byte cleanup. The exported `Load` returns the binary header address.
The compiler declaration preserves `Kernel/KernelC.HH`'s `U8 *` return,
default flags, and `CBinFile *` destination default of `INVALID_PTR`.
`Compiler/KernelRecords.UCPP` installs the 32-byte packed `CBinFile` class,
including signed `I64` origin and size fields, and the loader constants.
Native size and offset assertions cover every header member.

The public path uses the reference's `.BIN.Z` default, existing compressed
file lookup, `FileExtDot` module naming, three load flags, explicit
destination precedence, and header ownership rules. A missing file
returns `NULL`; rejected binaries raise `BinModul`. The C++ parser keeps
its stronger bounded validation. `Linux/Fixtures/LoadApiProbe.HC` runs
unchanged in both guests against the same NASM consumer and provider.
The native boot probe stages and verifies its RAM-drive inputs; it does
not implement the public API. [Host modules](HostModules.md#public-holyc-loader)
describes the contract and [Boot.md](Boot.md#public-holyc-load) records the
matching GCC, Clang, and pinned-guest results. Invalid destination handling
and allocation-failure parity remain unverified.

`Kernel/KLoad.HC::LoadOneImport` takes a pointer to the caller's patch
cursor. `LoadOneImportCpp` leaves it on the next named record or the
terminator. An unnamed `IET_MAIN` between two patch sites consumes a
record without ending the group. The direct HolyC calls trust the
supplied table, as in the original. The disk loader checks the file
extent and each target before applying the records in place. An
unnamed heap or absolute record has a variable-length tail. The native
scanner leaves it to the enclosing pass so the first offset cannot be
misread as a record type.

`LoadPass1Cpp` registers relative and immediate exports, resolves
pending imports and applies absolute and heap relocations. It uses
the current task's heaps. It scans each import name once to find both
its end and the bucket selected by `Kernel/KHashA.HC::SYS_HASH_STR`.
One successful lookup increments the definition's use count once, even
when the export appears later. The HolyC frame stays visible to the
heap and console hooks on a miss. The [loader tests](Boot.md#loader-callbacks)
cover raw records, disk input and a rejected file.

`LoadKernelCpp` registers the kernel module
in the caller's table and runs the first pass with `LDF_NO_ABSS` and
`LDF_SILENT`. The internal boot loader still checks the image and
prepares all exports before publishing any of them.

`Kernel/KLoadExports.inc` records both spellings of the data exported by
`_extern` declarations in the kernel. For example, `c32_eax` and
`C32_EAX` share the register slot in `Kernel/PCIBIOS.asm`. The powers
of ten in `Kernel/KGlbls.HC` and the four SI labels in `Kernel/StrPrint.HC`
refer to pointer slots.

Terry A. Davis's `Kernel/FontStd.HC` and `Kernel/FontCyrillic.HC` share
their first 160 glyphs. `FontPack` in `Kernel/FontStd.UHPP` stores that
prefix once. It assigns four-bit codes to each array's 15 most common
pixel rows and keeps the rest as literal bytes. This leaves 1,868 bytes
of font data below the relocated DVD loader. The build checks every row
by unpacking both arrays. At the start of `KMainCpp`, `FontCyrillicInit`
expands them into separate writable arrays before `LoadKernel` publishes
their addresses. Drawing still reads a 64-bit value per glyph.

`Kernel/KInts.asm` stores the low 32 bits of `IntMPCrash` at
`INT_MP_CRASH_ADDR` for `IntInit2`. In `Kernel/KExcept.asm`, HolyC
calls `_TEST_EXCEPT` and `_TAKE_EXCEPT` with the current task's
exception record in `Fs->last_except`. The C++ exception path supplies
the record explicitly and shares the register restore sequence.
`SysTryHC` calls `_MALLOC` and saves the frame and registers directly
in the new `CExcept`. `SysTryCpp` links the finished record into the
task's queue. On an ordinary exit or an accepted catch, `SysUntryHC`
removes the record through `SysUntryCpp` and calls `_FREE`. When the
handler declines, the free comes from `throw`, as it does in Terry A.
Davis's `Kernel/KExcept.HC`. [TryFrames.HC](../Linux/Fixtures/TryFrames.HC)
follows five caller addresses at each of the twelve heap events and
checks which handler was on the queue at the time.

In the V5.03 DVD build, the assignment `tmpt->rflags=GetRFlags`
in `Kernel/KExcept.HC` adds 48 to the record address just before
`PUSHFD`. The arithmetic flags therefore depend on the address of
the field. The adapter uses the same addition. The fixture checks
eight records with interrupts alternately enabled and disabled.

`Kernel/KLoad.UCPP::LoadPass2Cpp` scans the serialized patch table in the
order of `Kernel/KLoad.HC::LoadPass2`. Its raw HolyC export uses a
three-argument adapter in `Kernel/KLoad.asm`, with no additional built-in
compiler declaration. The existing C++ descriptor overload calls the
same scanner. Direct calls trust the supplied table, ignore their third
argument, preserve `Call`'s null-target check, and propagate MAIN
exceptions through the unchecked HolyC call entry. These responsibilities
remain in the loader; the descriptor and ABI adapter are C++ additions.
`Linux/Fixtures/LoadPass2Probe.HC` verifies the same raw tables and loaded
module behavior in the pinned guest and native GCC and Clang builds.
Its local hash-record views remain test support. The matching trace and
input hashes are recorded in [Boot.md](Boot.md#raw-holyc-loadpass2).

## Compiler ABI ownership

The public adapters for `Cmp`, `ExePutS`, `ExeFile`, and
`StreamExePrint` are in `Compiler/CMain.asm`. `StreamPrint` and
`StreamDir` use `Compiler/CMisc.asm`; `MemberMetaData`,
`MemberMetaFind`, and `MemberFind` use `Compiler/LexLib.asm`.
These nine adapters are C++ ABI additions beside the matching
translations of Terry A. Davis's reference routines. They retain
their existing instruction sequences, HolyC names, arguments,
saved registers, and stack cleanup.

The shared `HC_FRAME_ENTER`, `HC_FRAME_CALL`, `HOLYC_CPP`, and
`HOLYC_PRINT` macros are in `Kernel/KernelA.inc`.
`Kernel/KUtils.asm` includes them for its remaining adapters. The test
kernel reached the DVD loader at `0x96600` when the native palette and
text functions were added. The address follows the boot stack and loader
sizes in `Adam/Opt/Boot/BootDVD.HC::BOOT_HIGH_LOC_DVD`.

Selected wrappers in `KUtils.asm` share their entry and return code to
stay below that boundary. Each C++ call still returns to its own wrapper.
A jump selects cleanup for zero through twelve arguments. Byte results
enter three bytes earlier to clear the high bits of RAX. The shared
return restores RSP from RBP, pops R9, R11, R10, RDI, RSI and RBP, then
removes eight bytes per argument. Variadic callers remove their own
arguments. The compiler module's own declarations already mark R9 as
scratch. Its inline frames omit the extra push and pop.

`HC_KERNEL_FRAMES` makes the same entry and return sequences available
to `Kernel/KDbg.asm`, `Kernel/KeyDev.asm`, `Kernel/KTask.asm`,
`Kernel/Job.asm`, `Kernel/MultiProc.asm` and the keyboard, mouse and
message adapters in `Kernel/SerialDev/`. The file commands in
`Adam/ABlkDev/ADskA.asm`, `ADskB.asm` and the RedSea ISO writer also
use these helpers.
The kernel entries in
`PCIBIOS.asm`, `Win.asm`, `WinMgr.asm`, `DocNew.asm`, `DocFile.asm`,
`DocForm.asm` and `DocPopUp.asm` use the same frame helpers. This removes
four local return tables. `DrawMs`, `WinFinalUpdate` and `WinMsUpdate`
keep their inline frames. `WinHorz` and `WinVert` now clear the high
bits of the C++ Boolean result before returning to HolyC.
`KMathB.asm`, `DocEd.asm`, `GrBitMap.asm`, `GrScrn.asm`, `GrSpritePlot.asm`,
`ScrnCast.asm` and `SpriteNew.asm` also share the kernel frames.
`Kernel/Mem/MemPag.asm`, `Kernel/Sched.asm`, `Adam/DolDoc/DocLink.asm`
and `Adam/DolDoc/DocTerm.asm` use them for fixed-argument `HOLYC_CPP`
entries. Each C++ call stays inside its named HolyC adapter.
`Kernel/KInts.asm` and `Kernel/KLoad.asm` use the same helpers for fixed
calls. Interrupt handlers keep their own frames. In `Adam/Gr/` the
adapters in `GrMath.asm`, `GrBitMap.asm`, `GrPrimatives.asm` and
`GrComposites.asm` follow their HolyC source files. For long calls such
as `GrLineFat3`, `GrArrow3`, `Ellipse` and `RegPoly`, the entry helper
loads the first six arguments into registers. It pushes the rest in
reverse order, padding above them when the count is odd. The seventh
word therefore sits next to the C++ return address. The fixed returns
discard 72, 80, 88 and 96 bytes for those four routines.
The common print calls from `StrPrint` through `PrintWarn` keep
inline frames. `Kernel/KTask.asm` implements the three checks in
`Kernel/KTask.HC::TaskValidate` with one macro. The HolyC entry
preserves RBP and RDI and removes its stack argument. The C++ entry
takes the task in RDI. Both return zero or one in the full register.
The signature read uses an aligned load for x86 acquire ordering.
The entry helper removes its own return address
before saving RBP. The C++ call stays in the named adapter so that
`Caller` and the native source map still see the call site. The helpers
are internal linker symbols. The guest sees the original HolyC names.

For a variadic call, `HOLYC_PRINT` loads the fixed arguments and the
count through the same entry sequence. The next register points to the
first extra word on the original HolyC stack. `KeyDescSet` passes those
words to `StrPrintJoin` and uses its own frame to identify the caller.
The adapter returns
without popping arguments. [TaskFrameProbe.HC](../Linux/Fixtures/TaskFrameProbe.HC)
checks the formatted strings, scan results, key description and stack
pointer across repeated calls. `make test-task-output` runs this probe.

`Kernel/KLoad.UCPP` publishes native function addresses
under `__unholyos_sysv.`. Their suffixes follow the source entry
names, such as `HashFind` and `StrCmpCpp`; a binding manifest still
names the exact ELF symbol. These System V entries coexist with the
public HolyC adapters. The loader also exposes `winmgr` and
`sys_task_being_scrn_updated` as data. The existing
`sys_cur_submenu_entry` export remains available. The compiler manifest
maps `sys_var_init_flag` and `sys_var_init_val` to
`SYS_VAR_INIT_FLAG` and `SYS_VAR_INIT_VAL`.

`Compiler/KernelRecords.UCPP` registers the byte configuration globals
declared in `KernelB.HH` over the matching exports from `KStart32.HC`.
The HolyC names for heap debugging, heap and page initialization, local
initialization, and staff mode refer to the live kernel bytes. AOT code
imports the corresponding assembler symbols. `ConfigGlobalsProbe.HC`
checks widths, addresses, writes, and the resulting heap fill.

The boot globals declared in `Kernel/KernelB.HH` use the live records
initialized by `Kernel/KStart16.HC` and its NASM translation. HolyC can
read `mem_boot_base`, `sys_boot_blk`, `sys_boot_patch_table_base`,
`sys_boot_src`, and `sys_run_level` as `U32`, and `sys_compile_time` as
`CDate`. It can access `sys_ctrl_alt_flags` as a one-element `I64`
array. Compiled modules import the corresponding uppercase kernel
symbols. `BootGlobalsProbe.HC` checks the types and addresses, reads
exports from the boot patch table, and restores the control flag after
testing a write.

`Kernel/KStart16.HC` places `SYS_KERNEL` at the kernel payload base.
`Kernel/KMain.HC` aligns `SYS_KERNEL_END` before any embedded debug
distribution image. `Kernel/Kernel.ld` places the native end label at
the aligned boundary where the boot patch table begins. The boot globals
probe checks both exported addresses against the running image and its
serialized patch table. The host packer keeps the boundary export relative
so HolyC AOT modules can reference it. `Demo/AcctExample/TOS/TOSCfg.HC`
uses the end label to choose space for the debug distribution image.
The native [debug DVD](KernelConfiguration.md#embed-a-debug-distribution)
keeps the file offsets from `KMain.HC` and loads a second extent at
16 MiB. `Adam/Opt/Boot/BootDVD.asm::BDVD_READ_HIGH` implements the
extra read for an image marked `HDV1`.
`Compiler/AsmInit.UCPP` also supplies `Kernel/KernelA.HH`'s
`STD_DISTRO_DVD_CFG` for `Demo/AcctExample/TOS/TOSDistro.HC`.

`Kernel/KLoad.UCPP::LoadKernel` registers the boot module and reads its
TOSB export records, following `Kernel/KLoad.HC::LoadKernel`. The kernel
linker keeps the export descriptions in an ELF section. `Linux/Bootstrap/MakeBIN.cpp`
uses them to write the flat boot image, its patch table, and the final
`CBinFile` size. Addresses inside the file payload use relative export
records. Fixed addresses outside the payload, including native BSS, use
immediate records. The linked image already contains its absolute
addresses. The loader prepares the exports before publishing the module.
`SYS_SEMAS` and its lowercase alias point to aligned kernel storage,
following the static semaphore storage in `Kernel/KStart32.HC`.

`Compiler/Compiler.bindings` lists the native imports, public HolyC
adapters, compiler bodies under `__unholyos_sysv.`, and the module-owned
`__unholyos_compiler.CInitStatus`. `CInitHC` in
`Compiler/CMain.asm` is the sole `IET_MAIN` target.

The reference has calls in both directions across this module boundary.
`ExeCmdLine` remains in `Kernel/KTask.UCPP`, matching
`Kernel/KTask.HC`, while it calls the compiler's `LexStmt2Bin`.
`Compiler/CMain.HC` calls the kernel's `ExeCmdLine`.
`HashDel` in `Kernel/KHashB.HC` explicitly imports
`ClassMemberLstDel` from the compiler. Those responsibilities remain
in their original subsystems. `Kernel/KExts.UHPP` declares the
40-field dispatch record and checks its 320-byte layout. `KExts.asm`
uses only `R11` to check the table and target before tail-jumping.
An unbound call raises `UndefExt`. A bound call preserves arguments
and the stack.

`LoadCompilerImports` in `Kernel/KLoad.UCPP` finds the 39 functions,
`cmp` and the initialization status in one pass over the export records.
It accepts only unique, module-owned relative exports within the
payload. The full `cmp` record and the zeroed status word must fit at
aligned addresses. Only then does `KExts.UCPP` allocate the table
on Adam's heap and publish it once under `CMemLock`.
An unresolved or already-started module is rejected.
The private `ExePutS` and `ExeFile` exports use the actual native
bodies returning `CExeResult`. The 24-byte record holds the value at
offset 0, the exception tag at 8 and the `okay`, `parse_error` and
`threw` flags at 16, 17 and 18. The assembly dispatch preserves the hidden
return-storage argument. Their public HolyC adapters retain the
reference's integer return convention.

In Terry A. Davis's `Kernel/KExcept.HC`, the default tag for `throw`
is zero. The native compiler records whether a call threw separately
from the tag. A missing document branch and an empty document can both
return zero without raising an exception. `Compiler/CMain.HC::ExePutS`
and `Adam/DolDoc/DocTree.HC::ExeDoc` handle `Compiler` and `Break`
locally. Other tags, including zero, reach the enclosing handler.
`Linux/Fixtures/ZeroTagProbe.HC` checks this through `InStr`, an
`AD:` link, direct and tree document execution and a nested `#exe` block.

The HolyC entries for `ExePutS`, `ExePrint`, `ExeFile`, `RunFile` and
their throwing variants in `Compiler/CMain.UCPP` use the linked parser.
As in Terry A. Davis's `Compiler/CMain.HC`, a child compiler inherits
options from the task's last compiler. `StreamExePrint` evaluates text
in the enclosing hash context during `#exe`. The child detaches the
borrowed context chain before disposal so the caller can keep using it.
`PrsExecProbe.HC` checks nested calls, argument order and file loading.
`PrsEvalProbe.HC` checks the visibility of a local define during two
stream evaluations and the queue left by an exception.

In `Compiler/CMisc.asm`, `LastFunHC` and `_LAST_FUN` share the body from
`Compiler/CMisc.HC::_LAST_FUN`. Both `RunFile` entries in `Compiler/CMain.asm`
pass the address of their first optional argument. `_LAST_FUN` saves RSI
and RDI, then copies the arguments below those saves. The called function
pops the copies. If a declaration has no code, `_LAST_FUN` drops the
copies itself and returns zero.

`ExeFile` and `ExeFile2` call `ExtDft`, `MStrPrint` and the corresponding
`ExePutS` entry through their HolyC frame. A heap hook sees the file
command when it frees the include text and then the name. If an exception
escapes, both strings survive and the child compiler stays on the task
queue. `StreamDir` passes the directory to `StreamPrint` in its own frame.
`StreamPrint` builds the new body before freeing the old one and then
the formatted text, as in `Compiler/CMisc.HC`. The
[command test](../Linux/Fixtures/CommandTargets.HC) reads the copied
arguments in a loaded function and traces the allocations and releases.

When a statement in `#exe` throws, `Kernel/KTask.HC::ExeCmdLine` never
reaches the instructions that free the code and the saved task title.
The linked compiler follows that order. In
[ExePutS](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/CMain.HC#L571),
`Break` and `Compiler` remove the compiler from the queue without
deleting it. A different exception leaves it queued with its stream
blocks, saved hash tables and code controls. `ExePutS2` propagates
every tag, including zero.

[StreamFrames.HC](../Linux/Fixtures/StreamFrames.HC) checks these
paths in fresh tasks. `Kernel/KTask.asm::ExeCmdLineCpp` clears the three
optional arguments and jumps to the command loop. A second call here
would put the adapter in the sixth exception slot, hiding the caller
in `Compiler/PrsStmt.UCPP::PrsStreamBlk`. The indexed compiler in the
boot tests uses local records in `Compiler/PrsStmtNative.UCPP`. Its
caller owns the records and unwinds them on a failed compilation.

`Compiler/KernelRecords.UCPP::CmpGlobal` sets `GVF_ARRAY` when
it adds a dimension to a global. This follows
`Compiler/PrsStmt.HC::PrsGlblVarLst`. The linked parser relies on that
flag to index `Kernel/KernelB.HH::sys_semas` without an extra load.

`Compiler/PrsStmt.HC::PrsFun` adds the three masks for a new declaration
or a replacement header. RSP and RBP occur twice. Adding the masks
gives `0x36F` for `used_reg_mask`. The separate `clobbered_reg_mask`
starts at `0x33F`. `OptPass3` assigns the local registers for a compiled
body. `Compiler/OptPass6.HC::OptPass6Lag` decides whether to spill R9
across a direct call by reading the callee's clobber mask.

The System V ABI lets a C++ callee overwrite R9. The kernel and Adam
adapters save it before loading the sixth argument. When Adam binds a
compiled function to an adapter, the caller can keep the register masks
from the HolyC body. Declarations for native Adam routines that preserve
a live temporary record that property in the header. For bodies compiled
only as C++, the guest has no HolyC local register allocation. Their
`used_reg_mask` can differ in those local bits.

`NativeR9Probe.HC` checks the declaration and body masks, a live value
across a color change and 26 direct calls with a known value in R9. It also
checks argument cleanup and the resulting bitmap and text bytes.
`DCNativeProbe.HC::DRBitmap` checks an indexed store across
`Adam/Gr/GrDC.HC::DCColorChg`. `Kernel/KDbg.asm::UnusedStkHC` measures
the guest stack at the original four saved registers, before the extra
R9 save and C++ alignment.

`Compiler/PrsExp.HC::PrsUnaryTerm` and `PrsUnaryModifier` take the
address of a variable or field by advancing its class pointer. At four
stars this would leave the five-record allocation. `PrsAddressClass`
creates a temporary level owned by the code control and forwards the
lower levels to the original records. The public limit remains four.
For a callback with multiple stars, `PrsFunPtr` keeps explicit loads
of the intervening pointer cells. Unconditionally popping a dereference
as in the original sent the indirect call to a stack address here.
When an index reaches the final function pointer, `PrsUnaryModifier`
consumes the pending star in `(*table[i])(arg)`. A second load there
would treat the callback's first instructions as an address.
`IndexedCallbackProbe.HC` exercises local and global tables, member access,
two indices, default arguments and a nested call. `CtrlAltProbe.HC` calls
the installed handlers through `keydev.fp_ctrl_alt_cbs` as in
`Kernel/SerialDev/Keyboard.HC::KbdBuildSC`.
[FunctionRecordsProbe.HC](../Linux/Fixtures/FunctionRecordsProbe.HC)
checks the four signatures, results, stack and heap cleanup. A separate
VMware run matched the signatures at all four levels on TempleOS.
The first call returned 42 on both systems. The original guest stopped
inside the two-star case. See the [call results](Boot.md#compiler-function-records).

The HolyC `ExeCmdLine` export in `Kernel/KTask.UCPP` follows
`Kernel/KTask.HC`. It calls the loaded compiler's HolyC
`LexStmt2Bin` from the task's symbol table and passes
`CMPF_PRS_SEMICOLON`, the default in `Compiler/CompilerB.HH`.
The assembly entry accepts
one argument and removes its stack slot. The adapter uses the common
`CCmpCtrl` record for tokens, flags, `error_cnt`, and `pmt_line`.
The bootstrap entry uses SysV and passes native parser state separately.
Both entries share the answer and prompt reset code in the low-memory
kernel.

`Compiler/PrsStmt.HC` marks AOT function definitions and globals in
the module payload for export. `Compiler/PrsStmtNative.UCPP` emits those
names with or without a `public` qualifier. AOT globals on the data
heap keep their allocation and reference records.

`PrsStmtNative.UCPP::PrsGlobal` publishes the symbol before the initializer is
parsed and evaluated, following `PrsStmt.HC::PrsGlblVarLst`. JIT globals
use the code heap by default. `OPTf_GLBLS_ON_DATA_HEAP` places their data
on the data heap. If a JIT initializer or statement terminator fails,
the task can still look up the declaration and read any fields that were
written before the error. An AOT compile uses a separate symbol table
and publishes a module only on success. `test-global-initializers`
checks self-reference, both JIT heaps, an extern alias, the partial
initializer, and the retained zero-sized global from `Demo/GlblVars.HC`.
It also loads an AOT self-reference and checks the failed AOT output.
For module globals, `PrsGlblVarLst` aligns the start by element width
and reserves the declared number of bytes before parsing the initializer.
`PrsGlobal` uses that order, including the shared module offset when an
empty global is followed by another declaration with the same alignment.

`Compiler/PrsStmtNative.UCPP::PrsLocal` follows the static-local branch of Terry
A. Davis's `Compiler/PrsVar.HC::PrsVarLst`. It rounds storage up to eight
bytes and keeps the member's logical size. JIT statics reserve code-heap
storage and fill the rounded extent when `sys_var_init_flag` is set.
`Cmp` stages static initializers on the data heap and emits zero-filled
padding. It lays out the statics before the function's instructions.
An empty static takes the current module offset and consumes no bytes.
`PrsVarLst` and `PrsLocal` reserve the slot before emitting literal data
or runtime code for the initializer. `PrsScalarInit` records literal
pointer patches using the reserved slot's module offset. `AOTFill` copies
the initialized bytes into that slot.
`PrsVar.UCPP` appends string literals and load-time initializer code at
their emitted length, matching the byte writes in `PrsVar.HC::PrsVarInit`.

`CMain.HC::CmpJoin` starts the module alignment field at zero. UnholyOS
uses the same default and carries explicit assembler alignment into
`CMain.UCPP::AOTBinMake`. It writes absolute relocation sites newest first
and emits exports in
ascending hash bucket order and newest first inside each bucket, following
`AsmResolve.HC::AOTGlblsResolve`. Module entry points retain their
execution order and follow the exports in the patch table.

Module-level assembler `IMPORT` declarations enter the compiler hash
table and remain visible to later assembly blocks, as in `Asm.HC::PrsAsmBlk`.
`AsmResolve.UCPP` records the sites per declaration. `CMain.UCPP` writes
those groups in hash order and supplies the import name only on the first
record. Redeclaring an import creates a separate group. This follows
`AsmResolve.HC::AOTGlblsResolve` and uses the loader's existing continuation
records.
For an imported symbol in a `DU8`, `DU16`, `DU32`, or `DU64` field,
`AsmResolve.UCPP` writes the constant part at the field's width and emits
the corresponding immediate relocation. `KLoad.HC::LoadOneImport`
replaces the complete field when the symbol resolves, including any
constant offset present in the original payload.
The same rule applies to relative calls and jumps with a constant offset.
An imported symbol can also appear on the right of a subtraction.
`AsmResolve.HC::AsmResolve` writes the scalar result with the unresolved
symbol set to zero. `LoadOneImport` then writes the symbol's displacement
for a relative patch or its address for an immediate patch.

HolyC function calls through an `import` declaration use
`OptPass789A.HC::OptPass789A`'s relative 32-bit patch by default.
`OPTf_USE_IMM64` selects the 64-bit immediate patch and a call through
RBX. The compiler collects those sites from newest to oldest on the
declaration and writes them with the assembler groups in hash order.
`PrsStmt.HC::PrsStmt` reads past a function's closing brace before
`PrsFun` emits code. A following `#exe` can therefore change the
options for that function. `PrsStmtNative.UCPP::PrsFun` uses the same lookahead
in both modes. In `FlagLocalProbe.HC` two identical functions place
`y` on the stack and in RSI respectively because the following directives
turn `OPTf_NO_REG_VAR` on and off. The narrow register warning in
`KernelMiscProbe.HC` points to line 52, the next token after the function.

For a HolyC global declared with `import` or `_import`,
`OptPass789A.HC::OptPass789A` loads an `IET_IMM_U32` address and sign-extends
it to 64 bits. The compiler emits the same instructions and groups the
patches by declaration, newest first. The address encoding follows the
reference's signed 32-bit limit.

The AOT power operator follows `BackFA.HC::ICFPow`. It uses a module-local
`SYS_POW` definition when available. Otherwise the call sites share a
system symbol import with any assembler references to the same declaration.
The default relative call targets module offset zero until the loader
patches it. `OPTf_USE_IMM64` emits an immediate address and calls through RBX.

`Kernel/KUtils.asm` publishes `_CALL_IND`, `_CALLEXTSTR`, and
`_CALLEXTNUM` from `Kernel/KUtils.HC`. The named call searches the current
task's dictionary for a HolyC function or a system export. The numbered
call reads the table that `Kernel/KMain.UCPP` allocates and publishes as
`SYS_EXTERN_TABLE`. The assembly copies the arguments into the callee's
stack frame before testing the target. The callee removes the copy on a
successful call. Each entry discards the copy itself on a miss. The original
caller removes the variadic frame in both cases. `_CALL_IND` calls through
RDX and preserves the incoming RAX until the call. `_CALLEXTNUM` calls
through RAX with the table index in RDX. `_CALLEXTSTR` calls through RAX
with the name in RSI.

`Compiler/AsmNative.UCPP` follows `Compiler/PrsExp.HC` for the address of a
resolved HolyC function in a JIT assembly expression. In the original
compiler, `CALL &CallInd` works in JIT code. A module built with the
standard headers reports an undefined symbol for that expression.
`Linux/Fixtures/CallRegisterProbe.HC` uses `IMPORT _CALL_IND` in its
module and calls the exported label. `test-processor-services` exercises
both paths. The `--call-registers-reference` mode of `Linux/TestBoot`
compiles and loads the same test on the original DVD using the RAM drive.

`Compiler/RuntimeUtils.inc` installs the public `Call`, `CallExtStr`,
`CallInd`, and `CallExtNum` declarations from `Kernel/KernelB.HH` alongside
the bit, character, queue and port operations. A compiled module imports
the assembly names. The live `ext` global has type `I64 (**)(...)` and
aliases `SYS_EXTERN_TABLE`. The compiler uses the
same `PrsDotDotDot` member builder for these signatures, the other native
variadic declarations, and declarations parsed from HolyC source. It
places `argc` after the fixed arguments and `argv` in the next stack slot.

`Kernel/KTask.asm` translates `Kernel/KTask.HC::CallStkGrow`. The
compiler recognizes the declaration in `Kernel/KernelC.HH` as variadic
and callee-cleaned. When the remaining stack meets the threshold, the
entry discards its fixed arguments and count, then tail jumps to the
fixed-argument callback. Otherwise it calls `TaskStkNew` through the
same entry as a HolyC caller. It copies the
argument slots, and switches the active stack and `RSP` with interrupts
disabled. It restores the preceding stack and pointer saved in the
entry frame before calling `Free` on the temporary stack. Both heap
hooks see `CallStkGrow` in the caller chain. A throw accepted on an
earlier stack skips that return cleanup, as
in the pinned kernel. The probe restores the link and frees the
temporary stack after observing this case. The stock threshold samples
112 bytes below the entry's frame pointer, including `UnusedStk`'s
frame and saved flags.

The production DVD includes Terry A. Davis's unmodified
`Demo/StkGrow.HC`. `test-stack-grow-demo` checks all three recursion
results on that DVD. The test also frees a 57,856-byte allocation and
asks `CallStkGrow` for a stack of the same size. It repeats this with
16 MiB to exercise both page hashes. Each callback reads `Fs->stk`
and must see the address just freed. A 1 GiB request on a 512 MiB
guest must raise `OutMem` and leave the caller's stack in place.
`StackGrowthProbe.HC` exercises the stack links,
threshold, fixed-argument forwarding, caller cleanup, interrupt flags,
exceptions, heap use, and restoration after callback edits to the stack
record, from source and from a guest-compiled module.

`Adam/Win.UCPP` installs the HolyC entries for `WinToTop` and `WinFocus`
in slots zero and one, following `Adam/Win.HC`. The scheduler and `G2`
read those slots before calling through the C++ to HolyC stack adapter.
When a task has an attached debugger, `Fault2` calls `ext[EXT_DBG_RESUME]`
with the fault number and error code. The handler sees the saved task
context and can change the instruction pointer before it resumes.

`Kernel/PCIBIOS.asm` publishes `_FAR_CALL32` and the seven `C32_*` register
cells from `Kernel/PCIBIOS.HC`. The HolyC entry preserves the caller's
registers and uses the same mode switch as the C++ BIOS32 calls. The C++
PCI helpers use bit zero of `SYS_SEMAS[SEMA_FAR_CALL32]`, matching the
reference callers' lock around the register cells and the far call.

`Kernel/KUtils.asm` supplies the three input widths and three output
widths from `Kernel/KUtils.HC`. Each entry takes a buffer, count, and
port, advances the buffer by the instruction width, and removes the
three stack slots.

The HolyC processor declarations in `Kernel/KernelB.HH` use the underscore
exports in `Kernel/KUtils.HC`. The bootstrap headers bind those names to
their native entries, including the exchange and repeated port I/O routines.
`CPUId` writes four consecutive I64 fields in `CRAXRBCRCXRDX`. The C++
callers in `SysGlblsInit` and `Core0StartMP` use a System V adapter that
preserves RBX and selects subleaf zero. The HolyC stack entry passes ECX
to the instruction as it was on entry. Both the C++ halt symbol and the
HolyC export point to the halt loop in `Kernel/KUtils.asm`.

`Kernel/Sched.asm` loads the active task from FS at `_TASK_CONTEXT_RESTORE`
before entering the same restore path that the scheduler uses.

The six register-call entries and seven HolyC stack-call entries from
`Kernel/KHashA.HC` live in `Kernel/KHashA.asm`. Single-table searches
return the address of the matching link in RDX. On a miss they leave
the remaining instance count in RCX for the next table. Assembly callers
test ZF after a search. The C++ adapters preserve the System V RBX
register, and the C++ `HashFind` entry accepts a null table during startup.
`SYS_HASH_SINGLE_TABLE_FIND` saves RSI, RDI and R8 once per nonempty
bucket. It skips different initial bytes before using the reference
`LODSB` loop. The loop still compares through the terminating zero and
only the requested instance gains a use count.
The bootstrap headers expose `HashAddAfter`, `HashBucketFind` and
`HashStr` with their `Kernel/KernelC.HH` signatures.

`make -j8 test-hash-lookup` runs the HolyC source and its compiled module
from `build/frame-ptr-test.iso`. The same source printed
`Hash lookup FF DONE` on the stock DVD and on the GCC and Clang builds.
Both guests used QEMU 8.2.2 with a PC, one qemu64 CPU and 512 MiB.
To repeat the stock run, use `build/Linux/TestBoot --hash-lookup-reference
qemu-system-x86_64 /path/to/TOS_Distro.ISO build/hash-lookup-reference`.

The pinned `Compiler/OpCodes.DD:920` has a trailing comma after
`OPCODE REP_OUTSB`. In the pinned `0000Boot/0000Kernel.BIN.C`,
`_REP_OUT_U8` contains byte `00` at file offset `0x2D51`. The CPU decodes
that byte and the two following register restores as an `ADD` instruction.
The stock VGA probe stalled at the byte-output check. NASM emits `F3 6E`
for the `REP_OUTSB` operation in `Kernel/KUtils.HC`, and the UnholyOS
probe completed the byte-output check.

`Kernel/KMathA.asm` supplies the 18 `CD3` entries from `Kernel/KMathA.HC`.
The routines keep the reference x87 calculation and store order, including
the cross product when the destination aliases an operand. Scalar results
return binary64 bits in `RAX`. Vector results return the destination in
`RAX`, and each entry removes its own arguments. The bootstrap compiler
binds the public names and uses the `_D3_*` labels for AOT imports.
The C++ solver passes registers to separate SysV entries. NASM expands
the same x87 instructions for both calling conventions. The SysV entries
leave RBX alone and return directly to C++.

`Kernel/KStart32.asm` supplies the heap debug and staff-mode bytes from
`Kernel/KStart32.HC`. Both have the pinned image's default value.
`Kernel/KTask.asm` calls `Caller` and `AdamLog` in the exit frame for
[staff-mode logging](KernelConfiguration.md). The exported memory
fields reflect the running page tables and allocator bounds. The page
table setup writes the reference 2 MiB page size, and the heap base uses
an eight-byte field so HolyC can read it as a pointer.

The `SYS_CTRL_ALT_FLAGS` export shares the keyboard and scheduler's
64-bit flags word. The two `SYS_MP_CNT_*` startup fields share the
processor admission count and lock in `Kernel/MultiProc.asm` and
`Kernel/MultiProc.UCPP`. The bootstrap core leaves the lock set after
admission closes. Late processors park in the existing halt loop.
`Kernel/KUtils.asm` supplies the register exchanges, `_CPUID`, and
`_SET_MSR` from `Kernel/KUtils.HC`. The CPUID result record contains four
eight-byte register slots in RAX, RBX, RCX, RDX order.

After PS/2 setup, `Kernel/KMain.UCPP` loads `/Compiler/Compiler.BIN`
from the selected boot drive with `LDF_JUST_LOAD | LDF_SILENT`, binds
the reverse imports, and invokes `LoadPass2`. The Adam task, its heaps,
and all ten kernel system definition lists already exist. Adam's palette
and DolDoc definitions, graphics contexts, the window manager, and user
tasks have not been initialized yet.
`CInitCpp` sets `CInitStatus` from zero to `-1` on entry and to `1`
only after loading definitions, filling the compiler tables and building
the assembler dictionary and disassembler views. KMain sets
`RLF_COMPILER` only after the entry completes successfully and reports
status `1`.

As in `Compiler/CMain.HC::CInit`, the initial `cmp.ic_nop` links point
back to the node and its opcode is `IC_NOP1`. The assignment to
`ic_class` reads a null slot because it runs before `AsmHashLoad`.
`AsmHashLoad` calls `UAsmHashLoad` before publishing the opcode
dictionary. GCC and Clang have built
the separate module successfully, and both guest builds passed all seven
focused compiler failure cases and the boot and startup matrices,
including a cold boot of the ISO built in the guest.
[Host modules](HostModules.md) describes the binding rules and
native-import fixture. Its pinned-guest bridge is test
scaffolding, not native C++ support in TempleOS.

## Compiler initialization lists

`Compiler/CMain.HC` calls `CInit` at module startup. A lookup for
`CInit` with `HTT_EXPORT_SYS_SYM` returned no callable address on the
reference DVD. The guest probe calls the four functions used by
`CInit` directly. `CmpLoadDefines` registers the definition lists and
`CmpFillTables` allocates fresh operator and register tables, resetting
both register counts. The probe then calls `AsmHashLoad` and
`UAsmHashLoad` in order.

When HolyC calls `CmpFillTables`, each register map and token table
becomes visible as soon as its allocation succeeds. If a later allocation
raises `OutMem`, the caller keeps the completed tables. The field that
would receive the failed allocation keeps its old value. In
`Compiler/UAsm.HC`, `UAsmHashLoad` sets both counts and all three masks
before allocating the 16/32-bit table, then the 64-bit table. It fills
and sorts them only after it has both pointers. The native module loader
stages these tables privately so a failed boot can release its allocations.

[CompilerHeapProbe.HC](../Linux/Fixtures/CompilerHeapProbe.HC) uses a
private heap to stop at each of the eight allocations. It also checks
two successful reloads against the original tables, including the order
of every instruction pointer. The test restores the caller's compiler
records before releasing the heap.

The guest's `AsmHashLoad` reads `OpCodes.DD` in the current directory
and uses the active `ST_ARG_TYPES` list. It sets `cmp.asm_hash` before
parsing. A duplicate opcode or alias raises `Compiler` and leaves the
partial table visible. Adam's hash chain changes only after the internal
types are installed. The module entry keeps its own cached boot path
and status reporting. Both paths share the dictionary parser. The
parser bounds each form at four opcode bytes and each opcode at 32 forms
to fit the storage in `Compiler/AsmInit.HC`.

The HolyC entry allocates the dictionary header and buckets through
`Kernel/KHashB.UCPP::HashTableNewCpp`. It then requests a single
544-byte buffer for opcode forms from the calling task. When the
lexer and dictionary use the same heap, each opcode keeps its token
string. An alias copies the completed instruction records and keeps its
own name. If an opcode or register allocation fails, the parser reports
`OutMem`. Duplicate names still raise `Compiler`.

As `AsmHashLoad` adds the 17 rows from `internal_types_table`, it
updates `cmp.internal_types` after each insertion. For example, if
`I0i` succeeds and `I0` fails, the slot for `RT_I0` points to `I0i`.
[AsmHeapProbe.HC](../Linux/Fixtures/AsmHeapProbe.HC) checks all 17
stopping points and a complete reload. It also limits the data heap
during the header, bucket and opcode buffer allocations. These checks
use a scratch directory on the RAM disk.

Terry A. Davis's `Compiler/CInit.HC::CmpLoadDefines` registers 14 lists.
`Compiler/CInit.UCPP` keeps the names and strings in that order.
`CInitBootCpp` calls the checked initializer before `AsmHashLoad`.
The public `CInit` in `Compiler/CMain.asm` calls `CmpLoadDefines`
directly so a HolyC exception reaches its caller.

Each call in `Compiler/CInit.asm` passes the name and literal to the
kernel's `DefineLstLoad`. Adam owns the records, names, copied data,
indices and source links. The indices point into the resident compiler
module. An exception leaves earlier lists in place. A later opcode
failure retains all 14. [Host modules](HostModules.md#compiler-definition-lists)
records the counts and initialization order.
`Compiler/RuntimeHeaders.UCPP` supplies the missing typed `DefineMatch`
declaration from `Kernel/KernelC.HH`; its existing public adapter and
runtime implementation retain their three-argument ABI.
The common source and native failure-phase evidence are recorded in
[Boot.md](Boot.md#compiler-definition-lists).

## Compiler primitive types

`Compiler/CInit.UCPP::internal_types_table` preserves the 17 entries at
the start of pinned `Compiler/CInit.HC`, including `I0i` and `I0` with
raw type 2. `Compiler/CompilerA.UHPP` declares the 10-byte
`CInternalType` record and checks its field offsets. The compiler
module exports the actual writable 170-byte array under its reference
name. `Compiler/AsmInit.UCPP::CmpFillHash` reads that array directly;
its former private primitive list has been removed.

C++ string initialization zeroes the unused bytes of each `name[8]`.
Pinned `Compiler/PrsVar.HC::PrsVarInit2` instead copies the full fixed
array length from a temporary string. The checked-in `Compiler.BIN`
therefore contains nonzero bytes after some name terminators. This
translation retains zero-filled tails; it does not reproduce those
bytes from temporary storage. The common probe checks the declared
fields and terminated names, while the native host check verifies the
entire deterministic C++ table before and after module initialization.

The six integer-view classes remain separate and follow their
`Kernel/KernelA.HH` order: `U16`, `I16`, `U32`, `I32`, `U64`, and `I64`.
Their base records retain raw type `RT_PTR`, as in `PrsClassNew`; a
`fwd_class` link identifies the scalar primitive. `ClassRawType` follows
the complete forwarding chain, matching `OptLib.HC::OptClassFwd`.
Each primitive uses `PrsClassNew`'s existing allocation for one base
record and four pointer records. `PrsClass` accepts both zero-width
raw types. The indexed parser accepts them on either side of a cast.

`Compiler/PrsExp.HC::PrsUnaryModifier` applies the class to an operand
without allocating an instance. The linked parser already follows that
path. In `PrsExpNative.UCPP`, `PrsCastValue` accepts empty and forward
classes, and `PrsTypeCast` uses the same raw value type as a class load.
Member selection still uses the class record. A plain class with a single
byte field can therefore take a full word increment through a cast.
`RecordCastProbe.HC` checks the carry into the next byte, the neighboring
word, writes through a member and casts of computed values. The indexed
test and both guests' public compilers print `Record casts 1FF 1F DONE`.

The declaration paths follow `Compiler/PrsStmt.HC::PrsClass`
and `Compiler/PrsVar.HC::PrsVarLst` for complete classes and declarations
with zero storage width. They distinguish them from incomplete
external classes, preserve their member offsets, and allow address
expressions without allocating extra space in the stack frame or AOT
image. `BackCNative.UCPP::CCodeOut::Convert`
leaves floating-point results unconverted when either side is `I0` or
`U0`.

Zero-width pointer increments and decrements compile with a zero stride.
`BackB.HC::ICPreIncDec` and `ICPostIncDec` use the pointee size, and
`BackA.HC::ICAddSubEctImm` omits the zero update. `PrsExpNative.UCPP::IncDec`
and the increment/decrement emitter preserve the pointer value without
writing it back. `ZeroWidthDeclProbe.HC` exercises prefix and postfix
updates on local pointers, empty classes, indirect lvalues, and AOT code.

`PrsExpNative.UCPP::PrsCastValue` follows `Compiler/PrsExp.HC::PrsUnaryModifier` for
postfix array casts. It reads the dimensions through `PrsArrayDims` and
keeps them with the intermediate code until code generation finishes.
An unparenthesized lvalue supplies its storage address. A parenthesized
address expression supplies its value. The resulting array supports
dimension-based indexing and writes through the view. `ArrayCastProbe.HC`
checks both address forms in source execution and in code compiled by
`Cmp` and loaded by `Load` on UnholyOS and the pinned TempleOS DVD.

`Compiler/AsmInit.UCPP::CmpFillHash` supplies the signed and unsigned
integer limits from `Kernel/KernelA.HH` as defines for both source
execution and `Cmp`. The minimum signed values retain the reference's
parenthesized negative expressions. The probe includes `KernelA.HH` when
the compile environment needs those definitions, as in stock `Cmp`.

As in `Compiler/AsmInit.HC`, the last registration for a raw type wins.
`cmp.internal_types[RT_I8]` points to `Bool` in `cmp.asm_hash` and
`RT_PTR` shares the `I64i` entry. Temporary compilation scopes
inherit the dictionary and own their class declarations.
Destroying a scope leaves the dictionary and its type slots intact.

`Kernel/KernelACompiler.UHPP` preserves the 536-byte `CCmpGlbls` and
56-byte `CUAsmGlbls` from `Kernel/KernelA.HH`. The 232-byte embedded
`CIntermediateCode` uses a packed ABI record. The native optimizer
continues to use indexed nodes. `Compiler/CInit.UCPP::CmpFillTables`
builds the three character-pair tables for `Lex`, the packed precedence
and opcode table for `PrsBinaryOp`, and the two register maps for
`OptPass3`. The lexer uses the first two slash entries for block and
line comments and the third for division assignment.
`compiled_lines` remains at byte 528.
As in `Compiler/Lex.HC::LexGetChar`, the lexer counts newlines
from plain source and DolDoc entries before returning the character.

`Compiler/UAsm.UCPP` follows `Compiler/UAsm.HC` to build separate
16/32-bit and 64-bit views of the opcode dictionary, sort them, and
choose an entry with a binary search. The search reads the live
table on each call. The two operand sizes checked by `Ui` share
the search up to the first matching opcode byte.
The leading comma in
`OPCODE REP_OUTSB` contributes an empty entry to the sort. The
HolyC assembler selects that zero-length form and emits the zero count
byte as its final opcode, as in `Compiler/Asm.HC`. The
disassembler preserves the table's tie order, including the `XCHG`
forms selected for `0x90` and the position of `FWAIT`.

The compiler exports `InstEntriesCompare`, `InstEntryFind` and
`UAsmHashLoad` for HolyC `extern` declarations. The comparator takes
two instruction pointers. The native sort adapter dereferences the two
array slots before comparing them. `InstEntryFind` returns the selected
record before `Ui` checks the wide form of a 32-bit operation.
Calling `UAsmHashLoad` builds fresh tables on the calling task's heap.
An empty dictionary replaces both tables. Legacy-only instructions
populate the 16/32-bit table and leave the 64-bit count at zero.
`UAsmModesProbe.HC` replaces the midpoint of each startup table for one
lookup to check that in-place changes take effect immediately.

`Ui` tests the low byte of `just_ins` and keeps the full 64-bit mode
arguments. A segment size other than
16 or 32 starts with 32-bit operands and 64-bit addresses. Only 64
selects the wide table and treats bytes 40–4F as REX prefixes. The
`U` and `Un` adapters in `Compiler/UAsm.asm` call `PrintWarn` from
their HolyC frames so the 16-bit warning identifies its callers.
The source tour follows `U` to this adapter.

`Linux/Fixtures/UAsmSearchProbe.HC` compares adjacent entries in both
directions and hashes the records selected for all 65,536 initial byte
pairs with zero trailing bytes. It covers 16- and 32-bit operations in
their own segments and 32- and 64-bit operations in a 64-bit segment.
It also changes the operand mask, reloads the tables, and checks a
one-entry table through both `InstEntryFind` and `Ui`.

`Linux/Fixtures/CompilerTablesProbe.HC` checks every byte of the 924
16/32-bit and 909 64-bit instruction records in sorted order through
`uasm`. It also hashes all 295 entries of each operator and lexer
table. Both VMware guests produced the same six hashes with one CPU
and 1 GiB of RAM. `test-uasm-jit` and `test-uasm-aot` exercise the
same checks through source execution and a loaded module.

`Ui` uses the register and interrupt definition lists, preserves repeated
segment overrides, and formats x87, absolute memory and branch operands.
Both operands use `uasm.signed_arg_mask`, including the ModR/M operand
in either position. Like `Compiler/UAsm.HC`, the public disassembler
consumes the whole prefix sequence even when it exceeds the processor's
15-byte instruction limit. It displays up to eight segment overrides and
twelve hex bytes. The internal compiler trace still stops at its supplied
buffer boundary. `UAsmMaskProbe.HC` checks the mask, repeated operand
size changes and a 20-byte input in both listing modes.
For `INS`, it prints the ModR/M register before the fixed `DX` operand
name, as in `Compiler/UAsm.HC::Ui`.
Branch operands use the debugger's symbol format in debug mode and
prefer a source link in normal mode. `U` walks an instruction count.
`Un` tests the start of each instruction against the byte range and
finishes the instruction even when it crosses the end. Full listings
prepend a DolDoc source link for mapped addresses in normal output and
show up to two groups of six bytes. `U` and `Un` emit the reference
highlight commands around the listing. For an empty opcode record,
`Compiler/UAsm.HC::Ui` prints the mnemonic and leaves RIP unchanged.
The C++ byte-count loop in `Un` stops after printing such a record
to avoid repeating the same address forever.

HolyC callers of `U` and `Un` see `Print` for both highlight commands and
each instruction. Even an empty listing sends the two commands. The bounded
C++ trace still writes directly to `PutS`. `UAsmHashLoad` publishes the first
table before it asks for space for the second. Both sorts use the operand
mask that the last heap callback left in `uasm.ins64_arg_mask`.
[UAsmFrames.HC](../Linux/Fixtures/UAsmFrames.HC) records the buffers and
callers, changes the mask during the second allocation and checks the order
of both tables before restoring the original dictionary.

`UAsmRowsProbe.HC` selects each nonempty dictionary record in isolation.
It checks the instruction text and length in 16-, 32- and 64-bit modes.
For branch operands it checks the displacement in place of the printed
address. The probe also supplies custom operand widths and checks that a
trailing zero advances RIP without changing the displayed memory address.
These checks cover the selected encodings. The full combination of
prefixes, operands and debugger contexts still needs comparison.

The operand fields in `Compiler/UAsm.HC::Ui` accumulate text in order.
The register encoded in the opcode comes first, followed by the ModR/M
fields and then the fixed name or immediate. The x87 stack index uses
the last byte consumed at that point. A mnemonic and a direct r/m register
name pass through `CatPrint` as formats. The other register is a list value,
so a doubled percent sign there stays doubled.

[UAsmFieldsProbe.HC](../Linux/Fixtures/UAsmFieldsProbe.HC) installs one
temporary opcode row and restores the original table before the listing
tests. It checks both operand orders, percent signs, and the state after
`StrPrint` throws. The jump target resets to -1, while the caller keeps
the original instruction pointer and output. The probe also writes both
forms of the listing over their own input. The C++ routine builds the
listing in local buffers before replacing the caller's bytes.

For an instruction longer than six bytes, `Ui` copies the first line and
passes the second to `CatPrint` as a format. A doubled percent in a
symbol therefore prints twice on the first line and once on the second.
If the second line asks for an argument, the first line and the text
before that field reach the caller. The instruction pointer stays put.
A relative branch has already written its destination by then.
[UAsmAddressProbe.HC](../Linux/Fixtures/UAsmAddressProbe.HC) checks both
exceptions and the cases that skip the second line.

Even a one-byte instruction formats both addresses before decoding.
Each address can add an entry to the function segment cache. A source
link can add another entry in a document. The `just_ins` flag discards
the columns after formatting them. [UAsmCacheProbe.HC](../Linux/Fixtures/UAsmCacheProbe.HC)
checks the cache index and the stored names in raw and document mode
for both values of the flag.

The primitive probe checks selected record fields and pointer
companions. Its original comparison at `24030d55` preceded the class
allocation and list-initialization changes below; it does not establish
complete class-record or allocation parity.
The common source and compiled-module comparison is recorded in
[Boot.md](Boot.md#compiler-primitive-types).

## Compiler class records

`Compiler/PrsLib.UCPP::PrsClassNew` follows the constructor in
`Compiler/PrsLib.HC`: five adjacent 128-byte records come from the
current task's code heap. Each starts with the class hash type, pointer
raw type, eight-byte size, and its pointer-star count. Only the base
record then receives size zero and a `last_in_member_lst` pointer to
its own `member_lst_and_root` slot. The four pointer companions retain
their zeroed list fields.

`MemberAdd` recognizes that empty-list sentinel. Its tree insertion
already assigns the root slot, so it skips the duplicate store through
the sentinel and appends normally through later real members. This
preserves the reference's layout without treating a pointer field as
a complete C++ `CMemberLst` object. Offset assertions cover the leading
`next` field and the class's tail field. The insertion path also accepts
a null tail.

The declarations built at startup use the same dimension head as
`PrsArrayDims` in `Compiler/PrsVar.HC`. Its `cnt` stays zero and
`total_cnt` holds the element count. Each child describes one axis.
Function parameters occupy eight bytes even for `Bool` and `U8`.
`MacroTask` keeps the unnamed argument from `Adam/DolDoc/DocMacro.HC`.

`Compiler/KernelRecords.UCPP` registers `CDocEntryBase` as the parent
of `CDocEntry`. A walk of the derived member list starts with `attr`.
`MemberFind` still finds inherited names such as `tag`. The callbacks
in `CDocEntry`, `CDoc`, `CDC`, `CTaskSettings` and `CMathODE` appear
where `Kernel/KernelA.HH` declares them, including the unions that
share offsets. The CPU and task fields come from several initializers.
`CmpMemberOrder` rebuilds each lookup tree after its last field arrives.

[HeaderLayout.HC](../Linux/Fixtures/HeaderLayout.HC) checks those lists,
duplicate padding, forwarded types, callback defaults and argument slots
on TempleOS and the rewrite. It reads the records in the running guest.

After failed completion of a forward class, `PrsClassDef` retains the
sentinel restored by `ClassMemberLstDel`; it no longer overwrites it
with null. That retry path is checked as native recovery behavior.
The constructor returns null if allocation fails. The pinned constructor
assumes the allocation succeeds. See [Boot.md](Boot.md#compiler-class-records)
for class lifetimes and the native retry checks.

[TaskTypes.HC](../Linux/Fixtures/TaskTypes.HC) follows
[Spawn](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Kernel/KTask.HC#L242) through two
generations. Each new task starts with its own table followed by its
parent's. All four table pointers in a new `CCmpCtrl` start at that
task's table. The parent's `I64` class and the internal `I64i` in
`cmp.asm_hash` keep their identities. A derived class declared by the
child is visible to the grandchild and stays out of its parent's table.

The prompt, menu parser, input filter and document executor use the
current table. A task with just the assembler table behind
its private table can evaluate expressions without acquiring an `I64`
class, a `CTask` class or a `Print` declaration.

`PrsClassDef` creates a separate record for each `extern class` declaration,
as `Compiler/PrsStmt.HC::PrsClass` does. The definition completes the latest
forward record. Source links and help indices come from the declaration
site, before the parser enters the class body; a failed completion retains
the forward record's metadata. `PrsClassBody` accepts the parenthesized
class and union bodies and final members without a semicolon that
`Compiler/PrsVar.HC::PrsVarLst` accepts. The declaration probe checks the
record identities, source links, layout and member access in JIT code and
the layout and access in an AOT module.

`Compiler/PrsVar.UCPP::PrsType` follows the class and union continuation in
`Compiler/PrsVar.HC`. After resolving pointer stars in a global
declaration, it can parse another
class body and link its record to the preceding type through
`fwd_class`. The new class keeps its own member layout and size.
`Compiler/PrsStmtNative.UCPP::PrsTopLevel` leaves the next statement for the
parser when a completed class body has no following declarator.
`make test-class-records` checks adjacent classes, a statement after a
class body, fields and forward links, and both source execution and a
compiled module.

Scalar classes may have a different size from the type reached through
`fwd_class`. The declared class still supplies the member offsets,
`sizeof`, and array indexing stride. `Compiler/PrsVar.UCPP::PrsVarInit2`
follows `Compiler/OptLib.HC::OptClassFwd` and advances the initializer
through the forwarded type's packed layout, as in `Compiler/PrsVar.HC`.
UnholyOS reserves enough temporary storage for that layout and writes the
declared size to the module. The class-record fixture checks wider and
narrower scalar classes in source execution and in a loaded module.

## Compiler function records

`Compiler/PrsLib.UCPP::PrsFunNew` follows `Compiler/PrsLib.HC`: five adjacent
168-byte function records come from the current task's code heap. Each
starts with `HTT_FUN`, pointer raw type, eight-byte size, and its pointer-star
count. Only the base receives size zero and the tail pointer to its own
`member_lst_and_root` slot. The four companions retain their zeroed
function-specific fields. Compile-time assertions cover the complete
`CHashFun` size and field offsets.

Named functions in `PrsStmtNative.UCPP`, pointer signatures in `PrsVar.UCPP`, and
runtime headers in `RuntimeHeaders.UCPP` use this constructor. Their callers still
set the return class, names, flags, arguments, defaults, and executable
address. `PrsFunPtrNew` returns the selected companion, while existing
`FunPtrBase` users recover the base with the 168-byte stride and free the
allocation once. The member-list sentinel uses the same insertion and
cleanup paths as class records.

For a function pointer, `Compiler/PrsVar.HC::PrsType` calls
`Compiler/PrsStmt.HC::PrsFunJoin` with a null name. The startup parser
now keeps `Cf_EXTERN` on that anonymous record, sets the JIT address
to `UndefinedExtern` and records the current output position when
compiling with an AOT control record. It copies public visibility and
calls `HashSrcFileSet` at the opening parenthesis of the argument list.
That gives the signature its own source link and help index, even inside
a class. The runtime declarations in `KernelRecords.UCPP` follow the
same argument cleanup rule. The zero-argument callbacks
`CTask.task_end_cb` and `fp_set_std_palette` have no `Ff_RET1` bit.

[PointerSig.HC](../Linux/Fixtures/PointerSig.HC) checks those two
callbacks, a public caller-cleanup pointer, a double pointer and a
variadic member. The JIT checks read the records and call through
the global pointer. The compiled module checks the indirect call
alone. Neither check reads the anonymous record during AOT compilation.

`Compiler/PrsVar.HC::PrsType` saves the symbol visible at a declaration's
identifier. `Compiler/PrsStmt.HC::PrsGlblVarLst` uses it to decide whether
a plain JIT `extern` already names a system export. The C++ declarator
remembers that distinction before advancing the lexer. An outer HolyC
function can hide a system export. In that case a new forward declaration
in the current table must still participate in the next definition's
header checks. This occurs when `Sup1Distro/DbgMakeAdam.HC` includes
`AExts.HC` and later defines `Mount` in `DbgMount.HC`. An explicit
`_extern` continues to resolve its named alias.

`CmpRuntimeHeaders` also supplies the `I64 HashVal(CHash *tmph)` declaration
from `Kernel/KernelC.HH`. Its existing kernel export and HolyC adapter now
have typed metadata in both source execution and AOT compilation tables.

The block requests 840 bytes. Including its heap header, it costs
856 bytes normally and 888 with `HEAP_DEBUG=1`. Previously, named
functions used one 184-byte data-heap block,
and signatures allocated only enough records for their declared pointer
depth. The C++ constructor retains its existing null return on allocation
failure; the pinned constructor assumes success. Shared compiler
registration, source metadata, register allocation, and external-usage
list responsibilities still require further alignment.
The paired allocation and pointer layout checks, native source and AOT
checks, and outstanding reference fixture are recorded in
[Boot.md](Boot.md#compiler-function-records).

## HolyC assembler

`Compiler/Asm.UCPP` implements the HolyC entry points from
`Compiler/Asm.HC`. `Compiler/Asm.asm` adapts the guest stack to the C++
calls. `PrsAsmBlk` leaves the closing brace for `PrsStmt`. With
`CMPF_ONE_ASM_INS`, it consumes consecutive instructions and assembler
keywords and leaves the next token for the caller. `PrsAsmInst` selects
the first shortest matching form. It counts the opcode, REX, ModR/M,
SIB, displacement and immediate bytes when comparing candidates.
The emitter groups the bytes before the displacement into one write
unless a listing needs each byte separately.

`Compiler/AsmNative.UCPP` holds the compiler's own parser and layout
state for JIT and AOT assembly. In 64-bit mode both paths encode a
numeric address such as `[32]` relative to the end of the instruction.
`make test-function-records-source` runs `AsmInstProbe.HC` directly
and as a loaded module. The corresponding stock DVD runs use
`TestBoot --asm-inst-reference` and `TestBoot --asm-inst-module-reference`.

`Compiler/AsmResolve.UCPP` holds `AsmResolve` and
`AsmUnresolvedAdd`, corresponding to the routines in
`Compiler/AsmResolve.HC`. The compiler resolves known addresses as it
emits each block. `AOTGlblsResolve` handles references to later blocks.
JIT assembly publishes its labels after resolving the block.

The assembler shares `CCmpHeap` with the lexer. When a HolyC program
logs allocations, the assembler calls the heap through the current
HolyC frame. The log can distinguish a fixup in a data directive from
one in an instruction. In `Compiler/AsmLib.HC` a four- or eight-byte
write that reaches a block boundary goes through `AOTStoreCodeU8`.
The assembler keeps that call visible when it allocates another block.
Without a heap log it can still copy consecutive bytes together.

`AsmUnresolvedAdd` copies an import name separately from the name in
the patch list. As in Terry A. Davis's `Compiler/AsmResolve.HC`, a caller
that supplies a standalone controller can keep that string after
`AOTGlblsResolve` frees the site. The caller must save the pointer
before resolution and free the string when finished. For blocks that
`CmpJoin` owns, the rewrite releases its private copy during resolution
or when it discards the block.

`Compiler/CMain.UCPP` exposes `CmpJoin` and `CmpBuf` from
`Compiler/CMain.HC`. The assembly calls in `Compiler/PrsStmt.HC` can
start on the `asm` keyword or the first opcode. The guest receives a
`CAOT` linked to the enclosing block. A successful call restores the
previous compiler context. If a `CMPF_ASM_BLK` error reaches an outer
`catch`, the handler can inspect the active controller and bytes already
emitted. The two records live on the guest heap for that reason.

`CmpBuf` attaches a controller to the task's compiler queue. `CmpJoin`
gives the module a private symbol table over `cmp.asm_hash`. It calls
`LexStmt2Bin` for each statement and adds an `IET_MAIN` record for
each callable result, including offset zero. `AOTGlblsResolve` patches
forward calls and collects imports and exports. The in-memory result
retains source links, call widths, heap references and the nested
assembly queue. A direct JIT call parses one statement into the
caller's instruction queue.

`Compiler/CMain.UCPP::CmpCpp` wraps the project in an include and sends
it through `CmpBuf`, as in `Compiler/CMain.HC::Cmp`. The project supplies
its own types and imports. `AOTBinMake` writes absolute sites first,
then heap references, exports and the remaining records in queue order.
The TOSB file ends on a 16-byte boundary. The compiler reports the
diagnostic count even when the file system rejects the output write.

`Compiler/CMain.HC::CmpJoin` takes different paths for JIT and AOT
assembly. In JIT mode `PrsStmt` adds inline labels to the function's
queue. `InlineAsmProbe.HC` and `GotoProbe.HC` branch across those labels.
In AOT mode `LexStmt2Bin` starts a new queue for each block. The assembler
can look up a HolyC goto label in the enclosing function. A HolyC goto
cannot use a label defined inside the assembly block. As in the
reference, `LexStmt2Bin` deletes the instruction queue and restores the
enclosing compiler with `COCPopNoFree` and `COCAppend`. The block's
temporary labels remain allocated. One `@@again` label accounted for
128 bytes in the VMware comparison.

`CmpJoin` saves a copy of the hash table context and installs the catch
on its own HolyC frame. It accepts `Compiler` outside an assembly block.
An exception in an inline assembly block reaches the enclosing handler
with the block's records still in place. After an accepted error, the
module handler frees its result and binary blocks, restores the previous
context and releases the context copy and AOT controller. It leaves
the failed parser and symbol tables allocated. `CmpBuf` unlinks the
compiler on either return and calls `CmpCtrlDel` only on success.

The native image writer calls `CmpBufBinCpp` to build temporary kernel
configuration functions. These run in the caller's task. If a size
expression fails, `CmpImageAbort` releases its private compiler tables,
queues and unfinished module. The public HolyC entries keep their
original ownership rules.

`PrsExpression` reports an unbalanced operator stack before the call to
`Free`. If that report throws, the stack stays allocated. An invalid
local export in `PrsAsmBlk` also keeps the label record and its name.
[PrsAbortProbe.HC](../Linux/Fixtures/PrsAbortProbe.HC) checks the error
count, compiler and exception stacks and both heaps after eight failures
in source and loaded code.

`CmpBuf` returns the parent and its child records on success, including
skipped blocks. `PrsFun` emits `IC_ENTER` first, so a child whose `rip`
is still zero owns its original image and absolute address list. The
other children share the function image and have transferred their
sites. `AOTChildrenDel` uses that distinction when `Cmp` finishes writing
the binary. `OptPass4` can also discard an unreachable `IC_ASM` before
pass 10. `ICF_CODE_FINAL` distinguishes transferred JIT code from a block
that `AOTDiscardAsm` can free.

[`AsmAbortProbe.HC`](../Linux/Fixtures/AsmAbortProbe.HC) checks the
task's heap counters and active compiler after eight errors in
`Compiler/Asm.HC` and `Compiler/AsmLib.HC` paths. These include a
second block failing after a 65,539-byte `DU8`, a missing label colon,
an exported local label, and unresolved `ALIGN` and `DUP` expressions.
It then compiles a function under the same name and calls it.

`CmpJoinProbe.HC` checks the records and executes the returned code.
The DVD runs use `TestBoot --cmp-join-reference` and
`TestBoot --cmp-join-module-reference`.
`PrsBufProbe.HC` calls through a forward declaration and inspects two
inline assembly blocks. `PrsLinkProbe.HC` checks 32-bit and 64-bit
imports and global data heap references. `PrsUnitProbe.HC` follows
a JIT statement into `ExeCmdLine` and checks three AOT entry points
selected by directives. `PrsRecoverProbe.HC` compiles and executes a
fresh buffer after each of four errors. The reference modes use
`--prs-<name>-reference` and `--prs-<name>-module-reference` with
`buf`, `link`, `unit` or `recover`.

`Compiler/CMain.UCPP` implements the two assembly fixup calls from
`Compiler/CMain.HC`. `CmpFixUpJITAsm` applies the address of the block,
publishes exports in the task hash table and resolves each group of
imports by its first name. It consumes the block descriptor. The caller
retains the code buffer. `CmpFixUpAOTAsm` uses the enclosing module's
offset instead. It moves absolute sites onto the controller's list and
appends remaining imports and exports to the parent queue in order.
Both functions count a goto use on the original label before following
`CCodeMisc.fwd` through `Compiler/OptLib.UCPP::OptLabelFwd`.

In `Compiler/PrsStmt.HC` a top-level assembly block calls the JIT
fixup directly. For an inline block `Compiler/OptPass789A.HC` chooses
the fixup when it reaches `IC_ASM`. Both guest paths keep the HolyC
call frame for heap hooks, unresolved names and disassembly. An export
uses the task's hash table after `CAlloc` returns. A heap hook can
change that table before `HashAdd`, and the next import must see
the new definition.

The guest calls use the packed `CAOT` records from `Kernel/KernelA.HH`.
The native parser still builds its own segment and expression records.
Both paths share signed range checks and unaligned operand stores.
Deferred 32-bit displacements in `AsmResolve` retain the reference's
truncation rule. `AsmFixProbe.HC` exercises both calls from source and
loaded code. The DVD comparisons use `TestBoot --asm-fix-reference`
and `TestBoot --asm-fix-module-reference`.

In top-level AOT assembly, `CAsm::SymbolRef` and `GlobalLabel` follow
`Compiler/PrsExp.HC` at `pu_new_sys_sym` and `Compiler/Asm.HC::PrsAsmBlk`.
The first reference or definition puts the label in the project hash
table. The definition provides the source link and the emitter fills in
the address. This preserves the order of labels that share a hash
bucket, including forward references across assembly blocks.
`AsmMapOrderProbe.HC` checks both cases and the loaded displacement.
`test-original-distro` compares the ordered links, binary table numbers
and function line ranges in the two guest-built compiler and kernel
maps. Machine addresses depend on the emitted code and can differ.

For assembly inside a function, `Compiler/PrsStmtNative.UCPP` records
`IC_ASM` as in `PrsStmt` in `Compiler/PrsStmt.HC`. The assembler
retains the references until `Compiler/BackCNative.UCPP` assigns code
offsets, following the `IC_ASM` case in `Compiler/OptPass789A.HC`.
The statement compiler and assembler share the function's frame offsets.
Their named labels use a single function-local table, following
`COCGoToLabelFind` in `Compiler/PrsLib.HC`. The back end assigns offsets
to HolyC and assembly labels before patching branches in either direction.
`Compiler/CMain.UCPP` emits TOSB exports at assembly label offsets,
`IET_REL_I32` and `IET_IMM_I64` for named imports, and
`IET_ABS_ADDR` for image-base fixups.

The raw `PUT_HEX_U64`, `PUT_HEX_U32`, `PUT_HEX_U16`,
`PUT_HEX_U8`, `PUT_CHARS`, and `PUT_STR` entry points from
`Kernel/StrA.HC` live in `Kernel/StrA.asm`. They retain register
arguments and call the C++ text routines through explicit adapters.
`StrPrintHex` and `PutHex` live in `Kernel/StrA.UCPP`. `PutHex` returns
early for a negative width to keep its 17-byte buffer in bounds.
`StrPrintHex` sign-extends negative values beyond sixteen digits and
returns the address after the last digit. A nonpositive width returns
the destination pointer.
`MPrintDate` and `MPrintTime` in `Kernel/StrPrint.UCPP` use the same
local-time conversion as `%D` and `%T`. The `KernelC.HH` signatures for
those helpers and `EdLiteFileLine` are registered by
`Compiler/RuntimeHeaders.UCPP`. The date and time adapters live in
`Kernel/KUtils.asm` and the editor adapter in `Kernel/EdLite.asm`.
`Compiler/AsmInit.UCPP` installs the register save and restore macros
from `Kernel/KernelA.HH`. The lexer expands `PUSH_REGS`, `POP_REGS`,
`PUSH_C_REGS` and `POP_C_REGS` through the same path as `#define`.
`SF_RBP`, `SF_RIP` and `SF_ARG1` through `SF_ARG8` are definitions too.
HolyC can read their original hexadecimal text with `Define`.

[`Compiler/KernelDefines.inc`](../Compiler/KernelDefines.inc) lists the
1,566 named definitions in Terry A. Davis's `Kernel/KernelA.HH`.
[`Compiler/CompilerDefines.inc`](../Compiler/CompilerDefines.inc) lists the
341 in `Compiler/CompilerA.HH`. Both follow declaration order. The boot test
reads the two original headers and checks each name, replacement string,
source line, help topic and visibility in the guest. The replacement text
includes spaces before line comments because HolyC can read them with
`Define`. The one extended pattern, `FILEMASK_SRC`, also matches UnholyC++
sources and their compressed forms. Two quoted headings in `KernelA.HH`
have no identifier.

`MN:cmp` and `MN:uasm` open `Compiler/Compiler.PRJ`. The two
`mon_start_days` arrays point to `Kernel/KDate.HC`, and `old_ms` and
`ext_ASCII_task` point to `Adam/Win.HC`. Their native bindings use
imported addresses so HolyC and C++ share the same storage. The source
index also records the six C++ declarations for file searches.

[`Compiler/KernelBootRecords.inc`](../Compiler/KernelBootRecords.inc) supplies
both 32-byte FAT32 directory layouts. The long name occupies three separate
arrays of five, six and two UTF-16 code units. The original
`FAT32_ENTRIES_PER_BLK` and `FAT32_ENTRIES_BITS` expressions use
`sizeof(CFAT32DirEntry)` and `Bsf` to compute 16 and 4.

The same table describes the ten-byte `CPatchTableAbsAddr` and the
14-byte `CAP16BitInit` in Terry A. Davis's `Kernel/KernelA.HH`. The patch
record keeps the original spelling `abs_addres` and the one-element array
at byte 6. The AP startup record places the GDT limit at byte 4 and the
base address at byte 6. The boot test checks the source line, help topic
and visibility of all 164 classes and unions in `KernelA.HH` and both
classes in `CompilerA.HH`. The normal heap configuration selects the
declarations of `CMemUnused` and `CMemUsed` after `#else`. The test
checks selected layouts separately. DolDoc follows the active HolyC
declaration for both heap records. If the live link is absent, the
index points to the corresponding struct in `Kernel/KernelA.UHPP`.
Unique native type aliases such as `CTemplateAddr` and `GrCurveDraw`
open their declarations. An alias leaves an existing HolyC entry such
as `CFifoU8` intact. In DolDoc, `MN:COptReg` opens
`Compiler/CompilerA.HH` and `FF:::/Compiler/CompilerA.UHPP,struct COptReg`
opens its native counterpart.

The DVD and disk images include the compiler declaration tables listed in
`Linux/MakeBootMedia.mk`. In the editor, `MN:TK_SHR` opens the definition
in `Kernel/KernelA.HH`. The search `FF:::/Compiler/KernelDefines.inc,TK_SHR`
opens the corresponding native table entry.

`AsmHashLoad`, `AsmPrsInsFlags`, and `AsmPrsArgType` in the same
file read Terry A. Davis's unchanged `Compiler/OpCodes.DD` from the
pinned tree. `AsmPrsArgType` uses the operand list from
`Compiler/CInit.HC`. Each Makefile ISO target includes the dictionary at
`Compiler/OpCodes.DD`; `AsmHashLoad` reads it through `FileReadCpp` and
releases the source buffer after parsing. The old assembly embedding
has been removed.
`Compiler/Asm.UCPP` uses its opcode, alias, and register records for
instruction selection and emission. `PrsAsmInst` in `Compiler/Asm.HC`
selects the short `MOV` forms between `AX` or `EAX` and an absolute
address. The `MOFFS` encoding uses a two-byte address in `USE16`
and a four-byte address in `USE32`, independent of operand size.
`USE64` keeps the ordinary memory forms. Far operand forms remain
pending. [Pinned opcode dictionary](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/OpCodes.DD)

The reference's `Kernel/KMain.HC` changes to `/Compiler` before loading
the compiler. `CInit`, called by `Compiler/CMain.HC`, then invokes
`AsmHashLoad`, whose filename is relative to that directory.
`Kernel/KMain.UCPP` also enters `/Compiler` and returns to `/` before
`StartOS`. The native module loader still takes the absolute path
`/Compiler/Compiler.BIN` on the selected boot drive. The dictionary
read uses `::/Compiler/OpCodes.DD`. A failed dictionary read returns
`false` without
publishing the shared table, permitting a later retry. Non-null input
retains the existing parser behavior.

The startup-test ISO's opcode-resource probe runs after reverse-import
binding and before `CInitHC` so it can exercise the missing first read,
retry, and cache through the loaded compiler. Its temporary drive and
task state are restored before the module entry. Normal startup lets
`CInitCpp` load the dictionary. KMain rejects a failed entry or a
status other than `1` before setting `RLF_COMPILER` or initializing
the later Adam subsystems. The controlled diagnostic and return to
the idle path use the C++ status contract; the reference's startup
failure after a missing dictionary has not been reproduced.

`ORG` and `PrsBinFile` in `Compiler/Asm.UCPP` follow `Compiler/Asm.HC`.
`BINFILE` uses `ExtDft` and `FileRead` with the native `.BIN` default.
`Compiler/CMain.UCPP` writes the requested origin into `CBinFile.org`.
`Kernel/KLoad.UCPP` places the module header at that address and uses
the following bytes as the relocation base. The loader validates the
patch table and allocates patch records before copying to caller-owned
storage.

Relative instruction forms follow `PrsAsmInst` and `AsmStoreNum` in
`Compiler/Asm.HC`. `AsmResolve` checks the chosen displacement width
after labels are resolved, following `Compiler/AsmResolve.HC`.
Literal targets and local labels use offsets in the assembled image.
Named imports keep the chosen width in their TOSB relocation records.
The opcode scan reports `no size specified` when neither operand has
a size, another form matches, and the first choice has no default size.
Like `PrsAsmArg` in `Compiler/Asm.HC`, x87 stack registers have size 8
for this check, including in 16- and 32-bit instruction streams.
Memory-only `M64` operands also remain valid in `USE16` and `USE32`.
The assembler directive probe checks `FLD`, `FMUL` and `FSTP` with
32-bit addresses, including the address-size prefix in `USE16`, in
both source execution and AOT modules.
Relative branches keep the requested width. If an
8-bit form exists, the assembler warns when a wider displacement
falls in the reference's range of -124 to 123. A target known during
parsing contributes to the compiler's warning count. A warning
printed later by `AsmResolve` leaves that count unchanged.

The two warnings also have different callers. `AsmStoreNum` calls
`LexWarn` while `PrsAsmInst` still has the current operands. A forward
branch reaches `AsmResolve` through `AOTLocalsResolve` when the assembler
closes the local scope. A global label goes through `AOTGlblsResolve`
at the end of `CmpJoin`. The handler in `Compiler/CMain.asm` reads
the compiler and flags from that entry's four-argument frame. The
caller can be `CmpBuf` or `PrsStmt`. The indexed parser keeps the same distinction
when applying fixups after parsing. Direct calls from HolyC retain
the caller's own frames, including on a branch range error.

`PrsOffsetOf` in `Compiler/PrsExpNative.UCPP` follows the member path in
`Compiler/PrsExp.HC` and sums byte offsets for a path such as
`CTask.last_fun`. The assembler uses that value in data and instruction
operands. It shares the same `sizeof` and `offset` parsing with HolyC
expressions. `Compiler/CMisc.HC` uses a member displacement after an
`FS:` override. The following bracket is parsed as an assembly address.

`Compiler/PrsExp.HC::PrsSizeOf` reads a global's recorded byte size
directly. Both parsers read `CHashGlblVar.size` through the global
record. A compile-time assertion checks that this field has the same
offset as `CHashClass.size`. For a local or a selected member, the
parser multiplies its class size by its own dimension count. Only a
member selection needs to follow the global's `var_class` pointer.

For a function or exported symbol, `sizeof` subtracts the first code
address from the end of the last line. `CDbgInfo::CodeSize` widens
both addresses before subtraction. `HashEntrySize` and `HashEntrySize2`
in `Compiler/CHash.HC` use this calculation for functions too.
[RecordedSize.HC](../Linux/Fixtures/RecordedSize.HC) changes its own
array's recorded size from 28 to 71 during compilation, then restores
it. It checks the HolyC expression and inline assembly operand, a
descending pair of line addresses and an empty line range. The module
uses the original array size and skips the JIT record changes.

TempleOS keeps the line table for a compiled function on its hash entry.
For a native function such as `CAlloc`, the HolyC declaration and the
export can occupy separate tables. `Compiler/CHashSize.UCPP::HashCodeSize`
checks the declaration first. When its map is absent, the parser and
`HashEntrySize` use the same address lookup as `Uf`. The export must
match the entry point. An explicit `_extern` declaration such as
`MAlloc` retains its own source link and has no code size.

`Kernel/FunSeg.UCPP::SourceExport` computes the name hash once with
`Kernel/KHashA.asm::SYS_HASH_STR` and checks the corresponding bucket
in each table. This preserves the export's use count. The map stays
with its owner for deletion and memory accounting by `HashEntrySize2`.
The `test-native-source-map` fixture checks the size in HolyC, inline
assembly and the instruction emitted by `PrsSizeOf`. Each system uses
its own code addresses and can produce a different byte count.

`Compiler/AsmLib.UCPP` implements `AsmLineLst` from
`Compiler/AsmLib.HC`. It keeps offsets into the active source so a
popped include cannot leave a stale line pointer. `LexPutLine` in
`Compiler/CExcept.UCPP` handles plain source and calls `DocPutLine`
for DolDoc. Listing output uses provisional instruction bytes from
`AsmStoreNum` before symbols are fixed up.

`Compiler/CExcept.UCPP::LexWarn` follows `Compiler/CExcept.HC` for the
current lexer location and the function's source link. `Compiler/Lex.UCPP`
uses it for false `#assert` directives. `Compiler/PrsStmtNative.UCPP` uses the
reference return-value warnings and reports an unused explicit extern
when its definition joins the current namespace. Class and union
definitions use the same warning when completing an unused forward
declaration, following `PrsClass` in `Compiler/PrsStmt.HC`. `Cmp` includes
these warnings in its summary. Function headers follow `PrsFunJoin` and
`LexLib.HC::MemberLstCmp` for return classes, parameter names and classes,
and numeric and string defaults. The comparison uses the earlier argument
count and the reference limit for variadic member lists. AOT compilation
skips the runtime bindings that UnholyOS seeds in its compiler table.
`PrsVar.HC::PrsVarLst` owns string defaults even when a string address is
declared as an integer word. `PrsVar.UCPP::PrsFunArgs` copies a terminated
literal address in the generated expression allocation for `I64` and
`U64` arguments and marks it with `MLF_STR_DFT_AVAILABLE`. The existing
AOT string-constant emission then places the value in the module instead
of embedding an address from the compiling task. Scalar expressions and
the existing AOT restrictions on nonliteral addresses are unchanged.
`PrsNoWarn` accepts a comma-separated list of local names and marks their
`CMemberLst` entries. The function parser uses the lexer-maintained use
counts to report unused locals and unnecessary `no_warn` statements.
These messages follow `Compiler/PrsStmt.HC::PrsFun` and leave the
`Cmp` warning total unchanged.

`Compiler/PrsExp.HC::PrsAddOp` divides a pointer difference by the size
of the left element unless that size is one. `PrsBinaryValue` keeps the
division when the left pointer names a zero-byte marker. In particular,
subtracting a byte pointer from `&g->start` for a `CSprite` raises
`DivZero`. Cast to `U8 *` before subtracting to measure the byte offset.

`Compiler/PrsExpNative.UCPP` follows `PrsExpression2` in `Compiler/PrsExp.HC`
for `OPTf_WARN_PAREN`. It tracks surrounding operators through the
expression parser and suppresses the warning in macro expansion, as in
`Compiler/CExcept.HC::ParenWarning`. The local declaration parser uses
the function's class-base member tree for `OPTf_WARN_DUP_TYPES`, following
`Compiler/LexLib.HC::MemberAdd`. It indexes the first local declarator
in each statement by the class before pointer stars. `MakeAdam.UCPP`
enables both options while compiling the original Adam sources, as
`StartOS.HC` does before its Adam include. Each native source compile
has its own compiler context, so the options end with that compile.

`Compiler/LexLib.UCPP` and `Compiler/LexLib.asm` expose the private
`MemberClassBaseFind`, `MemberLstDel` and `ClassMemberLstDel` declarations
from `Compiler/CompilerB.HH`. HolyC can also declare `MemberLstNew`,
`MemberAdd`, `MemberLstCmp` and `MemberLstSize` as externs. The parser
and the HolyC entry point share the name and type trees. The parser
counts members after insertion, as `Compiler/PrsVar.HC::PrsVarLst` does.
`MemberAdd` leaves the count to its caller.

`Linux/Fixtures/MemberListProbe.HC` checks the trees, string defaults,
metadata, array dimensions and heap usage before and after deletion.
`MemberLstCmp` tests both list pointers before decrementing its limit.
If just one list ends at that limit, the comparison fails. The fixture
also compiles a function and looks up the first local by its base type.
`make test-function-records-source` runs it as source and as a loaded
module. The stock DVD comparison uses `TestBoot --member-list-reference`.

`Compiler/PrsVar.HC::PrsVarLst` parses an automatic local initializer
as an assignment after adding the member. For a plain name,
`PrsLocalAssignment` passes the declared lvalue to the expression parser
at the equals sign. For a function pointer or an array, `PrsType` saves
the lexer position just after the opening parenthesis or name. The
parser restores that token and reads the rest of the declarator again.
The saved position applies only within one include frame.

This explains why `I64 (*fn)()=123;` reports an invalid lvalue at
`INT:7B`, while `I64 (*fn)(I64 n)=123;` expects a dot at `n`. A local
array declaration with an initializer reuses the dimension as a
subscript. The diagnostics test compiles that example without calling it.
Static locals, global declarations and default arguments keep their
own initialization rules.

The compiler also registers the 65-byte `CCntsGlbls` guest class
from `Kernel/KernelA.HH`. Its typed `cnts` symbol aliases the
kernel storage defined in `Kernel/KGlbls.UCPP` and uses the export
from `Kernel/KLoad.UCPP` when linked in a TOSB module.

## HolyC switch statements

`PrsSwitch` in `Compiler/PrsStmtNative.UCPP` follows `PrsSwitch` in
`Compiler/PrsStmt.HC` for case ranges, implicit case values, and
`start`/`end` groups. Each group has its own `break` target. Dispatch
and fallthrough share the group entry code through `IC_SUB_CALL`.
Even an empty prefix keeps its source label. For two consecutive
`start:` lines, the second line can have an address before the first
case emits any instructions.

`OptPass3.HC` and `OptPass6.HC` keep the function's register plan for
these local calls. UnholyOS marks the entry with `IC_SUB_ENTRY` to
track the extra return address while aligning calls to C++ adapters.
An ordinary `IC_RET` ends the prefix. An early function return jumps
straight to the shared epilogue. In that case the first register pop
can take the address after the prefix call. `SubRegProbe.HC` checks
that address against the CALL in both systems, including loaded code.

`PrsSwitch` records the dispatch at the closing parenthesis or bracket.
The first token inside the braces marks the base of the jump table
offsets. A case label uses the first token after `case`. A default label
uses the colon, and a break target uses `end` or the closing brace.

`Compiler/BackCNative.UCPP::ICSwitch` follows Terry A. Davis's
`Compiler/BackC.HC` in dispatching directly through a register index.
For a zero-based table, a folded memory operand or a register whose low
three bits select RSP uses RDX. The latter avoids a SIB escape for
byte loads. These forms leave RAX intact. Expressions that still need
evaluation and indices adjusted by a nonzero lower bound use RAX.
The bounds check for `switch ()` uses a short or near JAE.
`switch []` skips that check. Both forms keep the indexed dispatch at
17 bytes, including padding after the jump.

`Compiler/PrsLib.UCPP::COCCompile` lays out strings and tables after the
function body. Following `Compiler/OptPass789A.HC`, the compiler chooses
signed byte, unsigned byte, signed word or unsigned word offsets from the
first label. Larger distances need absolute 32-bit entries. The AOT
loader relocates the table address, the base of a relative table and
each absolute entry. A second JIT layout recalculates table widths and
offsets after the code heap allocation.

`make test-source-map` runs `Linux/Fixtures/SwitchMapProbe.HC`. The
probe checks which lines have debugger addresses and exercises nested
cases, fallthrough, breaks and defaults. It runs five functions with
different distances between cases, checks their load opcodes and calls
each function with both case values, a gap and two out-of-range values.
Another switch checks a 128-entry range and a short jump to the default.
The stock DVD and UnholyOS both returned `3F7DF74 3F7DF74 FFF FFF`
for JIT and loaded code. The masks do not compare exact addresses.
`SubRegProbe.HC` also checks nested shared prefixes, the register
records for their locals, and the value of `GetRAX` after dispatch.
It exercises all five encodings with R13 as the index, including the
REX.B and REX.X prefixes and relocation of the table in a loaded module.

## Cooperative task scheduling

`Kernel/Sched.asm` follows `_YIELD` and `RESTORE_SETH_TASK_IF_READY` in
`Kernel/Sched.HC`. `Kernel/Sched.UCPP` maintains the runnable and child
queues. After an ordinary tick, `IRQ_TIMER` returns to `RESTORE_RSI_TASK`
to check the pending keyboard actions, task flags and wake time. The
scheduler resumes the interrupted task if it can run. Otherwise it walks
the queue. A tick at `SYS_IDLE_PT` wakes Seth.

`CurrentTask` and `CurrentCPU` in `Kernel/KernelB.UHPP` load the pointer
at offset zero through FS or GS, as `IC_FS` and `IC_GS` do in
`Compiler/OptPass789A.HC`. A register holding zero lets the CPU read
the same address without a four-byte displacement. The scheduler saves
RFLAGS before clearing the register in `TASK_CONTEXT_SAVE`.

A tick inside a trap handler on the idle stack resumes the handler.
Terry A. Davis's `Kernel/KInts.HC` tests
only the task pointer here. With the C++ sound routine, that test could
discard a handler after `Snd` took the sound semaphore. A second handler
then left the speaker on. The saved instruction pointer distinguishes the
idle halt from an interrupted handler.

`interrupt` and `haserrcode` follow the function flags in `Compiler/PrsStmt.HC`.
The generated epilogue uses `IRETQ` and drops the CPU error word when present,
as in `Compiler/OptPass789A.HC`. The handler saves the SysV caller-saved
registers used by native calls, alongside HolyC's RBX and any registers
allocated to locals. `IntEntryGet` and `IntEntrySet` follow `Kernel/KInts.HC`.
`Compiler/AsmInit.UCPP` exposes the I/O APIC memory window and register
indices from `Kernel/KernelA.HH`. The original
`Demo/Lectures/PCIInterrupts.HC` uses the selectors to route the first
four pins to its HolyC interrupt handlers and masks them again on return.

`MPInt`, `MPIntAll`, `MPNMInt`, and `MPHalt` follow `Kernel/MultiProc.HC`.
The multicore test runs Terry A. Davis's unchanged
`Demo/MultiCore/Interrupts.HC` and reads the note after each handler.
The broadcast probe counts delivery on every other core and checks that
the sender keeps its interrupt-enable flag.
`CGDTEntry` and `CGDT` in `Kernel/KernelA.UHPP` expose the same descriptor
offsets and array sizes as `Kernel/KernelA.HH`. HolyC's `sys_gdt` names the
table in `Kernel/KStart16.asm`, and `TSSBusy` updates its descriptor the
same way as `Kernel/MultiProc.HC`. The original `Demo/Lectures/Ring3.HC`
uses those interfaces to enter ring 3 and return through the fault handler.

`Spawn` and the task exit path in `Kernel/KTask.UCPP` follow
`Kernel/KTask.HC`. A new task starts with its HolyC data argument above
its return address to `Exit`. Both a return and an explicit call enter
`ExitHC` in `Kernel/KTask.asm`. The saved stack pointer and base
pointer both point to the frame that `Exit` left for the task-end
callback. When another task kills a sleeping child, the callback
instead sees the interrupted `SleepUntil` and `Sleep` frames.
`TaskExitProbe.HC` checks the callback after a return, an explicit
exit and a kill. Outside the debugger, `TaskExit` in
`Kernel/Sched.asm` clears single-user mode only on the boot CPU.
`_TASK_END_NOW` sets the FS base to the task returned by `TaskEnd`
before dispatch, as in `Kernel/Sched.HC`.

The window manager and the secondary CPUs' Seth tasks call
`TaskKillDying` to check their respective queues. After the delay,
`HeapCtrlDel` in `Kernel/Mem/HeapCtrl.UCPP` returns the task's pages.
The HolyC `TaskKillDying` entry restores the caller's
interrupt state after reaping. As in `Kernel/KTask.HC`, both insertion and
reaping acquire bit 1 (`CPUf_DYING_TASK_QUE`) of `CCPU.cpu_flags`. The
multicore probe holds this bit on a secondary CPU while its task exits;
the task becomes invalid but joins the dying queue only after release.
`Suspend` also restores the caller's interrupt state after changing the
task flag. The original `Adam/WinMgr.HC` calls `TaskKillDying` in
server mode. `Kernel/KMain.UCPP` takes the first `TimeCal` sample when
interrupts start, then records `cnts.time_stamp_freq_initial` after
loading the compiler, following `Kernel/KMain.HC`. The window manager
resamples before each refresh using the PIT or HPET calibration in
`Kernel/KMisc.UCPP`, following `Adam/WinMgr.HC::WinMgrSleep`.

`Kernel/MultiProc.UCPP::Core0Init` allocates the full `cpu_structs`
table from Adam's code heap, following `Kernel/MultiProc.HC`. The
32-bit startup code needs the table below 4 GiB. Adam and GS switch
from the temporary boot record to slot zero before interrupt setup,
even on a single CPU. `CPUStructInit` clears its record, initializes
the dying queue and sets the initial idle factor. The call from
`Kernel/KStart64.asm` runs before Adam has a heap. Once
`RLF_16MEG_ADAM_HEAP_CTRL` is set, the same entry spawns the idle task
and calls `TSSNew` before assigning the Seth pointer. This puts Core 0's
idle task in place before timer and drive setup. It starts with
`/Home` from `Kernel/KTask.HC::TaskInit`. After the drives mount,
`Kernel/KMain.HC::KMain` assigns the configured home drive and leaves
the idle directory alone. Tasks created after the mount get both the
configured drive and directory.

`TSSNew` allocates the task state segment and all three interrupt stacks
from the calling task's data heap. It fills the I/O bitmap with ones,
sets each stack top before requesting the next stack and writes the two
descriptors to `SYS_GDT` only after the third allocation succeeds.
As in `Kernel/MultiProc.HC`, HolyC calls go through `CAlloc`, `MAlloc`
and `Spawn`. On `OutMem`, the caller can inspect the completed stacks
and the idle task. The Seth pointer stays clear. Native boot code frees
partial stacks and the idle task if it cannot bring a processor online.

`Kernel/MultiProc.asm` follows `COREAP_16BIT_INIT` and `AP_32BIT_INIT`
in `Kernel/MultiProc.HC`. Core 0 copies the real-mode entry to
`0x97000`, copies the ten bytes of `SYS_GDT_PTR` into `CAP16BitInit`,
and sends INIT and two SIPIs when CPUID reports a local APIC.
The 16-bit code keeps the operand-size prefix on `MOV DS,AX` and the
32-bit address and operand sizes on `LGDT`. The last byte of the far
jump is at `0x97030`. Its destination is the linked `AP_32BIT_INIT`
in each kernel.
Secondary CPUs reserve a slot in the startup count before moving to
their own `CCPU.start_stk` and entering long mode. Core 0 clears these
slots before the startup interrupts. `CPUStructFill` then initializes
the records without clearing a stack already in use. Core 0 closes
admission before allocating the tasks. If an allocation fails, it sets
`mp_start_limit` to the first unassigned slot so those CPUs can halt.

Each AP waits for its own `CCPU.seth_task`. Core 0 stores that pointer
last, after initializing the idle task and TSS. The AP writes its CPU
pointer to Seth's `CTask.gs`, sets the FS base and jumps to
`_TASK_CONTEXT_RESTORE`, which reads the task pointer from FS.
The idle task keeps the Core 0 owner pointer as in the reference.
The hardware GS base still points to the local CPU.
The HolyC exports bracket the same real-mode bytes copied by Core 0.
`Adam/ADefine.HC` uses them to compute `DD_MP_VECT_END`.

`Kernel/KStart64.asm` brackets the high-copy RAM reboot transition with
`SYS_RAM_REBOOT` and `SYS_RAM_REBOOT_END`, as in `Kernel/KStart64.HC`.
The trampoline takes its 32-bit entry address from the replacement
kernel. A native record following `CKernel` carries that address, BIOS
font and E820 count, and the original optical boot block and timestamp.
The record lets the kernel reuse the configured DVD probe while
reporting boot source `BOOT_SRC_RAM` and block zero. See [RAM boot](HDBoot.md#ram-boot).

An original TempleOS kernel carries its startup symbols in the TOSB
patch table. `Adam/Opt/Boot/BootRAM.UCPP` reads the target's
`CORE0_32BIT_INIT`, `SYS_RAM_REBOOT`, and `SYS_RAM_REBOOT_END` with the
same record reader as `Kernel/KLoad.UCPP`. It relocates the jump in the
high-memory copy of the target's trampoline. The target's own
`CORE0_32BIT_INIT` then applies the image's absolute relocations in
low memory, following `Kernel/KStart32.HC`.

Core 0 forwards PIT ticks via the local APIC. Secondary CPUs update
their own counters and wake their own runnable queues without
advancing the global jiffy twice. The PS/2 service stays on Core 0.
On a live restart, `Core0StartMP` calls `MPHalt` and deletes the waiting
and completed jobs on each old Seth task. As in `Kernel/MultiProc.HC`,
it leaves the old task allocations in place. It clears the secondary
slots before sending INIT. As in `Kernel/MultiProc.HC`, Core 0 waits
for every initialized Seth task to set `TASKf_AWAITING_MSG` before
publishing `mp_cnt`. The startup path covers the
reference's xAPIC mapping. The [multicore checks](Boot.md) reach
CPU 0's debugger after a divide error or panic on CPU 1. They do
not exercise x2APIC machines or recovery from a halted processor.

`Kernel/KMisc.UCPP` follows `Kernel/KMisc.HC::SysTimerRead` and
`IntCore0TimerHndlr`. On multiple CPUs, both use `SEMA_SYS_TIMER`
to serialize the PIT latch, byte reads, and global timer update.
The interrupt handler releases the semaphore before forwarding the
tick. As in `Kernel/KMisc.HC`, the loop reads `mp_cnt` again for
each CPU. A panic on a secondary CPU can reduce the count to one
while CPU 0 is still sending interrupts. The loop uses the same
count check for the send so that a second check cannot throw
`MultCore` on the interrupted task. Explicit `MPInt` calls keep
the range check in `Kernel/MultiProc.HC`.

The HolyC `SysTimerRead` entry restores the caller's interrupt
flag. `PITTimerProbe.HC` checks the flag and holds the semaphore
from another CPU to exercise both paths.

`Kernel/KMisc.UCPP::TimeCal` reports a zero timer interval through
`AdamErr`, as in Terry A. Davis's `Kernel/KMisc.HC`. It leaves the
calibration flag and kHz estimate alone and starts a new interval.
`Busy` uses the signed low 64 bits of the frequency product before
division and compares the counter with a signed deadline.
`Linux/Fixtures/JobClockProbe.HC` runs on Adam with one CPU and interrupts
disabled while it substitutes a fixed counter for the HPET. It checks
the error text, the next successful sample and a wrapped delay, then
restores the hardware mapping and starts a fresh measurement.

HolyC timing expressions use the definitions of `SYS_TIMER_FREQ`,
`SYS_TIMER0_PERIOD`, `HPET_GCAP_ID`, `HPET_GEN_CONF` and `HPET_MAIN_CNT`
from `Kernel/KernelA.HH`. `ATACommandProbe.HC` checks the period,
frequency and register addresses before testing command deadlines.

`Kernel/KMisc.UCPP` exposes `PortNop`, `BCnt`, `HPET`, `SysDbg`, and
`IsSysDbg` from Terry A. Davis's `Kernel/KMisc.HC`. The ATA command
delay and the busy-wait fallback share the PIC mask read used by
`PortNop`. `BCnt` uses the live `set_bits_table` for all eight bytes.
`Kernel/KMisc.HC::HPET` reads the mapped main counter as one I64.
A virtual device can split that load across a low-word rollover, pairing
the previous low word with the next high word. At 100 MHz the resulting
time can jump roughly 43 seconds ahead and expire a pending ATA command.
`Kernel/KMisc.UHPP` reads the high word on either side of the low word and
repeats the sample if the high word changes. The guest still returns the
full counter in ticks. `SysDbg` changes bit zero of
`SEMA_DEBUG` and returns its previous value. `DbgMode` uses its own
semaphore. `KernelMiscProbe.HC` checks these calls from HolyC source
and from a compiled module.

`Compiler/OptPass012.HC` folds a constant field offset and a dereference
after `Fs` or `Gs` into `IC_MOV_FS` or `IC_MOV_GS`. The indexed compiler
recognizes the load in `OptSegmentLoad` and retains the address tree for
stores. As in `Compiler/OptPass789A.HC`, the emitter clears EAX before
the segment read. The following MOV preserves the zero flag and leaves
carry clear. A plain `Fs` or `Gs` reads the self pointer at offset zero.
`SegmentStoreProbe.HC` checks the flags, task signature, CPU number and
chained field stores in JIT and loaded code.

## Task jobs and messages

`Kernel/Job.UCPP` follows `Kernel/Job.HC` for source execution requests,
text input, messages, and completion queues. `SrvTaskCont` in
`Kernel/KTask.UCPP` puts a servant to sleep on an empty queue.
`Kernel/SerialDev/Message.UCPP` follows `ScanMsg`, `GetMsg`, `FlushMsgs`,
and `InputFilterTask` in `Kernel/SerialDev/Message.HC`. The compiler
inlines `GetRFlags` and exposes the queue fields and message constants
used by these APIs.

`TaskWait` and `JobResGet` follow `JobResScan` in `Kernel/Job.UCPP`,
as in `Kernel/Job.HC`. The build keeps frame pointers in this file
so the scheduler saves a valid `RBP` when either wait yields.
`TaskCaller` and `CallerRep` can use that frame to follow the call
back to the waiting HolyC program.

`ScanMsg` and `InputFilterTask` use the dispatch loop in `JobsHndlr`.
When a command heads the owner's queue, `JobInput` releases the lock
and calls `JobsHndlr` through the caller's HolyC frame. It then checks
the head again. On multiple CPUs it holds the lock while checking and
removing an input job. On one CPU with interrupts off it can remove a
matching job directly from an unlocked queue. `ScanMsgHC` also handles
an empty queue on one CPU after the window manager starts. It checks
the head again with interrupts off, clears both output slots if present
and restores the flags. A popup with a parent queue always goes through
`ScanMsgGuestCpp`.
`Linux/Fixtures/JobInputProbe.HC` queues commands between key press and
release and checks when each result becomes available.

`Kernel/MultiProc.UCPP::JobQue` follows `Kernel/MultiProc.HC::JobQue`.
It wakes Seth only when the queue is empty and Seth is awaiting a message.
Seth clears its own idle bit after yielding. Both `JobQue` and `SpawnQue`
yield on a busy queue lock and restore the caller's interrupt state.
The server on each secondary CPU and the window manager on CPU zero
call `TaskKillDying` through its HolyC entry. When it reclaims a task,
`TaskDel` can follow the caller chain back to the server or window manager.
For `JOBT_SPAWN_TASK`, `JobRunOne` unlinks the job, marks it dispatched
and releases the lock before calling `Spawn`. An allocation exception
leaves the job out of both queues. `ServantJobProbe.HC` checks this on
a private queue. `SpawnDispatchProbe.HC` checks all three secondary
processors with an absent, short or padded name. A job can supply all
32 bytes, even after the first zero. For shorter allocations the native
dispatcher pads the rest with zeros to avoid reading past the allocation.

`Kernel/Job.UCPP::JobRunOne` follows `Kernel/Job.HC`. Its caller locks the
queue. If no job can run, Seth marks itself as waiting before it releases
that lock. A job with a master posts its result to the master's done queue.
For a job without a master, Seth yields while waiting for its own queue lock.
`Linux/Fixtures/JobResultProbe.HC` holds that lock on CPU 0 and checks that
another task on CPU 1 can see the return value before Seth marks the job done.

HolyC can take the addresses of `JobQueDel`, `JobCtrlInit` and `JobRunOne`
from the kernel export table. The entries in `Kernel/Job.asm` remove one,
one and two stack arguments respectively. As in Terry A. Davis's
`Kernel/Job.HC`, `JobRunOne` saves the incoming flags itself. It releases
the queue lock before a callback and runs the callback with the flags
supplied by the caller. A message at the head stays queued and leaves the
lock with the caller. Seth disables interrupts before marking itself as
waiting in `Kernel/MultiProc.UCPP`.

In Terry A. Davis's `Kernel/Job.HC`, a throw that reaches `JobRunOne`
skips the assignment to `CJob.res`. For a text job, `ExePutS` in
`Compiler/CMain.HC` catches `Compiler` and `Break` first and returns zero.
`Linux/Fixtures/JobOutcomeProbe.HC` seeds the result before dispatch and
checks what `JobResScan` receives on both the private and master queues.

`JobRunOne` and `InputFilterTask` share the exception handling in
`Kernel/KernelA.inc`. A callback sees `JobRunOne` and `JobsHndlr` in
`Caller`. Compiled text also sees the temporary statement, `ExeCmdLine`,
`ExePutS` and `ExePrint`. A call from `ScanMsg` keeps that frame above
`JobsHndlr`. The input filter discards the result. Only `JobRunOne`
writes it back to the job, and only when the call returns.

`Kernel/SerialDev/Message.UCPP` follows `Kernel/SerialDev/Message.HC` when
`ScanMsg` runs out of messages in a popup. It clears both output arguments
and restores the caller's flags before scanning the parent queue.
`Linux/Fixtures/PopupScanProbe.HC` reads the arguments from a parent job
before the next key arrives. It checks an empty popup queue and one with
a key release outside the requested mask.

`Compiler/KernelRecords.UCPP::CmpJobData` follows `Kernel/KernelA.HH` when
it registers `CJob.addr` between `msg_code` and `fun_arg`. The member at
offset `0x30` takes one `U8 *` argument and returns an `I64`.

`Compiler/RuntimeJobs.inc` uses the declarations in `Kernel/KernelC.HH`.
Both `SrvCmdLine` and `UserCmdLine` have zero arguments in the guest hash
table. The entry points in `Kernel/KTask.asm` still accept the dummy task
argument from `Spawn`, as the implementations in `Kernel/KTask.HC` do.
`Kernel/Job.asm` and `Kernel/SerialDev/Message.asm` adapt the HolyC job
and input calls to the corresponding C++ routines.

`JobPost` clears the receiving task's idle and awaiting-message flags
with one atomic update while holding the queue lock. It uses the prior
awaiting-message bit to decide whether to wake a remote CPU and still
clears the waiting flag along the popup chain.
With an explicit CPU, `Spawn` posts a spawn request and waits for the
new task. A negative CPU selector creates the task directly on the calling
CPU. Each runnable queue is local to its CPU. A shared lock protects
insertion and removal in the child list when the parent and child run on
different CPUs. The child inherits `CTask.gs` from its parent, as in
`Kernel/KTask.HC::Spawn`. The hardware GS base identifies the CPU running
the child.
The window manager starts on Adam's current CPU before Adam enters server
mode, following `StartOS.HC`.
An explicit CPU number always goes through `Kernel/MultiProc.HC::SpawnQue`,
even when Adam names its own CPU during startup. Adam then waits for a
task to service the queue. Use a negative selector to create a worker
directly at this point in startup.

`SpawnLocalQueue.HC` starts a helper with `-1` and asks Adam to spawn a
second task on CPU 0. The helper checks the waiting request and Adam's
idle flag before it calls `JobRunOne`. It leaves the pending window
messages in order. Adam checks the returned stack and the done queue.
The startup test also runs this fixture as `StartOS.HC` on the
distribution kernel with just the original headers loaded.
After that check, the boot test harness dispatches Adam's own spawn
requests for programs such as the original ODE worker loop. The
distribution kernel leaves dispatch to the guest.

The HolyC entry points check the target CPU before allocating a queued
job. An invalid target raises `MultCore`. An empty Adam heap raises
`OutMem`, and a failed name copy leaves the 128-byte job allocated.
Native callers can release the partial request and return null.

`Kernel/KExcept.HC::throw` saves the callers in the task. On an
invalid CPU request, the order is `JobQue`, `SpawnQue`, `Spawn`, then
the HolyC caller. Direct calls to `JobQue` or `SpawnQue` start with
shorter chains. `ExceptionCallers` skips the return from the C++ body
to its adapter for a native exception. It keeps the return addresses of
nested HolyC calls. In the editor the first address opens the throw in
`MultiProc.UCPP`. The next two open the calls in the `SpawnQue` and
`Spawn` adapters. The public `Caller` entry walks the physical stack.

`HC_TASK_ARGS` passes the HolyC flag after the original seven or eight
arguments, followed by the frame pointer and the address used for
nested calls. In `JobQue` the alignment word follows all three.
`Kernel.ld` gives each C++ body an end address so `FunSegFind`
and `%p` can identify it before the source maps load. `JobQue` keeps the
return from `MultCore` separate from `OutMem`. Sharing that instruction
put the first address on the allocation failure or in an inline header.

In [Kernel/KTask.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Kernel/KTask.HC#L302-L369),
`ExeCmdLine` calls `LexStmt2Bin` and then `Call(machine_code)`. The native
loop passes its HolyC frame to both assembly calls. The latter uses
`_CALL` so the debugger can read the code address and the enclosing
`CCmpCtrl` directly from the stack. `Kernel/FunSeg.UCPP` identifies both
return addresses and the C++ body as `ExeCmdLine`.

`HOLYC_COMMAND` gives each command and parser a `CExeFrame` with the
saved frame pointer and a call site inside the invoking routine. The
callee takes the compiler control first and pops its own arguments.
The formatting and file entries in `Compiler/CMain.asm` keep their own
arguments live across nested calls, including the variable arguments for
`RunFile`. [CommandFrames.HC](../Linux/Fixtures/CommandFrames.HC)
compares raw stack slots, `Caller` and the eight exception addresses for
text, files, formatted input, documents and `StreamExePrint`.

In [Compiler/Lex.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/Lex.HC#L1031-L1035),
`#exe` calls `PrsStreamBlk` while the lexer is still reading a token.
After a semicolon, that lexer belongs to `PrsStmt`. Inside a loop the
stack also holds the break label, the enclosing statement and the loop
parser. [StreamCallers.HC](../Linux/Fixtures/StreamCallers.HC) reads the
saved frames in 22 cases. It checks compiler pointers, statement flags,
try depth and break labels, then throws and compares the eight exception
locations with the live callers. A direct call to `Lex` can use a
compiler outside the task queue.

In [PrsVar.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/PrsVar.HC#L88-L114),
the compiler calls the initializer before storing a scalar. Inside
an array or a class each pending dimension or member has its own
frame. A [default argument](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/PrsVar.HC#L632-L653)
returns directly to `PrsVarLst`. The three
[expression evaluators](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/PrsExp.HC#L1140-L1180)
also call the generated code before converting its result.

`HOLYC_COMMAND` keeps the arguments on the HolyC stack while passing
the saved frame separately to C++. The seventh and later C++ arguments
precede the two words of `CExeFrame` on the native stack. Each evaluator
calls the kernel's [`_CALL`](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Kernel/KUtils.HC#L144-L154)
from its own assembly range. The generated code can read its address
in the first argument slot and follow the frame links to the declaration.
The exception handler between `PrsExpression` and `PrsExpression2`
keeps that same chain when a nested `#exe` runs.

[InitCallers.HC](../Linux/Fixtures/InitCallers.HC) covers global and
static data, nested arrays, classes, unions, function pointers, default
arguments, directives, switch bounds and nested expressions. It checks
38 paths and the return values and compiler context of direct calls.
Both `make test-doc-tree` and `make run-vmware-doc` require
`Initializer callers 7FFFFFFFFF DONE`.

`AssemblerCallerProbe.HC` checks the fourth caller in an unused external
warning while the guest processes a command.

`SpawnCallers.HC` checks the three chains on the startup DVD before the
maps load. The VMware comparison loads the kernel map as in `MakeHome.HC`
and checks the source files and line links on both systems.
`make test-native-source-map` opens each recorded address with `Ed` and
checks the exception site, the call to `JobQue` and the call to `SpawnQue`.

`Kernel/KTask.UCPP::Spawn` follows `Kernel/KTask.HC` for direct HolyC
calls. It copies all 32 bytes of a supplied name into `task_name`.
The window title ends at the first zero or the end of the field.
Native C++ callers pass ordinary strings, so the native path stops
reading at the terminator. `SpawnHeapProbe.HC` checks the allocation
order, the two name fields and a successful job after recovery.

The HolyC `SpawnQue` entry follows `Kernel/MultiProc.HC::SpawnQue`.
It posts a request to Seth, waits for completion and unlinks that request
directly from the done queue. The native adapter masks an explicit
`JOBf_FREE_ON_COMPLETE` bit so Seth cannot free the request before
`SpawnQue` reads the task pointer. A request without a name gets
`"Unnamed"` from `Kernel/Job.HC::JobRunOne`.

`lock` in `Compiler/PrsStmtNative.UCPP` scopes to the next statement or
block, following `PrsStmt.HC` and `PrsLib.HC`. The backend puts LOCK on
the memory update. As in `BackB.HC::ICPostIncDec` and `ICPreIncDec`,
a used postfix expression loads before the update and a used prefix
expression loads afterward. A second CPU can intervene between the load
and the update. Only the update is atomic.

`BackA.UCPP::ICAddSubEctEqu` emits direct locked immediate operations and
discarded qword updates from registers. For a single-bit mask, the
discarded forms can use BTS, BTR or BTC. An omitted zero update emits
no prefix. Other integer add and subtract paths still use XADD, and
general bitwise assignments use a CMPXCHG loop. Those fallback sequences
can leave different flags and scratch registers from `BackA.HC`.

When a popup finds a command at the head of its parent's queue,
`Kernel/SerialDev/Message.HC::ScanMsg` retries until the owner removes it.
The native loop releases the lock and restores the saved flags between
attempts. It stops if the owner dies. The owner must be able to run for
the queue to advance. [TaskKeyQueueProbe.HC](../Linux/Fixtures/TaskKeyQueueProbe.HC)
checks this on four CPUs. A second CPU dispatches the call and returns 42
while the popup waits for the following key.

The reference tests `tmpc->aux2` after `JobDel`. The translation saves
that value first so it can check `SCF_KEY_DESC` without reading a freed
record. The heap logger sees `JobDel` under `ScanMsg` for discarded and
accepted messages. It can also see the second `ScanMsg` during a parent
lookup and the intervening `GetMsg`, `ScanKey` and `GetKey` calls.

`Kernel/Job.UCPP::TaskExeCpp` follows `Kernel/Job.HC::TaskExe` for
posting source to a servant and resuming the master on completion. The
native queue suspends the master before releasing the servant's lock so
a completion on another CPU can always wake it. With `JOBf_WAKE_MASTER`
and a null master, `Suspend(NULL)` suspends the caller. The job still
has a null master, so another task must resume the caller. The multicore
probe checks both this case and synchronous returns from each secondary
Seth task.

## PCI BIOS

`Kernel/PCIBIOS.UCPP` implements the seven configuration-space routines
from `Kernel/PCIBIOS.HC`. They save the caller's interrupt state and
yield while another task owns `SEMA_FAR_CALL32`. The register block and
the 32-bit BIOS transition remain in `Kernel/PCIBIOS.asm`. The HolyC
entries there pop four arguments for reads, five for writes and two for
class lookup. The read adapters widen the unsigned return value to RAX.
The compiler binds the register variables from `Kernel/KernelC.HH` to
their assembly labels, including in compiled modules.

## PS/2 keyboard

`Kernel/SerialDev/Keyboard.UCPP` follows `Kernel/SerialDev/Keyboard.HC`
for controller setup, the translated scan tables, and the
`KbdPktRead`, `KbdHndlr`, and `KbdMsgsQue` stages. `IRQKbd` in
`Kernel/KInts.asm` acknowledges IRQ1 and buffers bytes. Queue delivery
runs from the scheduler and message scanner until the window manager
takes over. The HolyC `KbdMsgsQue` entry returns the last key message
code, or `MSG_NULL` when no scan code was delivered. `KbdMsInit` allocates
the five input FIFOs from the task heap. See [PS/2 initialization](PS2.md)
for repeated HolyC calls and the mouse installer’s calling convention.

The `KbdMsHndlr` entry in `Kernel/SerialDev/Mouse.UCPP` processes buffered
keyboard and mouse data before the original window manager sleeps. Legacy
polling gives the mouse first access until IRQ12 works, then polls the
keyboard if requested. AHCI and EFI use the controller's auxiliary bit.
On systems without HPET, the reset drain uses a bounded count of port reads.

`Kernel/Display.UCPP` exposes the rectangle update and inclusive pixel
test used by `Adam/WinMgr.HC`. `WinInside` uses the current task when
omitted, respects its visibility, and omits the margin for borderless
windows. The window manager uses the live pixel bounds for pointer
routing, including changes from task-derived control callbacks.

`Kernel/KDataTypes.UCPP` and the shared ring operations in
`Kernel/KernelB.UHPP` implement both FIFO types from `Kernel/KDataTypes.HC`.
`Kernel/KernelA.UHPP` checks both 32-byte layouts against `KernelA.HH`.
The compiler registers the classes, their typed buffer and index fields,
and the declarations from `KernelC.HH`; the HolyC stack adapters in
`Kernel/KUtils.asm` are published by `Kernel/KLoad.UCPP`.
The keyboard and mouse records expose their FIFO pointers with those types.

`KbdMsEvtTime` in `Keyboard.UCPP` returns the mouse timestamp when it
exceeds the raw keyboard timestamp. Otherwise it returns
`kbd.new_key_timestamp`, including when the two raw timestamps are equal.
The AutoComplete timer uses this function, as in
`Adam/AutoComplete/ACTask.HC`.

`Kernel/SerialDev/Message.UCPP` carries the reference `ScanChar`,
`ScanKey`, `GetKey`, and `GetChar` paths. `ScanKey` and `GetKey` echo a
key with its scan code through `PutKey`. `GetChar` skips zero characters,
then prints the character between the DolDoc `$PT$` and `$FG$` commands.
Keyboard devices with a `put_s` handler receive the whole string.
`Linux/Fixtures/CharEchoProbe.HC` exercises both callbacks, the default
echo setting and silent input in `make test-task-output`.
`Char2KeyName` and `ScanCode2KeyName` live in `Kernel/SerialDev/Keyboard.UCPP`.
`Kernel/KeyDev.UCPP::KeyDevInit` registers the Ctrl+Alt callbacks.

[`GetStr`](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Kernel/SerialDev/Message.HC#L193-L207)
calls the current `fp_getstr2` with the flags in its first argument.
Only the variadic call to `Print` leaves its arguments on the stack.
The input callback can change RBX. `Kernel/SerialDev/Message.HC::GetS`
uses `StrCpy` when the reply fits and copies the prefix otherwise.
The C++ loop copies forward and counts the bytes in one pass. It leaves
room for the terminator and saves the length before freeing the reply.
The free hook in [PromptInput.HC](../Linux/Fixtures/PromptInput.HC)
sees `abc` and clears the buffer. Both the exact and truncated cases
return three. The unbuffered path echoes accepted characters, Backspace
and Enter through `PutChars`.

## PS/2 mouse

`Kernel/SerialDev/Mouse.UCPP` follows `Kernel/SerialDev/Mouse.HC` for
auxiliary port commands, packet assembly, wheel negotiation, position
scaling, and grid snapping. `IRQMsHard` acknowledges the cascaded PIC
interrupt and calls `MsHardPktRead` on the legacy path. As in
`Mouse.HC::MsHardRst`, the legacy installer still enables IRQ12 if a
mouse command goes unanswered.
The HolyC `MsUpdate` entry clamps the scaled pointer against both the pixel
and text extents. `CMsHardStateGlbls.bttns` exposes the original five
button slots to HolyC callers, and `ms_last` exposes the previous mouse
state used by `Adam/WinMgr.HC::WinQueIPMsgs`.

The arithmetic in `Kernel/SerialDev/Mouse.asm` follows the x87 stores
in the V5.03 kernel. In `Mouse.HC::MsUpdate`, the integer coordinate
enters the multiply with all 64 bits. The product rounds to F64 before
`ToI64`. In `MsSet`, the difference rounds to F64 before division and
`FISTTP` truncates the quotient directly. The integer differences and
offset corrections wrap at 64 bits.

`MsHardSet` and `MsHardSetPost` round between the two divisions or
multiplications. Grid snapping calls for a floating-point `Trunc`, as
in `Kernel/KMathA.HC::_TRUNC`. The quotient can exceed the I64 range
even when the final coordinate is small. `MsSnapPos` uses the floating
grid offset. `MsHardEdge` uses the integer mouse offset even when
snapping is off. `MsHardSpeedSet` rounds the square root and the product
with the time stamp frequency before dividing by elapsed ticks.

`MsInit` clears both `ms` and `ms_last` before it sets the scale, timestamp,
visibility and click threshold. `Adam/Win.UCPP::WinInit` initializes `old_ms`
from the initializer in `Adam/Win.HC`. Both thresholds use the product
`350 * 0.001` because `Compiler/Lex.HC` reads the digits of `0.350` as an
integer and multiplies by `Pow10I64(-3)`. The nearest C++ literal differs
by one bit. The last four bytes of `CMsStateGlbls` hold the double-click
and down-sent flags for the left button, then the same pair for the right.

`Kernel/SerialDev/Mouse.asm` adapts HolyC stack arguments to the C++ mouse
functions. As in `Kernel/KernelC.HH`, callers need explicit declarations
for the five exported `MsHard` routines that read a packet, set the position
and update motion. `MsHardHndlr` takes one packet and treats missing bytes
as zero. `MsHardService` shares the drain loop in `Mouse.HC::KbdMsHndlr`
with the startup scheduler. It resets the controller queues if a pending
packet has an unsupported size. The driver uses three or four bytes.

`Adam/WinMgr.asm` supplies the HolyC entries for `Refresh`, `WinQueIPMsgs`
and `WinCalcIdles`. The window manager tests controls before it calls
`WinQueIPMsgs`. A direct caller chooses whether to queue the messages.
`make test-mouse-state` runs `Linux/Fixtures/MouseStateProbe.HC` against
the installed functions. The same probe runs on the stock DVD with
`TestBoot --mouse-state-reference`. It checks the mouse records, packet
and button state, click sequences, queued coordinates and idle sampling.

`Adam/WinMgr.UCPP::WinMgrSleep` queues keyboard and mouse messages
for the focused task, transfers the decoded mouse state through
`WinMsUpdate`, and calls `KbdMsHndlr(FALSE,TRUE)` after drawing, in
the order used by `Adam/WinMgr.HC::WinMgrSleep`. The snapshot and click
deadlines advance on the window manager pass. The bootstrap scheduler
continues to send the initial pointer and keyboard messages before the
window manager starts. The debugger polls the controller directly.
Wheel changes are available through `ms.pos.z`.
`WinInputCycleProbe.HC` checks that a message scan before a refresh
leaves input pending, that a refresh sends a key and the latest mouse
position in order, and that a wheel-only update reaches `ms_last`.

`WinMgrSleep` runs the focused control hit tests even on a pass where
an open grab prevents mouse messages. A HolyC hit callback can change
`sys_focus_task`. `WinQueIPMsgs` reads it again after the callback.
If the callback cleared focus, that pass leaves the saved position and
button state alone.

`Adam/WinMgr.UCPP::WinQueIPMsgs` takes the saved click position before
processing either button, as in `Adam/WinMgr.HC::WinQueIPMsgs`.
When the deadline expires, it chooses the single or double click branch
before queuing the press. It reads the button again after `TaskMsg` returns.
A release during that call can queue both messages in one pass.
`KbdMsgsQue` uses the task it found at entry for the whole scan code queue,
even if an allocation callback moves focus.
`MouseOverlapProbe.HC` checks the delayed right press when a left press
arrives in the same pass, then checks both releases and the delayed left
press.

## PC speaker

The DVD includes Terry A. Davis's original `Demo/Snd/ASCIIOrgan.HC`,
`MorseCode.HC`, and `WaterFowl.HC` byte-for-byte from the pinned checkout.
`make test-keyboard-sound-demos` checks two ASCIIOrgan pitches, MorseCode
decoding of short and long presses, and speaker shutoff. The WaterFowl
test samples window updates while the song plays and checks that a
keypress restores the previous draw callback and song task.

`Kernel/KMisc.UCPP` follows `Kernel/KMisc.HC` for note conversion, PIT
channel 2 programming, mute, beep, and sound event capture.
`F64Log2Bits` in `Kernel/KMathA.asm` uses the x87 instruction sequence
from `_LOG2` in `Kernel/KMathA.HC`. The packed `CAUData`, `CSndData`,
and `CScrnCastGlbls` records in `Kernel/KernelA.UHPP` follow
`Kernel/KernelA.HH`. `Kernel/KMisc.asm` holds the HolyC stack adapters
for the timers, sound and task flags in `Kernel/KMisc.HC`.
`ScrnCast` frees the old pattern before calling `AStrNew`. It sets the
start times and enables recording before calling `Snd`. The queue
allocations pass through `ACAlloc` in the calling HolyC frame. This
also applies to `SndRst`, `Mute` and both `Snd` calls in `Beep`.

`Kernel/KMisc.asm` implements `SleepUntil` from `Kernel/KMisc.HC`.
It sets the idle bit and wake jiffy before yielding, then restores the
previous idle bit. `TimerProfilerProbe.HC` checks that a message posted
during sleep can clear the bit and that the task restores it on wakeup.
It also checks that `Kernel/KDbg.HC::TaskCaller` reads the return address
from the saved stack at the scheduler's `_RET` trampoline.

`SleepUntil` keeps `RBP` as a frame pointer across `_YIELD` and saves the
prior idle bit on the stack. Both the HolyC entry and the SysV adapter
use the same frame. `CallerRep` can then follow a sleeping task's
frames to the HolyC caller, as in the original `Demo/Spy.HC`.

`Adam/Gr/ScrnCast.UCPP` implements the `GR2MV`, `SndShift`, and
`AUWrite` entries from `Adam/Gr/ScrnCast.HC`. The compiler exposes the
packed sound types and the live `scrncast` global. `SndShift` tests the
raw bits of `dt`, so negative zero runs the queue check. The AU writer
includes the queue sentinel and stores a raw CDate followed by one signed
note byte. `ScrnCast.asm` keeps the subtraction and scaling together
on the x87 stack, then rounds the product to F64 before `FISTTP`. The
window manager uses the same conversion for video timestamps. The
result matches the AU bytes written by stock TempleOS at tick
boundaries. `make test-screencast-video` checks the timestamp bytes,
negative zero, and a NaN in the sound queue.

`Adam/WinMgr.HC::WinMgrSleep` saves the first `DCCopy` before it calls
`GRWrite`. A failed write still leaves that baseline in place. On a
change, `DCDiff` calls `DCExt` for the visible rectangle. After the
write, the window manager deletes the rectangle and replaces the old
body with `MAllocIdent`. Stopping clears the pointer and deletes the
context. The copy retains `DCF_ALIAS`, so `DCDel` leaves the final body
on the window manager's heap. Repeated recordings consume memory on
both systems.

The comparison covers `MSize` bytes, including any padding. In
`Kernel/KUtils.asm`, `_MEMCMP` checks aligned spans in 32-byte groups.
It resolves unequal words in byte order, as in `Kernel/KUtils.HC`.
The last word can overlap bytes already matched. For unaligned
ranges the loop scans individual bytes at each page boundary.

`GR2MV` creates its 640 by 480 canvas before scanning `+f+F` in the
calling task's `ST_FILE_UTIL_FLAGS` list. If that allocation raises
`OutMem`, the progress counters still have their original values.
Only a nonempty list needs a movie buffer. After writing the last
file, the command frees that buffer and clears both progress counters
before it calls `DirTreeDel` and `DCDel`.
`Adam/AHash.HC::Who` and `Adam/Opt/Boot/DskISO9660.HC::ISO9660ISO`
start with `+r`. Each scans the supplied flags afterwards, so the caller
can clear a default. An unknown default raises `ScanFlag` even if the
caller passed no flags. `Who` checks the resulting mask and raises
`FUF` for bits outside its three options.

With heap logging on, `GR2MV` calls `DCSave`, deletes the source
context, copies the record into the movie and frees the record. Without
a hook it can reuse a compressor and write directly into the same
buffer. Both paths use the header and palette code in
`Adam/Gr/GrDC.UCPP`. An oversized canvas gets a separate compression
pass so a small enough result can still fit. On a file split,
`Adam/Gr/ScrnCast.HC` replaces the current context with the composite.
The native command also releases the superseded context so a long
recording does not retain a bitmap for every split.

The HolyC capture functions release their temporary buffers before
raising a file error. As in `Adam/Gr/ScrnCast.HC::GR2MV`, an exception
leaves the progress counters at the failed write. **Use `+d` only with
disposable input.** It deletes each GR file as soon as the frame enters
the movie buffer. A subsequent write failure can lose those frames.
`Adam/Opt/Utils/FileBMP.HC::GR2BMPLst` writes the corresponding BMP
files before deleting a source frame. It holds the initial formatted
name until the directory list is released and keeps the current device
context alive through the last write and any source deletion.

The frame clock starts at the first GR header's signed `CDate`. Each
iteration adds `CDATE_FREQ/fps` to that date in floating point, rounds
the sum to `F64` and truncates it toward zero. At a negative date even
half a tick can advance the clock. At noon on December 30, 2026 the
75 fps interval of 662.8 ticks advances the clock by 663. As a guard
against an endless loop, the adapter rejects nonpositive or nonfinite
intervals and stops if the next date cannot advance. It keeps the
current input file in that case, even with `+d`.

`Adam/WinMgr.UCPP` follows `WinMgrSleep` and `WinMgrTask` in
`Adam/WinMgr.HC` for video recording. It keeps an alias of the unzoomed
composite and samples `tS` after drawing. The elapsed time since recording
started dates the first full GR frame and each changed rectangle.
The native snapshot owns its pixels.
A failed GR write leaves the previous frame available so the next saved
frame can still be reconstructed.

Normal startup supplies the three native entries and the `MV_FILE_MAX`
definition. It links their help to Terry A. Davis's original
`ScrnCast.HC`, which the original startup image compiles after
`GrComposites.HC` as directed by `Adam/Gr/MakeGr.HC`. Movie files contain consecutive
compressed GR records. The split threshold reserves the reference's
`GR_FILE_MAX`, including its original compression control record size,
and the first record in a new file is a full composite.

## VGA palette

`Adam/Gr/GrPalette.UCPP` follows `GrPalette.HC` for attribute-controller
identity mapping and DAC reads and writes. Color writes use the upper six
bits of each component. Reads expand those bits to the reference 16-bit
range. `CBGR48` preserves the blue, green, red, and padding words and
crosses the HolyC call boundary in one 64-bit argument slot or return register.

The original `GrPalette.HC` owns the standard, grayscale, and rainbow
arrays and defines `ST_RAINBOW_10` during Adam startup. Adam binds all six
functions to native entries before loading `GrDC.HC`. The private
`GrPaletteIndicesSet` resets the attribute controller's index latch,
writes the 16 identity pairs and finishes with the original dummy write
and status read. It holds `SEMA_VGA` through the last read.
`GrInit2` uses the source-owned standard palette and installs the native
`PaletteSetStd` entry in `fp_set_std_palette`. Native device contexts copy
and compare the same standard palette array when they reset, save, and
load. AOT modules
resolve the three arrays by name through Adam's namespace at load time.
`Kernel/KTask.HC::TaskEnd` calls that hook when the focused task exits.
UnholyOS exposes the same slot and restores the palette after it clears focus.
`TaskEnd` requests a full VGA cache refresh for a task that exits in raw mode,
before dispatching the palette hook.
The palette hook runs while the task is valid and linked, with the task and
job queue locks held. `TaskEnd` invalidates the signature and unlinks the task
before releasing those locks. Native teardown also prevents new children from
attaching once it has checked the child queue. It tracks exiting parents under
the task tree lock and releases that lock before calling the palette hook.

## Graphics device contexts

`Adam/Gr/GrDC.UCPP` carries the reference `CDC` allocation and ownership
rules, fixed-point transforms, depth buffers, lighting, and GR
serialization. Adam loads the original `GrDC.HC` after the palette,
together with the original `Transform.DD` and `GRFiles.DD` help. It binds
the 26 public functions to kernel exports before loading `GrInitB.HC`.
The original declarations supply the argument defaults and source links.
`GrInitBind` binds the standard palette before `GrInit2` creates
the screen contexts. Failed startup restores the previous palette
pointer, palette hook and function addresses. Each new context exposes
the HolyC entries for `DCTransform` and `DCLighting`, including those
created for screen buffers, pen brushes and window drawing callbacks.

`DCNew`, `DCAlias`, `DCCopy`, `DCDepthBufAlloc` and `DCScrnCapture`
raise `OutMem` on allocation failure. As in Terry A. Davis's
`Adam/Gr/GrDC.HC`, a context with no bitmap or depth buffer can still
be copied. `DCCopy(NULL)` returns `NULL`. The matrix constructors in
`GrDC.UCPP` and `GrMath.UCPP` use the same throwing allocator for both
the current task and an explicit destination heap. The window manager
can still retry a dedicated-page alias on the ordinary heap.

`DCMat4x4Set` uses `GrDC.asm` to keep the square root and its multiplication
by 65536 on the x87 stack through truncation. `DCLighting` also takes
the square root directly from the signed integer sum of squares.
It stores the root, scale, normal components and products as binary64
before truncating the products. Rounding the sum before the square
root changed one test normal's y component from 39642 to 39641.
`DCRst` resets the colors and light source but leaves the dither
probability intact. Aliases and copies inherit it.

`DCMono` and `DCColorChg` compare eight pixels per word, including the
padded part of each row. They compare the full signed search value
and store the low byte of the replacement. Replacing a color with itself
still counts each match. An edited stride can leave a partial word, so
both routines finish with individual byte accesses.

`GrMath.UCPP` supplies the matrix copy used by native `DCCopy`.
`CDC` retains its 32-byte on-disk header and the optional palette that
precedes the pixel body. `DCSave` and `DCLoad` write the byte count after
copying the header and pixels. A caller can therefore use the timestamp
field in the input as the size output. An exception leaves the count
untouched.

As in Terry A. Davis's `Adam/Gr/GrDC.HC` and `Kernel/Compress.HC`,
`DCLoad` expands the pixels before allocating the identity matrix.
The context, pixels and matrix use the destination heap. The LZW
dictionary uses the caller's heap. A failed allocation raises `OutMem`.
An unknown compression type or an expanded size above mapped memory
raises `Compress`. The native `GRRead` asks `FileRead` for the byte count
to check the header, palette and stored body before calling `DCLoad`.
The decoder rejects an expanded size that disagrees with the bitmap
dimensions. `GRRead` releases the data before the name. `GRWrite`
releases them in the opposite order.

The HolyC `DCSave` entry calls `CompressBuf` and frees the archive after
copying its bytes. Kernel callers can copy directly from the encoder
buffer. Aligned, disjoint pixel data uses the same word copy as
`BlkCopy`. Unaligned records keep the byte copy.

[DCStorageProbe.HC](../Linux/Fixtures/DCStorageProbe.HC) printed
`DC storage 1FFF DONE` on the TempleOS V5.03 DVD and UnholyOS. It tests
seven allocation failures, two invalid compression headers and four
size outputs that overlap the raw or compressed input.

[DCFrames.HC](../Linux/Fixtures/DCFrames.HC) records the allocations and
releases made by the HolyC entries in `Adam/Gr/GrDC.HC`. The matrix
allocation hook in `DCAlias` can already see the copied header, the new
owner and the original matrix pointer. The same fixture checks all
four allocations in `DCCopy` and verifies that the new matrix, pixels
and depth buffer are independent. The three matrix constructors call
`MAlloc` with the supplied owner before passing the new matrix to
their respective `Equ` routines. `DCNew` stores the low 32 bits
of each dimension in the context. Native startup code keeps its own
allocation checks so it can unwind before the first exception handler.

`DCAlias` copies the depth pointer along with the pixel pointer. `DCDel`
keeps the aliased pixel body and releases the depth pointer when present.
`DCDepthBufAlloc` releases the old allocation before requesting its replacement,
as in `GrDC.HC`. The native boot probe checks that a small, same-sized
replacement reuses its address and resets every depth value, including padding.
`DCFill` writes the low color byte across the full physical stride,
including padding. `DCClear` uses the same path with black.
`DCDepthBufRst` fills that many 32-bit depth values with `I32_MAX`.
The two adapters in `Adam/Gr/GrDC.asm` pass the pixel count unchanged to
`_MEMSET` and `_MEMSET_U32` in `Kernel/KUtils.asm`, matching the calls in
`Adam/Gr/GrDC.HC`. The HolyC entries pop the three arguments. The color
path uses byte stores. The depth path issues ordered 32-bit stores in
16-word blocks and uses `REP STOSD` for the remainder. It preserves the
advanced-pointer result, other flags, and callee stack cleanup of
`Kernel/KUtils.HC`.
The block loop advances `RDI` and `RCX` at the end of each block. A fault
within a block resumes at the individual store, with those registers
still showing the block's starting address and remaining full-block words.

`make test-dc-native` runs `Linux/Fixtures/DCFillProbe.HC` after the
device context and capture checks. It compares every byte of 528
color and depth buffers, including the guards around each fill. The
fixture uses strides from zero through 65, one or three rows and four
starting offsets. It also checks the missing depth buffer case and
the returned pointers. Run `TestBoot --dc-native-reference` on the
stock DVD to capture the same buffers.

`DCExt` and `DCDiff` in `GrBitMap.UCPP` follow the reference's inclusive
rectangle, clipping, and difference bounds. The vertical difference
scan advances by the logical width even when the bitmap is padded, as
in `GrBitMap.HC`. It skips matching groups of 32 pixels. The horizontal
scan visits rows in memory order and checks pixels outside the bounds
found so far in eight-byte words, starting at each side. It uses the
physical stride and retains the reference's last-column result when
only padding triggered the vertical scan.
`DC2Sprite` in `SpriteNew.UCPP` writes the packed
bitmap element and terminator, and `DocGR` in `GrDC.UCPP` inserts that
sprite into a document. Invalid geometry and failed allocations return
without dereferencing a missing buffer.

`GrBitMap.UCPP` follows `GrBitMap.HC::GrBitMap4ToBitMap8` and
`GrBitMap1ToBitMap8`. Bit zero becomes the first pixel. The four-plane
converter takes the plane spacing from the rounded-down pixel count and
compares the full background argument with each color. The monochrome
converter writes `COLOR_MONO` for set bits. It shares the value 255 with
`TRANSPARENT`, so a black background produces all 255 bytes. Both routines
return the end pointer. They expand eight pixels together for separate
buffers and preserve the order of individual bit reads for overlapping
buffers and partial groups.

`DCScrnCapture` in `GrDC.UCPP` copies either the displayed (possibly zoomed) screen or the
unzoomed composite. `GrComposites.UCPP` carries `GRScrnCaptureWrite` and
`GRScrnCaptureRead`, including the current VGA palette on write and the
equivalent raster operation on read. Its HolyC adapter widens the SysV
Boolean return to preserve the reference's full-register TRUE and FALSE.

`GrInit2` allocates the six screen contexts. The persistent `gr.dc`
starts transparent with `DCF_SCRN_BITMAP | DCF_ON_TOP`. The context
holds HolyC ABI addresses for the transform and lighting callbacks.
HolyC can call the two functions by name and assign the typed callbacks
through `CDC.transform` and `CDC.lighting`. The lighting callback
returns the packed `CColorROPU32` value. `Shadow.HC` exercises it through
`GrMesh` using the demo's own lighting function.

## 2D raster drawing

`Adam/Gr/GrBitMap.UCPP`, `GrPrimatives.UCPP`, `GrComposites.UCPP`, and
`GrMath.UCPP` follow the reference for points, clipping, stepped lines,
blits, and filled rectangles. `GrAsm.asm` reads the text-cell window
depth buffer. The bootstrap gives Adam the full screen and initializes
the depth buffer to zero until the window manager owns it.

`Adam/Gr/MakeGr.UCPP` binds four point routines after loading
`GrPrimatives.HC`, before compiling the composite and sprite callers.
The adapters in `GrPrimativesPoints.asm` live in the compiler module
alongside the depth spans to leave space below the relocated DVD loader.
Both groups keep the original HolyC code and line tables. A startup
failure restores the entry points before Adam releases the source table.

For offscreen reads, `GrPeekGuestHC` uses `GrPrimatives.asm::GrPeekHC`.
It checks both coordinates, uses the bitmap stride and returns `-1`
outside the logical bounds. The offscreen `GrPlot`, `GrPlot3B` and
`GrPlot3` adapters combine clipping with the pixel operations from
`GrBitMap.HC::GrPlot0`. Both 3D calls set `db_z` before clipping.
Only `GrPlot3` considers thickness. For the top task or a DC with
`DCF_ON_TOP`, the NASM adapters translate by the task's pixel origin
and scroll offsets, clip to both rectangles and use screen coordinates
for dither. Other windows use the native HolyC entries and
`GrClipPoint` to test the coverage map as well.
Brushes, probability dither, extent tracking, thick pens, transforms and
reflections use the corresponding C++ point routines. A transform can
change the pen color. `GrPlot3` restores the incoming color after both
passes, while `GrPlot3B` keeps the change. The adapters retain the
compiled entries for missing buffers, missing transform callbacks and
unknown raster operations.
`make test-bitmap-points` exercises the public functions, compares the
padded color and depth rasters with stock TempleOS and checks eight
transformed window draws. The same fixture runs on the original DVD
with `TestBoot --bitmap-points-reference`.

`PointPensProbe.HC` compares the padded color and depth buffers, drawing
state and next random value with the stock DVD. It checks custom brushes,
mirror-only draws, no-draw tracking and pen widths on both sides of the
64-pixel cutoff. The last case points the depth buffer at `dc->bkcolor`.
In `GrBitMap.HC`, `GrPlot0`, `GrRayLen`, `GrHLine` and `GrVLine` save the
background color before writing depth. A collision test reads the pixel
after the store and compares it with that saved color.

`make test-window-points` checks all four point functions against a
checkerboard of covered cells. It repeats the calls with each coverage
bypass and compares the color and depth buffers, return values,
collision counts and final `db_z` with `TestBoot --window-points-reference`.

Adam compiles Terry A. Davis's `Adam/Gr/GrBitMap.HC` with the screen
entries from `GrScrn.asm` already available.
`MakeGr.UCPP` binds all 17 entries before compiling `GrPrimatives.HC`.
The original line tables describe the HolyC bodies. Four adapters retain
the original entries for `GrBlot`, `DCDiff`, `GrHLine` and `GrVLine`.
If startup fails, Adam restores the bindings and clears the saved addresses.

The HolyC `GrBlot` entry draws shifted and overlapping bitmaps in
`Adam/Gr/GrBitMap.UCPP`. It counts collisions eight pixels at a time.
A hit requires a nontransparent source and a destination that differs
from both TRANSPARENT and the background color. As in Terry A. Davis's
`Adam/Gr/GrBitMap.HC::GrBlot`, this count ignores window depth.

Opaque EQU, MONO and XOR blits read each source word before writing the
corresponding destination word. When the source starts one to seven
bytes before the destination, the next read includes part of the word
just written. The inner loop keeps that value and combines it with the
next destination word. The clipping masks come from `gr.to_8_bits`.
MONO also applies `gr.to_8_colors` to each word.

The word operations round byte offsets down to a multiple of eight
relative to each bitmap's body. `GrBlot` applies the source shift before
the row loop. Each row starts at the rounded offsets plus that shift on
the source side. A custom edge mask can expose bytes next to the view.
The caller must supply that backing storage. The native edge load skips
masked bytes when a word crosses the end of the view.

`GrRect` rounds the destination offset on every row. This also affects
horizontal and vertical lines drawn as rectangles. `GrPutChar` rounds
the first row of each character cell and then advances by the stride.
These rules give different results when the stride is odd.

`DCDiff` compares rows of the update's logical width. Its reverse scan
starts at the end of each physical allocation. The column scans use
each bitmap's own stride. The native entry accepts a narrower base if
its storage covers both scans, including bytes in row padding. The
adapter keeps the HolyC entry for dimensions that would take a scan
beyond the base.

[BlotPacked.HC](../Linux/Fixtures/BlotPacked.HC) checks all eight offsets
for both bodies, eight pitches for each bitmap, custom masks, overlap
and window coverage. It also compares 805 bitmap pairs, changing one
byte at a time in the update and the base. Run `make test-doc-callbacks`
or `make run-vmware-doc`.

`make test-boot-graphics` runs `BlotWordProbe.HC` and `BlotOrderProbe.HC`.
The probes check clipped offsets, both edge masks, overlap in each
direction, collision counts, window coverage, the random seed after
probability dithering and differences between unequal bitmaps.
`StoreOrderProbe.HC` checks the pointer updates used by the word blitter.
Following `Compiler/BackB.HC::ICAssignPostIncDec`, a store through a
postfix pointer evaluates the value, stores it, and then advances the
pointer.

In Terry A. Davis's `Compiler/OptPass4.HC` and `OptPass5.HC`, a pointer
load that folds into the store is read after the right operand runs.
For example, in `*p[1]*=Change(p+1,q)` with `p` in a register, the call
can replace the pointer at `p[1]` before the multiply. In
`(*p)[1]+=Change(p,q)`, the compiler adds the displacement to the
loaded pointer before the call and keeps that address for the store.

`OptStorePointer` in `Compiler/OptPass6.UCPP` recognizes the folded
operands. `ICAssign` in `Compiler/BackCNative.UCPP` reads the pointer
from a register, a frame slot, a fixed global or a register-based
memory operand. The original `Compiler/BackC.HC::ICAssign` also returns
the full source value when the indirect store writes only a byte.
`make test-address-fold` runs `PointerOrderProbe.HC` from source and a
compiled module. It checks the result and both possible destinations
for each used store and counts changes to catch repeated evaluations.

`ICStoreOperand` in `Compiler/BackC.UCPP` implements the two moves in
`Compiler/BackC.HC::ICAssign` and `Compiler/BackB.HC::ICAssignPostIncDec`.
When the result is used, the second move reads the source again. For
example, storing the low byte of 0x123456 over its second byte returns
0x125656 if the source is the same memory word. A function that produces
the pointer runs once. The initial JIT layout allows space for both
reads of a global before the compiler knows the distance to the code.

`Compiler/BackA.UCPP::ICPointerImm` follows `BackA.HC::ICAddSubEctEqu`.
An immediate update through a folded address reads back the destination
at its stored width. For indirect masks, AND writes EAX. OR and XOR on
narrow integers select AL, AX or EAX by mask size. Only EAX clears the
upper 32 bits of a negative value. `IntegerPointerProbe.HC` checks the
results, adjacent bytes and call counts in both modes of `test-address-fold`.

For integer `%=` by a power of two, Terry A. Davis's
`Compiler/OptPass012.HC` replaces the divisor with a mask, even for
signed operands. The indexed emitter in `Compiler/BackA.UCPP` applies
the same rule without changing the literal shared by other expressions.
It updates register variables and folded memory operands directly. A
qword constant outside the signed 32-bit range goes through RAX.

In `n=*p%=64;`, `OptPass6.HC` can forward the destination `n` to the
mask operation along with `ICF_RES_NOT_USED`. For a register pointer
and a small immediate, `BackA.HC::ICAddSubEctEqu` updates the memory
operand and reaches the final `ICMov` without assigning `res_reg`.
The pinned `Compiler/Compiler.BIN` keeps that local in RDI. In
`BackC.HC`, `ICAndEqu` leaves the low set bit index of the inverted
mask there, `ICXorEqu` leaves the low set bit index of the mask,
and `ICOrEqu` leaves the mask itself. For a mask of 63 the result
therefore comes from RSI, register 6. The single-bit instructions
in `ICBitOps` have their own return path.

`BackC.UCPP::ICMaskReg` supplies that register number to both emitters.
The HolyC adapter in `BackA.asm` passes the incoming RDI to C++ in
the alignment slot and still removes 13 arguments. The boot harness
and the terminal run `Linux/Fixtures/ImmediateUpdateProbe.HC` in
`make test-register-allocation`. The probe also loads the compiled
module and checks two instruction sequences from the exported emitter.
Run `build/Linux/TestBoot --immediate-update-reference qemu-system-x86_64
TempleOS.ISO` for the same probe on the stock DVD.

`GrBlot` also handles transparent EQU, MONO and XOR eight pixels at a
time when the device contexts have separate bodies and the plot has no
per-pixel side effects. A transparent EQU or XOR byte leaves the
destination alone. A MONO byte selects the foreground color when it is
nonzero. The renderer checks window depth once per character cell and
keeps the window's depth for the duration of the blit, as in
`Adam/Gr/GrBitMap.HC::GrBlot`. Overlapping buffers, nearest-point
tracking, extent recording and probability dithering use the original
pixel order. The probe covers clipping, overlapping writes, transparent
colors and covered cells in both guests.

`GrRect` uses the eight-pixel color and mask tables from
`Adam/Gr/GrGlbls.HC`. It checks window depth once per cell and masks
partial words at either edge. For rows that fit in one or two aligned
words, the fill reuses the edge masks and the two alternating colors.
The depth and probability paths still check each cell or choose a
random color for each row. Collision counting reads individual pixels
and ignores window depth, as in `Adam/Gr/GrBitMap.HC`.
The unclipped plot tests depth. Clipped 2D drawing bypasses that depth
test. Probability dithering uses the task RNG from `Kernel/KMathB.asm`.
For screen points, `GrPlot` and `GrPeek` recognize the task immediately
before the window manager as the top window, even if
`gr.highest_uncovered` is zero. A covered point in a lower window still
reads as -1. `WindowCoverageProbe.HC` exercises both cases.
The HolyC adapters extend narrow RNG returns through RAX. `Line` shares
the same walker with the typed HolyC callback adapter.

`make test-boot-graphics` runs `RectProbe.HC` at the guest prompt.
The probe checks the pixels and return count across word boundaries,
padding, alternating window depths, a custom color table entry, and
the task's RNG state after a probability-dithered fill. Run the same
file on the stock DVD with
`build/Linux/TestBoot --rect-reference qemu-system-x86_64 TOS_Distro.ISO build/rect-stock`.
With QEMU 8.2.2, PC, one qemu64 CPU and 512 MiB, both guests printed
`Rectangle errors 0`. In one run of 32 offscreen 638-by-478 dithered XOR
fills, the old pixel loop took 928,369 µs. The word loop took 15,234 µs
and TempleOS took 16,222 µs. The probe times the drawing calls in the guest.

## Processor intrinsics

`Compiler/CompilerA.UHPP` follows the 185 opcode numbers in Terry A.
Davis's `Compiler/CompilerA.HH`. The native parser uses the argument
counts from `Compiler/CInit.HC::intermediate_code_table` for the
`_intern` declarations in `Kernel/KernelB.HH`. Only expression intrinsics
can appear in those declarations. For example, `PrsExp` emits `IC_RIP`
for the current address (`$$` in a source file). It has a result of its
own and cannot serve as an internal function. The compiler still uses
private codes starting at 0xF0 for native operations.

`AsmInit.UCPP` installs the header names in the startup hash table.
Thirteen opcode names differ from their diagnostic strings, including
`IC_SWAP_I64` and the trace label `SWAP_U64`. The guest sees the original
16-byte `CIntermediateStruct` and `COptReg` records. The register plan
keeps the selected register and automatic allocation flag outside the
two fields of `COptReg`.

`BackCNative.UCPP` follows `BackC.HC::ICQueInit` through `ICSwap`. Queue
operations can use register pointers without changing RAX. Swap loads
both values and stores through the first argument before the second.
The order matters for overlapping regions. `ICModU64` divides by a
register or a qword memory operand and writes the quotient only after
the division succeeds. `IntrinsicProbe.HC` checks these effects in source
and loaded code, including right-to-left argument evaluation.

`Compiler/BackCNative.UCPP` emits the register and memory instructions used by
`Compiler/OptPass789A.HC`. It keeps temporary expression words separate
from the stack items observed by `Push` and `Pop`. The compiler stages raw
frame addresses in RDX so the right-hand side can read RAX. `GetRSP`
continues to read the hardware stack pointer. As in
`BackA.HC::ICAddSubEctImm`, adding or subtracting an immediate unit
step in place uses INC or DEC, preserving the carry flag.

`SetRBP` and `SetRSP` follow `Compiler/OptPass789A.HC`. The compiler
moves a register or directly addressable local into RBP or RSP without
overwriting RAX. `Linux/Fixtures/RestoreRegsProbe.HC` saves each pointer
in a register and in a stack slot, restores it and reads `GetRAX`.
The earlier code left the pointer in RAX in all four cases.

`Compiler/RuntimeProcessor.inc` records the processor intrinsics and
assembly calls from `Kernel/KernelB.HH`. `Compiler/AdamSourceLinks.inc`
binds the declarations to their header lines and help categories. The
progress fields share storage with `sys_progresses`, including the four
description arrays used by `Adam/Win.HC`. The boot test checks the
processor records and storage aliases against the live export table.

For plain `GetRAX` assignments to fixed stack slots, `OptPass4.HC`
uses an RBP-relative operand. `BackC.HC::ICAssign` writes only the
destination width and reloads the stored value if the expression uses
it. A discarded integer assignment keeps the full incoming RAX.
Fixed stack assignments from integer literals follow
`BackLib.HC::ICMov`. A qword literal outside the signed immediate
range uses RBX as the source of the store. This leaves RAX intact until
the expression needs the stored value.

## Graphics transforms and refresh

Adam loads the original `Adam/Gr/GrMath.HC` after `GrInitB.HC`. Before
compiling `GrBitMap.HC`, it binds all 27 public functions in that file
to kernel exports. The compiler retains the original records,
defaults and source maps. A failed startup restores the old entries.
Calls already compiled within each source file keep their targets. The AOT
compiler uses the same four point-offset arrays as the live source
namespace. The native sprite decoder, transform editor and bitmap
outline code also read the live eight-direction arrays.

`Adam/Gr/GrMath.UCPP` follows `Mat4x4MulMat4x4Equ`, the three
`Mat4x4Rot` routines, the scale and translation routines, and
`DCSymmetrySet` in `GrMath.HC`. Rotations multiply in the reference
order and store 32.32 matrix elements. `GrMath.asm` rounds the two
`ToF64` inputs and each running sum to binary64. The product stays on
the x87 stack through the addition. A separate destination lets the
routine convert both input matrices once. If either input overlaps the
destination, it rereads the operands for each result in column order.
Rotations use the two active rows in increasing term order and retain
the integer conversion and rounding of both identity rows.

`GrMath.asm` and `Kernel/KMathA.asm` use the x87 sine and cosine
instructions from the HolyC templates. The
compiler registers both names for the reference binary64 value of pi.
`Compiler/PrsExpNative.UCPP` and `Compiler/BackCNative.UCPP` translate the math intrinsics
`Sin`, `Cos`, `Sqrt`, `SqrI64`, `MinI64`, and `MaxI64` using the opcodes
declared in `Kernel/KernelB.HH` and emitted by `Compiler/OptPass789A.HC`.
`D3I32Norm` and `D3I32Dist` pass the signed integer sum directly to
`FSQRT` and return the binary64 result through the HolyC ABI.

`Refresh` in `Adam/WinMgr.UCPP` waits on the window manager's completed
frame count. It follows `Refresh` in `WinMgr.HC` for forced wakes,
message pumping, and restoring the caller's idle and full-refresh
flags. [Window messages and refresh](WindowPump.md) explains how V5.03
uses the caller's R14 for counts of one or less. Between frames a zero
count still pumps messages before the window manager starts. Calls
that would wait for a missing manager or for the current callback's
own frame return immediately.

## 3D bitmap drawing

`GrBlot3` in `Adam/Gr/GrPrimatives.UCPP` follows the three-corner
transformation and 32.32 sampling in `GrPrimatives.HC`. It walks pixels
in column order, skips consecutive duplicate destination coordinates,
and uses the device context's depth buffer through `GrPlot1`.
The sampling loop can return early when both projected axes fit the
conservative bounds and the whole bitmap lies outside the destination.
Depth blits continue sampling so they still update `db_z` off screen.
The fixture checks the transform callbacks, return values, and `db_z`
on the same input with and without depth.
The solid offscreen path keeps separate sampling loops for depth and
ordinary bitmaps. It retains the reference column order and the previous
destination coordinate across columns, including transparent or rejected
samples. `db_z` is set before destination clipping and depth rejection.
Adam binds the `GrBlot3` adapter before compiling `GrSpritePlot.HC`
so packed bitmaps and direct calls use the same entry. For EQU and MONO
drawing into a window it applies the origin, scroll and coverage tests
of `GrPlot1`. With a depth buffer, `db_z` takes the projected depth
without adding `scroll_z`. Vertical half-pixel steps can skip the repeated
sample if every column starts on a whole row and the step leaves x fixed.
For windows without depth, when both projected axes advance half a pixel
along their positive screen axes,
`GrBlot3ScaleWindow` clips the sampling grid once. It skips the second
sample in each vertical pair and keeps both horizontal passes. The second
column can expose pixels left by the first through transparent samples.
The native entry also handles user transforms, symmetry, probability
dithering, extent tracking and multicore drawing. With no transform,
symmetry or depth buffer, it delegates to `GrBlot`. It retains the
compiled entry for missing buffers, invalid strides, empty source
images and missing transform callbacks.

As in Terry A. Davis's `Adam/Gr/GrPrimatives.HC::GrBlot3`, the three
corners and sample spacing use the original image dimensions. A transform
can change the dimensions used by `GrPeek` and enable symmetry before
the first pass. `BlotCornersProbe.HC` changes both dimensions during
the first callback and enables reflection during the third. It checks
both passes, mirror-only drawing, a collapsed axis, collision counts
and extent tracking with drawing disabled.

`test-bitmap-transform` checks seven complete color/depth rasters and
state records against the pinned DVD, including overlapping source and
destination, and times three identical 384-blit transformed workloads.
`DCSymmetry3Set` and `DCReflect` follow `Adam/Gr/GrMath.HC`. The former
passes ten fixed arguments through the HolyC adapter. Transform
callbacks run through the HolyC stack convention, including callbacks
assigned by guest programs. Three distinct collinear points update the
origin and preserve the previous normal. In `DCReflect` each component
of the normal shifts right by 15 before multiplication by `d`, as in
the code emitted for `d*dc->sym.snx>>15`.

`GrHLine` and `GrVLine` in `GrBitMap.UCPP` follow the depth-buffered
spans in `GrBitMap.HC`. They interpolate 32.32 depth from the original
endpoints, apply window scroll and clipping, and keep the reference
dither sample order even for rejected pixels. Solid copy and mono spans
in offscreen or on-top contexts check depth and write the source color
directly. Adam stages the `GrHLine` and `GrVLine` adapters immediately after
loading `GrBitMap.HC`, before compiling callers in `GrPrimatives.HC`.
The namespace remains private; a startup failure restores both compiled
entry addresses and fallback pointers before freeing the source code.
The `GrHLine` adapter in
`GrBitMapDepth.asm` calls the constant-depth offscreen span path in
`GrBitMapDepth.UCPP`. It tests eight pixels in four independent pairs,
writes a full color word when all eight pass, skips wholly rejected
groups, and uses the paired or individual stores for mixed groups and
tails. Equal depths count as hits; negative depths are rejected. The
HolyC fixture checks every eight-pixel acceptance mask, including ties,
negative depths, unaligned endpoints, and untouched row padding.
The C++ span routine handles ordinary window geometry, XOR, collision,
both dither modes, nearest-point and extent tracking, and suppressed
drawing. Without a depth buffer, both adapters call `GrRectCpp` for a
one-pixel rectangle. With overlapping buffers or multiple active cores,
the general loop writes each depth before its pixel. Depth spans clip
before dividing. When the endpoint distance wraps below zero, the guest
entry in `GrBitMapDepth.asm` uses signed `IDIV` with the original frame.
Kernel callers use `GrSpanSlope`. A distance of -1 with a numerator of
`I64_MIN` raises `DivZero` on a visible row and returns zero on a row
outside the bitmap. `SpanFar` checks the instruction's owner, the calling
function, and the device context on the stack. A negative window origin
with depth or a flat span outside the rectangle arithmetic bounds keeps
the loaded HolyC entry.

`GrProbabilityDepthSpan` in `GrBitMap.asm` draws visible runs. For window
draws, `GrSpan` checks the first pixel and each new character cell. The
window immediately below the manager draws through covered cells.
Every position consumes a random value, including covered and rejected
pixels. The final sample belongs to the whole span. `SpanWindows.HC`
checks the counts, pixels, padding, depth, and final seed against the DVD.

For ordinary two-color dithering, copy and mono spans use the low bits of
the clipped screen coordinates to choose the first color of each visible
run. Each pixel advances the pattern, including those hidden by depth.
`SpanDither.HC` checks every byte and depth value for 512 horizontal and
vertical spans. It covers both directions, scrolling, partially covered
windows, the window below the manager and on-top draws. It also checks
that drawing consumes no random values.

With a depth buffer, `GrFillTri0` calls the common body of `GrHLine` and
`GrVLine` directly. Each row still uses the two original edge values and
the same clipping, coverage and depth checks. Without a depth buffer,
both line functions keep the reference rectangle path.

After compiling `GrPrimatives.HC`, Adam binds `GrFillCircle`, `GrLine3`
and `GrFillTri0` before loading `GrComposites.HC`. It then binds
`GrFillPoly3`, `GrRectB`, `GrRect3`, `GrBorder` and `Gr3Mesh` before
compiling the sprite functions. A failed startup restores the previous
entry points and the bitmap adapter's saved HolyC address.

`GrFillTri0` in `GrPrimatives.UCPP` preserves the scan direction and
inclusive edges from `GrPrimatives.HC`, including the shared row in
opposing sweeps. Descending edges keep the signed divisor. A depth
difference of either sign with magnitude 2^31 becomes `I64_MIN` when
shifted left by 32, so reversing both differences can reverse the step.
`GrFillPoly3` and `GrRect3` in `GrComposites.UCPP` follow the triangle
fan in `GrComposites.HC`. They call the device context's transform
callback and reflect vertices when symmetry is enabled.

`GrRayLenMinus` and `GrRayLen` in `Adam/Gr/GrBitMap.UCPP` preserve
the leftward scan and two-direction drawing pass from `GrBitMap.HC`.
They check window coverage at character-cell boundaries. For aligned
windows, `GrRayCells` translates the origin once per direction and tests
the same Z buffer entries as `GrAsm.HC::IsPixCovered0`. The last accepted
cell can extend into the row padding. `GrRayLen` reads
the pixel, updates depth, then compares the saved byte with the entire
`CColorROPU32` in `dc->color2`. That order matters when the depth array
overlaps the raster. A boundary with nonzero raster flags
cannot match a pixel, even when the low bytes agree. `GrFloodFill`
and `GrFloodFill3` in `GrPrimatives.UCPP` follow the reference's
`CFFRay` state machine and restore the brush, secondary color and flags.
The mirrored pass in `GrFloodFill3` runs first; the normal pass replaces
its returned count. The C++ traversal stops at the reference's fixed
stack allocation limit rather than writing outside it.
The HolyC path calls `GrFloodFillRay` through its own stack frame so the
allocation of the ray stack reports both routines to a heap hook.
Adam binds `GrFloodFill` directly to the native entry. Older modules can
still resolve `__unholyos_holyc.GrFloodFillGuest` to that address.
The ray scanners compare eight adjacent pixels together when possible.
Solid, checkerboard and XOR fills can write a whole cell. When coverage,
depth and drawing metadata permit it, the solid and checkerboard paths
combine four adjacent cells if every pixel passes the boundary test. A checkerboard
starts with the color selected by the translated row. The return scan
can skip a matching pattern only if both colors reject the seed.
For probability dithering, `GrProbabilityRay8` in `GrBitMap.asm` takes one `RandU16`
sample per accepted pixel in the direction of the scan. Depth tests and
collision counts still run pixel by pixel. Nearest-point tracking uses
the closest pixel in each accepted cell when the squared distance fits
in a signed 64-bit integer.

`GrSkipRaySeeds` in `GrPrimatives.UCPP` skips runs of candidates
that would return zero from `GrRayLenMinus`. It checks window bounds
first. If the paint color cannot start a new ray, four consecutive
cells of that color can be skipped together. Only matching candidates
need a coverage check. Boundary fills skip
matching bytes. Ordinary fills skip nonmatching bytes. Both resume the
state machine at the first eligible seed. The shortcut requires a standard
row stride, a byte-sized target and a bitmap no larger than the screen.
With multiple CPUs it also requires an offscreen context owned by the
calling task, with no alias flag and the same memory and window task.

## Round pens and 3D lines

After setting its geometry, the window manager calls `GrSetUpTables`
as in `Adam/WinMgr.HC::WinMgrTask`. On the standard DVD,
`Adam/Gr/GrInitB.UCPP` builds the glyph masks, color and zoom tables,
circle spans and four sets of pen bitmaps. Each new pen has a zeroed
body, no depth buffer and the default copy operation. The strict circle
test gives the first pixel in each row. Symmetry gives the last one.
The four masks share those limits and leave the row padding untouched.
The span table counts rows from the bottom. As in `GrInitB.HC`, a
second call can widen existing spans and keeps any wider limits.

Adam owns the screen contexts and storage for glyph masks and colors.
The window manager owns the pen contexts, their bitmaps and matrices,
the zoom tables and its screen alias. If table or alias creation fails,
the manager frees the tables before its task exits.
`WinMgrInit` waits for the manager to set `RLf_WINMGR` so native startup
can report a failure and release the graphics allocations.

`GrFillCircle`, `GrPlot3B`, `GrPlot3`, and `GrLine3` in
`GrPrimatives.UCPP` follow `GrPrimatives.HC`. Small pens use the
precomputed bitmaps and spans. Larger circles compute the edges
before converting them to integer coordinates. Thick lines use 32.32
stepping in three axes and draw their body and caps with the
depth-buffered spans. Thick horizontal and vertical lines without a depth
buffer can fill the body as one rectangle and draw the original caps, with
the span walk retained for extent tracking, nearest-point searches, and
probability dithering. A custom brush or nonunit step uses the point
callback, including the original endpoint rules.

`DCThickScale` in `GrMath.UCPP` applies the matrix norm in
`GrMath.HC`. `Sprite3` in `GrSpritePlot.UCPP` applies it when reading
`SPT_THICK` and restores the caller's width. Point and line elements
use the 3D primitives, including their packed variants.

## Circle and ellipse walkers

`Adam/Gr/GrMath.UCPP` follows `Circle` and `Ellipse` in
`GrMath.HC`. Rotation uses a 24-bit fixed-point coefficient and
an 8-bit point fraction. The circle calls the plotter at each
step. The ellipse skips consecutive duplicate coordinates.
The initial x coordinate uses the integer radius directly, while the
y coordinate uses the negated radius converted to binary64. The
reference converts the sine and cosine of the starting angle to
binary64 before multiplying. The rotation coefficients stay on the
x87 stack through scaling and truncation.

`GrArcPoints` in `Adam/Gr/GrMath.asm` saves the caller's registers
once per arc. Each invocation has its own cursor, so a plotter can
draw a second arc before returning. HolyC plotters take four stack
arguments and native plotters take four register arguments. Both
stop the walk when AL is zero.

Negating the minimum I64 leaves it negative. In `GrMath.HC` the inner
rotation loop then takes no steps. A circle keeps offering the first
point until the callback cancels. An ellipse suppresses the duplicates
and can run forever if the first call succeeds. `ArcCallbackProbe.HC`
checks cancellation on the third circle point and the first ellipse
point, negative arc lengths and a nested circle drawn from an ellipse.

`GrCircle`, `GrEllipse`, `GrCircle3` and `GrEllipse3` in
`GrPrimatives.UCPP` follow their counterparts in `GrPrimatives.HC`.
The 2D variants temporarily bypass the depth buffer. The transformed
3D variants project the two ellipse axes and restore the transform
flag after plotting. `F64ArgBits` in `Kernel/KMathA.asm` follows
the reference `_ARG` x87 instruction sequence.

`GrLineCpp` follows `GrPrimatives.HC::GrLine` and clips an unbrushed,
unit-step line before drawing. Solid lines use the 32.32 walk from
`GrMath.HC::Line`, including its extra exact endpoint after truncation.
Both `Line` and `GrLineFat3` compare signed magnitudes. Negating
the most negative I64 leaves its sign bit set, so the other axes
still determine the distance.
`GrLinePoints` in `GrMath.asm` keeps one stack frame for the walk and
passes four arguments to the HolyC plotter for each point. It tests AL
after each call. The cursor belongs to the current invocation, so the
callback can start another line. A zero step retains the original
increments. A positive step with any of its low 32 bits set moves
the dominant coordinate on every iteration. Other strides that can
repeat points keep the C++ duplicate check. Only step 1 adds an exact
endpoint when the last sample falls short.
`make build/line-time.iso` times steps 0, 2 and 3 in the guest. The
serial output includes the point count and sum of the coordinates.
Offscreen axis lines retain their span fast paths. Window lines test
coverage at each point as in `GrPrimatives.HC::GrLinePlot0`, setting
`db_z` to zero only when a point is visible.
The Adam adapter in `GrPrimatives.asm` shares `GrLineHC` with kernel
callers. Clipped unit steps without a brush follow `GrLinePlot0`.
Stepped lines follow `GrLinePlot`, which assigns `db_z` before clipping.
Both paths restore the caller's depth buffer. An explicit null context
keeps the compiled HolyC entry.

`GrLineInit` in `GrMath.UCPP` sets up the same signed 32.32 increments
for `Line`, `GrLine` and stepped `GrLine3`. When the major coordinate
changes on each step, the native loop can plot the sample directly.
Brushes, thick 3D pens, negative steps and starts, and strides that can
repeat a sample keep the callback. The shared `GrPlot0` code records
extents and distance before the draw and depth checks. Only a sample
that passes those checks can consume a random value.

[LineStates.HC](../Linux/Fixtures/LineStates.HC) compares 7,680 line
draws against the original guest. It includes zero and negative steps,
steps of 2^32 and 2^32+1, a dominant Z axis, and points outside the
window. Run `make test-doc-callbacks` or `make run-vmware-doc`.

When the guest edits `GrMath.HC` or `GrBitMap.HC`, `MakeGr.UCPP` leaves
the compiled `GrPrimatives.HC` entries in place. The Adam startup test
changes `Line` on a private DVD and calls it through the unmodified
`GrLine` from a later include.

## Regular polygons and splines

`Adam/Gr/GrMath.UCPP` follows `RegPoly`, `Bezier2`, `Bezier3`, `BSpline2`
and `BSpline3` in `GrMath.HC`. The HolyC adapters read the low byte
of the full argument slot for `first` and `closed`. For example, 2
closes a spline and 256 leaves it open. `CurveFlagsProbe.HC` checks
both the callback sequence and pixels from the drawing wrappers.
The polygon walks each edge with `Line`.
The side count stays in extended precision through multiplication
and division. Rounding the intermediate product to binary64 lost the
last edge of full polygons with 11, 15, 22 and 30 sides in the probe.
The curve walkers keep the reference's adaptive step, coefficient
expressions, duplicate suppression and endpoint rules. Closed splines
construct the additional control segment before walking the curves.
`GrBezierCoords` in `GrMath.asm` sign-extends each I32 before loading
the x87 stack, as in `Compiler/BackFA.HC::ICFCvt`. It stores the
initial coordinates as F64 and reloads them to set the previous point.
At 24-bit precision the first addition can round a wide coordinate,
so `GrBezierPoints` evaluates the sample at zero. It skips constant
depth calculations only when the depth fits exactly at every precision.
A completed weight and
each partial sum round to binary64. The final sum goes directly to
`FISTTP`. The cubic curve stores `nt=1-t` as binary64. The quadratic
curve keeps the subtraction on the x87 stack through multiplication.
The inner samples share one callback frame per segment. The callback
runs after the step shrinks and before the next addition to `t`.
`BezierWalk` reads the endpoint again after the last callback. A plotter
can change that point without changing the segment's coefficients.
The integer coordinates of the cubic spline's two intermediate
points use signed 64-bit weighted sums divided by three.
`D3I32Dist`, `D3I32DistSqr` and `D3I32NormSqr` expose their native
return types through the HolyC ABI. The compiler accepts all twelve
arguments of `RegPoly` and the typed plot callback.

`Adam/Gr/GrPrimatives.UCPP` implements the corresponding 2D and 3D
device-context wrappers from `GrPrimatives.HC`. Adam compiles Terry A.
Davis's unchanged `GrPrimatives.HC` after `GrBitMap.HC`, in the order
set by `Adam/Gr/MakeGr.HC`. The source supplies HolyC function entries,
debug information and the `CFFRay` record for the flood-fill walker.
Before loading `GrComposites.HC`, Adam binds all 29 public routines and
seven private helpers. Seven entries keep the compiled body as a fallback
for the native point, line, fill and bitmap adapters. A later startup
failure restores those saved addresses and the original function entries.

`GrPrimatives.asm` supplies the public and private HolyC stack adapters.
`DCClipLine` passes both margins to `GrClamp` before converting window
coordinates. `GrFillSemiCircle` accepts the eight cap selectors that
`GrLineFat3` uses in the two directions. `GrLinePlot` sets the depth
and calls `GrPlot1` before returning TRUE. `GrRegPoly` temporarily
bypasses the depth buffer. The flat Bezier and spline wrappers retain it.
The four 3D Bezier and spline wrappers share the control-point transform
and reflection code. They read symmetry after the last transform callback,
plot the reflected curve first and restore the original flags on exit.
`GrFloodFill3` also checks the current symmetry after transforming the
seed. Only a reflected pass can suppress the normal fill.
`GrRegPoly3` shares the
ellipse-axis projection. `BSpline2` and `BSpline3` allocate the control
array on the task heap, even for short splines. Success frees it.
As in `GrMath.HC`, a callback that returns FALSE leaves the array
allocated. Repeated cancellations therefore consume task memory.
The probe reads the heap counter inside the first callback and again
after return.

`SplineHeapProbe.HC` exercises the `OutMem` path in `Kernel/Mem/MAllocFree.HC`.
The 3D wrappers allocate the transformed and reflected arrays even for
an empty spline. A transform can switch the task heap before reflection
or spline construction. If that allocation fails, the exception leaves
the drawing flags as they were at the failed call. `GrFloodFillRay`
also raises `OutMem` when it cannot allocate the ray stack.

## Arrows and raster text

Adam compiles Terry A. Davis's unchanged `GrComposites.HC` immediately
after `GrPrimatives.HC`, following `Adam/Gr/MakeGr.HC`. Its top-level
assignment installs the original HolyC `DrawStdMs` cursor callback.
Once the 12 functions in that file have native entries, Adam updates
`gr.fp_draw_ms` if it still points at that original body. A custom cursor
keeps its address. `DrawWaitMs` saves and restores the color and pen
width, and the two screen capture entries use the GR reader and writer.

`GrBorder` and `GrArrow3` in `Adam/Gr/GrComposites.UCPP` follow
`GrComposites.HC`. Each arrow uses the native line walker for the shaft
and its two wings. The arrow reflects the endpoints before calculating
the wings, and the shaft alone uses the caller's start offset.
`DrawStdMs` and packed `SPT_ARROW` elements use the same routine.

`GrPutChar` and `GrPrint` in `Adam/Gr/GrBitMap.UCPP` follow
`GrBitMap.HC` for clipping, extent recording, collision, XOR, tab
stops, and `SX` and `SY` offsets. The leading cell keeps the reference's
preceding-byte read when a glyph is unaligned. Both raster and screen
renderers read glyphs through the writable `text.font` pointer.

Adam binds the five text routines in `GrBitMap.HC` before compiling
`GrPrimatives.HC`, including the private `GrPutS` and `GrVPutS` helpers.
It binds the transformed versions before compiling `GrComposites.HC`.
The loader checks the declared argument count, ellipsis flag and stack
cleanup convention. The two variadic print entries in `GrBitMap.asm` and
the two in `GrPrimatives.asm` pass the argument count and a pointer to
the trailing slots to C++. For the 3D calls, `GR_PRINT` passes that
pointer on the stack after the six register arguments.
Their callers remove the entire argument list. Fixed-argument entries
remove their own slots. The compiled bodies remain available for source
lookup, and failed startup restores the previous function addresses.

`GrPrint3` and `GrVPrint3` format the input before the transform callback.
After the callback they pass the result through `GrPrint` or `GrVPrint`
with `"%s"`, as in Terry A. Davis's `Adam/Gr/GrPrimatives.HC`.
All four print adapters call `StrPrintJoin` and free the formatted text
through the guest. Each transform receives pointers to the three stack
arguments. `GrTextBox3` and `GrTextDiamond3` also use `GrPrint`. This preserves the
input if the first glyph overwrites the text on the destination bitmap.
For plain `%s`, `%d` and `%u`, `StrPrintBuf` can skip the flag parser.
Like `Kernel/StrPrint.HC`, it negates the magnitude in unsigned arithmetic
so `I64_MIN` prints all 19 digits after the sign. It emits the decimal
digits one at a time to preserve buffer growth and the prefix left in
a short destination. A field with flags still uses `PrintFlags`.

`PressAKey` in `Kernel/StrB.UCPP` prints the blinking prompt and
reads a nonzero character without echo, as in `StrB.HC`.

## Window manager timing

`Adam/Win.UCPP` allocates the timing record declared in
`Kernel/KernelA.HH::CWinMgrTimingGlbls` and initializes its timestamps as
in `Adam/Win.HC`. Native and HolyC code use the reference's
`WINMGR_FPS` and `WINMGR_PERIOD` values. The guest compiler exposes both
128-entry counter arrays and the `winmgr.t` pointer to HolyC.
`Adam/MakeAdam.HC` can load the original `Win.HC`, `WinMgr.HC`, and
`ADbg.HC`. It loads the original DolDoc binary-entry, document
construction, form, double-buffer, plain-text, initialization,
highlighting, recalculation, file, clipboard, and input routines.
The original `DocCodeTools.HC` loads. `Adam/DolDoc/DocTree.HC::ExeDoc`
uses the compiler queue fields from `Kernel/KernelA.HH`.
`Compiler/CInit.UCPP` publishes the task's queue links and the compiler's
links and options. The HolyC entry for `Kernel/KTask.HC::ExeCmdLine`
looks up the loaded compiler's `LexStmt2Bin` in the task table.
The linked lexer evaluates `#if` and `#assert` with `LexExpression`
and uses this same command loop for `#exe` in `PrsStreamBlk`.
The terminal, DolDoc trees, Adam jobs, input filters, numeric prompts,
registry defaults and address links use this loop. The one-byte selector
for `Compiler/CMain.UCPP::ExeCmdLineRun` keeps values 0 for an existing
token, 1 for text and 3 for `UserTaskCont`. `ExeDoc` calls `Lex` and
`ExeCmdLine` in its own HolyC frame. The document and terminal handlers
keep the interrupted compiler available to the caller.

`MakeHome.UCPP::HomeInclude` searches Home before the root directory,
following Terry A. Davis's `MakeHome.HC`. The distribution supplies
all five original Home files at the root. `HomeOriginal` compares each
selected file with its original under `::/Doc/Source`, including any
binary data. An unchanged file uses the native entry. `ExeFile` executes
an edited copy in its place. The native startup path uses the linked
parser for boot defines and declarations for Home wrappers, keyboard
handlers and startup hooks.

`HomeSys.UCPP::StartUpTasks` sends the first terminal the same
`#include "Once"` command as `HomeSys.HC`. Both the live DVD and the
hard-drive image include the original `Once.HC.Z` at the root. A file
in Home takes precedence. When Home has no local copy, the live link for
`Tmp` keeps the requested Home path and line 10. `DocLinkFile` searches
the parents and finds the root file. [DocIndexProbe.HC](../Linux/Fixtures/DocIndexProbe.HC)
checks the requested name, the file that supplies the bytes and the
line in the index. The editor test opens `MN:Tmp` and reads its body.

`Compiler/PrsStmt.HC::PrsGlblVarLst` sets `FF__EXTERN` for an explicit
`_extern` declaration. `HomeExports` verifies each adapter address and
keeps this flag only on `HiCall` and `HiMemCpy`. The other Home functions
retain the flags of their original definitions. Adam's cleanup uses the
debug line table to distinguish compiled code from borrowed entry points.

The Include command in `Adam/DolDoc/DocTerm.HC::TermRightClickLink`
passes `CCF_CMD_LINE` to `ExeFile`. The native adapter uses the linked
parser for that call, catches Compiler and Break, and propagates other
exceptions after freeing the link strings. The menu test reads the
instruction queue during the include and calls the resulting function.
Both Adam startup paths use the linked parser for their source
includes. The original `StartOS.HC` declares `Option` before it reads
the kernel and compiler headers. Preloading the native signatures
here would hide the compiler's export. The original startup uses the
dictionary installed by `AsmHashLoad` and supplies its own headers.

`Adam/Gr/MakeGr.UCPP::AdamGrBind` checks the size and type of the `gr`
definition from `Adam/Gr/GrGlbls.HC` and binds it to the graphics record
that native code uses. `Compiler/KernelRecords.UCPP` registers `doldoc`
with the layout of `Adam/DolDoc/MakeDoc.HC`. Both variables keep the
flags of ordinary HolyC definitions.

The private module tests in `Linux/BootModuleProbe.cpp` run source files
through `ExeFile` and issue `Cmp` commands through `ExePutS`. Both follow
the linked command loop. In `Compiler/PrsStmt.HC::PrsGlblVarLst`, a plain
`extern` binds to an export only when the lexer sees that export. For
example, `AsmResolveProbe.HC` and `AsmOperandProbe.HC` both declare
`AOTLocalsResolve`. The record tests give each file a temporary table
and keep its JIT definitions for comparison with the loaded module.
They drop the local declarations bound to existing exports.
`CursorExcept.HC` and `FileBackedRedSeaNativeProbe.HC` use the
declarations of `throw` and `adam_task` that Adam already loaded.

`Kernel/KLoad.HC::LoadOneImport` reads a visible function's `exe_addr`
even when it still points at `UndefinedExtern`. The late import test
loads the module before declaring either name and checks that both
patch records survive the declarations. The definitions then resolve
the imports. Neither declaration has a source use before its definition,
so the startup test also checks both unused extern warnings.

During the private boot tests, `ProbeProject.HC` wraps
standalone sources in a RAM disk project with `ProbeHeaders.HH` and calls
the guest's `Cmp`. The test removes the macro before interactive input.

`Compiler/PrsExp.HC::PrsUnaryTerm` rejects taking the address of an
imported function in a compiled project. For the private probes
that pass these addresses to other functions, `MakeProbeProject.cpp`
writes separate projects with `DU64` import slots. Each slot receives
the function address from the loader. The source run still reads the
original file, and the music test checks the addresses against the
kernel exports.

After a normal return, [UserTaskCont](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Kernel/KTask.HC#L384-L406)
checks `CCF_PMT`, removes the compiler from the queue and deletes it.
After a throw it unlocks the output document, calls `PutExcept` and
queues a fresh compiler after the interrupted one. The interrupted title
stays visible. The native boot path tracks the saved title in its own
`CExeContext` and releases the copy on recovery.
`make test-compiler-diagnostic` checks the queue and all six caller links
printed at the prompt.
`make test-user-terminal` checks the instruction queue in the prompt,
a document and an Adam job.

Writing a tree has a different lock lifetime. In
`Adam/DolDoc/DocTree.HC::DocTreeWriteJoin` and `DocTreeAppendJoin`,
`DocWrite` runs after the edit and before `DocUnlock`. A caller that
catches a write error still owns the document and sees the edit.
The native routines keep that state. `RegDft` follows the same rule.
`Adam/ARegistry.HC::RegCache` sets silent mode before reading the file.
If that read fails, the cache stays empty and silent mode stays on.

`DocTreeFFind`, `DocTreeFWrite`, `DocTreeFAppend` and `DocTreeFExe` pass
through the opening error. `Adam/Training.HC::TipOfDay` already consumed
its random number at that point. `Adam/God/GodBible.HC::BookLines`
checks `FileFind` first, so it skips an absent drive but raises
`'Compress'` for a damaged archive. `Adam/AHash.HC::MapFileLoad` reads
the map before it updates any source links.

`Compiler/AsmInit.UCPP` also exposes the run-level indices and masks from
`Kernel/KernelA.HH` so the original `Adam/MakeAdam.HC` can set `RLf_DOC`.
HolyC sees the original `RLF_FULL_HEAPS` value of `0x50`. The native
kernel tests the full-heap bit, `RLf_FULL_HEAPS` at index 7.
The original Adam startup now gets through `DolDoc/MakeDoc.HC` and
sets the DolDoc bit. Startup also gets through the controls, training
input, registry, and AutoComplete sources before reaching `Adam/AHash.HC`.
`Compiler/CHash.UCPP::HashTableSize2` follows Terry A. Davis's allocation
accounting in `Compiler/CHash.HC`. It counts the table and its buckets,
source-symbol records, and owned data. It skips shared dictionary strings
and alias data. Before counting JIT code from a debug record, it checks
that the record's line table fits its allocation.

On tables with at least 16 buckets, the read-only size calculation
visits up to 16 chains at a time. This lets the processor fetch the
next entry in one chain while counting another. Each entry still goes
through `HashEntrySize2`. The order within each chain is unchanged.
The scan stops at the end of this table, even when `table->next` points
to another namespace.

`Kernel/QSort.asm` implements the HolyC partitions from Terry A. Davis's
`Kernel/QSort.HC`. Each recursive call leaves its arguments on the
HolyC stack so the comparator can inspect its callers. `QSortI64` passes
values. `QSort2a` passes the address of a separate pivot at `RBP-32`.
Each partition reserves a slot just above the comparator's two arguments
and writes the target there before every call. The comparator can read
its own address even if an earlier callback changed that slot.
The reference distances from the comparator frame to its caller are
128 bytes for `QSortI64`, 120 for `QSort2a` and 136 for `QSort2b`.
The HolyC entry to `QSort` calls each partition directly so the first
partition also sees the original distance to the caller.
A direct one-element call to `QSort2a` still compares twice.

`QSort` allocates two records for other widths. `QSort2b` swaps through
the first record and keeps the pivot in the second across recursive
calls. For one to three bytes, the copy takes the first byte and, if
present, the final two. Four-byte records use a single load and store.
For five to eight bytes each copy covers the first and last four bytes.
For nine to sixteen bytes it covers the first and last eight.

From 17 through 192 bytes the swap walks the records in 16-byte groups.
It saves the last 16 bytes of both records first so an overlapping tail
never swaps the same bytes twice. Larger records use `REP MOVSB`.
Like `Kernel/KUtils.HC::_MEMCPY`, the pivot copy
and each actual swap clear the direction flag. Neither the scalar word
sorts nor a comparison of a record with itself clears it on return.
The adapters skip invalid negative widths and
nonpositive partition counts. The reference helpers expect valid inputs.
Native callers use the C++ partitions in `Kernel/QSort.UCPP` with SysV
callbacks. `Linux/Fixtures/SortFrames.HC` checks both recursive caller
frames, the allocation and release, pivot addresses and record contents
at every width from 1 through 257. It checks the direction flag at
callback entry and on return for widths 1 through 17. For eight records
with duplicate keys it compares all 23 argument pairs, including for
unaligned records. Throwing at comparison 15 checks the partially
sorted array, both halves of the scratch buffer, the stack pointer and
the exception chain inside a recursive partition.

`Compiler/CHashSize.UCPP` shares
`Compiler/CHash.HC::HashEntrySize` between Adam's native hash report and
the original HolyC report. This code links into the kernel so it can
read the relocated kernel header for the kernel module size.
The original `Adam/MakeAdam.HC` loads through `Adam/ADefine.HC`,
`WallPaper.HC`, `AMouse.HC`, and `Host.HC` in the guest.
`mem_boot_base` aliases the 32-bit loader record `MEM_BOOT_BASE`. The
compiler also exposes the physical-space bound and the fixed-area record
from `Kernel/KernelB.HH` and `Kernel/KernelA.HH`. `ADefine.UCPP` runs
in the loaded Adam module to keep its formatting code above the early
boot stack. It publishes the date, kernel bounds, AP vector bounds,
fixed-area bounds, and memory values through the native DolDoc hash.
`DocPlain.HC` uses `Compiler/PrsExp.HC::LexExpression` for lengths,
left and right expressions and user data. These fields retain the raw
result bits up to the width of the destination. Attributes, hex editor
dimensions, binary numbers, shifts and scrolling use `LexExpressionI64`.
`Compiler/PrsExp.asm` exposes `LexExpression2Bin` and
`IsLexExpression2Bin` through the HolyC calling convention. As in
`Compiler/PrsExp.HC`, callers execute and free the returned code.
The adapter stores the optional raw type in a full 64-bit `I64`.
The C++ backend uses an 8-bit enumeration. Calls within the translated
parser carry a `CCmpCaller` chain into `PrsExpression` and `COCCompile`.
Direct HolyC calls use the adapter's frame. An undeclared variable in
`LexD2I32` now identifies `LexExcept`, `PrsExpression`, `LexExpression2Bin`,
`LexExpressionI64`, `LexD2I32` and the HolyC caller, in that order.
An internal C++ call can identify a routine by its entry address without
reproducing the machine offset of the HolyC call.
The distribution includes Terry A. Davis's unmodified
[`Demo/CompileDemo.HC`](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Demo/CompileDemo.HC)
and [`Demo/RadixSort.HC`](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Demo/RadixSort.HC).
It also includes his unmodified `Demo/SortFileDemo/F64FileGen.HC` and
`F64FileSort.HC`. The text sorter uses `CmpCtrlNew`, `Lex` and
`CCmpCtrl.cur_f64` to read decimal values. Both sorters call `QSortI64`
with a HolyC comparator that interprets each 64-bit argument as `F64`.
`make test-f64-file-demos` runs both demos from the DVD and checks the
sorted text values and the exact ordering of the original binary values
on a writable RAM drive. The host test's `--f64-file-demos-reference`
mode runs the same check with the stock DVD.

`Compiler/LexLib.UCPP` exposes `LexPush`, `LexPopRestore`, and
`LexPopNoRestore` from `Compiler/LexLib.HC`. A save point copies the
active `CLexFile`. Restore rewinds the source cursor and lookahead,
preserves the active file's include link, and leaves the current token
available until the next call to `Lex`. Discard frees the save point
and leaves the cursor in place. Finish a save point before its include frame
ends, since the frame owns the source buffer. The native root frame can
live on the stack, so the save point copies the 80-byte record directly.

The compiler module exposes the diagnostic calls from
`Compiler/CExcept.HC` and the line skip from `Compiler/Lex.HC`.
`Compiler/KernelSourceLinks.inc` records the kernel definitions that the
editor opens by name. For example, `MN:Yield` opens the `_extern` declaration
in Terry A. Davis's `Kernel/Sched.HC`. The second occurrence of `_YIELD`
in `Kernel/Sched.asm` is the native entry point. `MN:StrUtil` opens the
definition in `Kernel/StrA.HC`. Its C++ implementation is `StrUtilCpp`
in `Kernel/StrA.UCPP`.

In `Compiler/KernelRecords.UCPP`, `CmpKernelCallback` uses the internal
pointer type for callback parameters, as `Compiler/PrsVar.HC` does.
The callback's own signature describes its arguments and return type.
`CmpKernelGlobal` sets `GVF_ALIAS` for kernel exports. `CmpAdamGlobal`
registers ordinary definitions. In both cases the import name stays null.
`Compiler/PrsStmt.HC::PrsGlblVarLst` sets `GVF_IMPORT` for `import` and
`_import` declarations when compiling a module.

TempleOS allocates Adam's global data on the code heap. Native definitions
in the boot image and `Compiler.BIN` have no heap header. For those addresses,
`Kernel/KHashB.UCPP::HashDel` leaves the module's data intact and
`Compiler/CHash.UCPP::HashEntrySize2` charges the allocation that a fresh
heap would use. It shares the allocator's alignment and page rounding.
For heap-backed definitions it reads the actual allocation with `MSize2`.

`Linux/Fixtures/GlobalStorage.HC` checks flags, import names and memory
charges for 56 globals. It also checks that 63 arguments default to
`gr.dc` and that `Words` uses `char_bmp_alpha`. `ResidentStorage.HC`
releases detached records for two native addresses on UnholyOS.

The compiler's hash records use the argument names and defaults in
`CompilerB.HH` and link to the corresponding HolyC definitions.
For example, `MN:LexGetChar` opens `Compiler/Lex.HC` in the source archive.
`FF:::/Compiler/Lex.asm,HOLYC_CPP LexGetCharHC` opens its native adapter.
The `_extern` declarations of `LastFun`, `FarCall32` and `ArcEntryGet`
resolve the assembly label in `RuntimeHeaders.UCPP`. They keep
`FF__EXTERN` and leave `CHashSrcSym.import_name` empty. Only AOT
`import` and `_import` declarations save a name in
`Compiler/PrsStmt.HC`. `Cmp` and `StreamDir` remain private.
`Option` has no declaration in that header and keeps the internal integer
types of its definition in `Compiler/CMisc.HC`.

`CompilerB.HH` declares `LexPutLine` as `U0`. The adapter still returns
the next source position in RAX, as the implementation does when called
from the original assembler. `LexPutToken` sends the opening quote and
displayable character tokens through `PutChars`. The HolyC entry for
`LexPutLine` calls `PutChars` for each byte up to the line ending and
once for the newline. Document sources use `DocPutLine`.
`LexWarn` calls `PrintWarn` and prints the current function or source
position before incrementing the warning count. `LexExcept` calls
`PrintErr`, records the position and flushes messages before calling
`throw`. A failed nested expression also calls `throw` from the parser
that requested the expression. The caller names in the exception log
come from those HolyC frames. `HashEntrySize2` exposes the same per-entry
accounting used by `HashTableSize2`.

`LexStmt2Bin` follows the public declaration in `CompilerB.HH` and
passes the caller's compiler record to the linked statement parser.
It writes a full `I64` type and returns `INVALID_PTR` for a statement
that emits no callable code. `CMPF_PRS_SEMICOLON` checks and consumes the
terminator. `CMPF_ONE_ASM_INS` stops at the first token outside the assembly
sequence. Comma-separated expressions execute in source order and
return the last expression's value, as in `Compiler/PrsStmt.HC` and
`Compiler/CMain.HC`. Function bodies and `for` initializers accept a
comma before the semicolon. Leading and consecutive commas are also
accepted in function bodies, `for` initializers, and `for` increments.
The increment accepts a statement, including a block or conditional.
`PrsStmtNative.UCPP::PrsLoop` parses it before the body and links its instructions
after the body, as `PrsFor` does in `Compiler/PrsStmt.HC`.

The lexer position determines which line the debugger marks for a branch.
`PrsIf` reads the first token after `else` before it emits the jump and
the alternative label. `PrsFor` emits its conditional branch at the second
semicolon. `PrsDoWhile` records the branch and the break label at the
closing parenthesis. `BranchLineProbe.HC` puts those tokens on separate
lines, compares the JIT and loaded module maps with TempleOS and runs
both paths through the generated code.

`PrsGoToLabel` in `Compiler/PrsStmtNative.UCPP` follows Terry A. Davis's
`Compiler/PrsStmt.HC` by binding the label before reading the colon.
`ICAdd` in `Compiler/PrsLib.HC` uses the line where the lexer started
looking for the identifier. That can be a blank line before the label.
`LabelLineProbe.HC` checks a forward jump and a backward loop in the
JIT and in a loaded module, with one colon on its own line.

The loop and switch body supply their own `break` target. `if` and ordinary
blocks retain it, whereas `lock`, `try` and `catch` start without an
enclosing target. This follows `PrsStmt` and `PrsTryBlk` in the pinned
compiler. HolyC has no `continue` statement or question-colon operator,
as `Doc/HolyC.DD` specifies; `continue` remains an ordinary identifier.
`TopStmt.HC` checks legal breaks and goto, and rejects these unsupported
forms in JIT and AOT compilation.
A block with no intermediate instructions returns `INVALID_PTR`. A block
ending in an expression reports that expression's raw type, including a
floating-point result after a comma.
Restore compares the saved and active records in 64-bit words. It writes
the changed words, preserving the same frame contents with fewer writes.
`LexSavePointProbe.HC` checks these rules and the release of outstanding
save points when deleting a compiler control.

The source directives in `Kernel/KernelA.HH` expand through the
compiler's `#exe` and `StreamPrint` path. `__FILE__` and `__LINE__`
read the active lexer frame. `__CMD_LINE__` uses the reference flag
and include-depth condition. The DVD stores Terry A. Davis's unmodified
[`Demo/Directives.HC`](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Demo/Directives.HC)
at `Demo/Directives.HC.Z`. Its `__DIR__` expansion uses the source
directory. A source file at the drive root produces an empty expansion.

`Adam/WinMgr.HC::WinCalcIdles` runs
from `WinMgrSleep`. After more than a quarter second it snapshots the idle
ticks for each CPU and the total ticks on CPU 0. It clamps each CPU's idle
fraction to the range 0.01 through 0.99. The boot check verifies the
2,080-byte timing record belongs to Adam's data heap.

`Linux/Fixtures/WinTimingProbe.HC` reads two consecutive samples and
checks the resulting idle fraction for each CPU. The same fixture ran
on the rewrite with one, two and four virtual CPUs and on TempleOS with
two virtual CPUs.

## Window input masks

The HolyC compiler exposes the `WIf_` bit indices, `WIF_` masks, and
`WIG_` groups from `Kernel/KernelA.HH`. `TaskInit` sets `WIG_TASK_DFT`,
and `UserCmdLine` switches to `WIG_USER_TASK_DFT`, as in `KTask.HC`.
`Demo/Graphics/Symmetry.HC` uses the same mask expression as the
reference to receive left and right mouse drags while drawing.

`Adam/WinMgr.UCPP` follows the two passes in `Adam/WinMgr.HC::WinMgrTask`.
After updating task geometry, it walks the windows from front to back
through the desktop. It disables interrupts while checking each task and
following its link. A failed validation restarts the outer loop. The first
window containing the pointer and its border flag stay fixed for the
dispatch, even if a control's HolyC hit test changes the pixel bounds.
Showing the menu bar still allows right clicks on desktop controls.

The border handler uses the same hit order for title, left, lower
right, bottom, and right edges. The held drag keeps its task through
successive refreshes, using `WinHorz` and `WinVert` for bounds and
raising the task with `WinToTop` at the start. `WIF_SELF_BORDER`
and `WIF_FOCUS_TASK_BORDER` gate the gestures and title actions.
After a normal refresh, the window manager visits tasks from the top
of the stack through its own task and calls `TaskDerivedValsUpdate` with
the Z-buffer update disabled, following `Adam/WinMgr.HC::WinMgrTask`.
This refreshes the window geometry and invokes `fp_update_ctrls` when
the hook is set. `Adam/Gr/GrScrn.HC::GrUpdateTaskWin` paints controls
using the geometry already established by that pass.
The control dispatch in `Adam/WinMgr.UCPP` checks control rectangles or
their HolyC hit-test callbacks before the border hit zones. It keeps a
captured control until release and applies wheel changes to the
focused window under the pointer. The grab, control, document release
and border loops call `WinMgrSleep` directly. This keeps the window
and the original pointer offset on the task stack until release or an
exception. The C++ loops also check the task number and skip callbacks
on a control that the task unlinked during capture. During a capture the local
thumb rectangle moves while the screen hit bounds stay cached
until the control is released. As in `Adam/WinMgr.HC::WinMgrTask`, a
throwing control callback reaches the window manager catch, which beeps
and abandons the capture. The native catch polls queued PS/2 input so
its next dispatch uses the current pointer and buttons, matching the
input available after TempleOS runs `WinMgrSleep`. A wheel callback
consumes its delta after it
returns, so a failed wheel callback is retried on the next pass.
Captured control callbacks use the window
origin saved at the press, with the border offset applied when applicable,
as in `Adam/WinMgr.HC::WinMgrTask`. The graphics test moves a window
during left and right captures, clears the border flag during the right
capture, and checks the held and released coordinates.

Document presses move the cursor in the window under the pointer. A release
raises the window under the pointer and uses its current document entry,
following `Adam/WinMgr.HC::WinMgrTask`. After the mouse queue resolves the
release, a single click can send Space or Enter to that entry and a double
click sends Escape or Shift-Escape. A normal left release clears the
selected entry's solid outline. A pending single click keeps the document
that was visible at release when the task switches to another document.
`Adam/DolDoc/DocNew.HC::DocDel` invalidates the document before freeing it.
The native window manager also clears its saved pointer when the document
or its owning heap is freed. The graphics test checks focus, cursor, key
events, and outlines across two documents. It also replaces or deletes
the original document while a click is pending.

Keyboard pull-down navigation follows `Adam/WinMgr.HC::WinKeyNavMenu`.
It saves `ms.pos.x` and `ms.pos.y`, moves those coordinates through the
menu, and restores them when navigation ends. The refresh continues
processing hardware mouse packets while it waits for a key. A move
beyond the selectable rows returns to the header. The graphics test
replays these steps with the original `Demo/PullDownMenu.HC` and checks
the coordinates and the delivered command.

If focus changes while the Windows key is held, `WinKeyNavMenu` keeps its
coordinates and uses the original menu's heading widths for Left and
Right. `Adam/Menu.HC::DrawMenu` draws the menu of the current task, which
receives the highlighted command when the key is released. The native
loop stops using the original headings if `MenuDel` or task heap teardown
frees their storage. It can still select an entry from the current menu.

`DrawMenu` keeps the previous selection while it draws the heading and
looks up the shortcut. It updates `sys_cur_submenu_entry` before drawing
the selected row. When no row matches, it clears the selection after the
last heading. A throw from a heap callback releases the native menu lock.
`WinFinalUpdate` calls the menu, progress bars, grid and mouse through
their HolyC entries. The guest can follow a label allocation back through
`GrPrint` to the function that drew it. The `DrawProgressBars` entry
returns directly if all four maxima are zero. The `DrawMs` entry does
the same if the pointer is hidden or the mouse is absent. Both entries
still pop the device context argument.

The mouse menu follows the held left-button loop in
`Adam/WinMgr.HC::WinMgrTask`. A focus change leaves it open. The last
refresh draws the menu at the release coordinates, and the highlighted
entry goes to the task that has focus at release.

`Adam/Ctrls/CtrlsA.UCPP` follows the reference `CCtrl` queue, its
coordinate updates, and the horizontal and vertical scrollbar
callbacks. The HolyC compiler sees both `CCtrl` and `CWinScroll`
with their reference layouts and callback signatures. DolDoc
reads pending positions and publishes the document range in its
full screen recalc pass. The scrollbar cursor search follows the
visible entry start, as in `Adam/DolDoc/DocRecalc.HC`.

HolyC callers can use the private callbacks in `Adam/Ctrls/CtrlsA.HC`
directly. `CtrlInsideRect` includes all four edges even when the control
is hidden. `CtrlInside` checks visibility before calling a custom hit
test or the rectangle test. The click and wheel handlers set
`WSSf_SET_TO_POS` atomically, as in the original `LBts`. The scroll
handlers shift the signed half range, wrap the product at 64 bits and
divide with `IDIV` in the handler's HolyC frame. A zero range or a
quotient outside the signed range raises `DivZero`. The pending flag
is set, but the position and click state still have their old values.

`ControlFrames.HC` checks both faults in both directions. It also checks
the callers of the task and control update hooks, the hit test, scroll
buttons, wheel and view angle control. A direct `TaskDerivedValsUpdate`
call holds the task lock with interrupts off through `CtrlsUpdate`.

`WinScrollsInit` checks for each control with `CtrlFindUnique` and
allocates missing controls from the calling task. Both allocations
go through the HolyC `CAlloc` entry before `TaskDerivedValsUpdate`.
Running the initializer again leaves both records on the same queue.

The same control queue hosts the X, Y, and Z sliders from `CtrlsA.HC`.
`ViewAnglesNew` allocates the state from the target task and the
control from its caller. A second call returns the same control.
`ViewAnglesDel` unlinks it, then calls `Free` on the state and the
control in that order.
`CViewAngles` follows the 72-byte record in `Kernel/KernelA.HH`. The
slider rounds to a multiple of two before clamping, and its drawing
preserves HolyC's precedence in the scale tick expression.
The three fixed axis labels go straight to `GrPutS`, the drawing routine
used by `GrPrint`, without allocating formatted copies.
[ControlHandlersProbe.HC](../Linux/Fixtures/ControlHandlersProbe.HC)
checks the screen bounds, scroll flags, both button colors and a
128 by 128 rendering of the sliders. The first update clamps 50 to
47. Clicking a different axis runs the update again and rounds 47
down to 46.

`Adam/Ctrls/CtrlsBttn.UCPP` follows Terry A. Davis's `CtrlsBttn.HC`.
`CtrlBttnNew` adds a button to the current task's control queue. It
sizes the button from the longest label when width is omitted and
changes state on a left press. The draw callback falls back to the
first label if a state's label is missing and inverts both color
bytes for the text. The HolyC compiler exposes the 40-byte
`CCtrlBttnState` record and the original constructor defaults.
`CtrlBttnDel` tests `c->flags` as in TempleOS, where
`BTF_DONT_FREE` and `CTRLF_SHOW` share bit zero. Deleting a shown
button therefore leaves its state storage in place.

`Adam/DolDoc/DocTerm.UCPP` builds the standard border from
`Adam/DolDoc/DocTerm.HC::DocBorderNew`. The live task title uses the
original 15-column scrolling field beside the task address. The bottom
border uses the editing-status callbacks from `Adam/DolDoc/DocEd.HC`.
The editor uses a 16-column title and the original line and column fields.
`DocTermNew` calls `MenuFile` for each terminal, as in
`Adam/DolDoc/DocTerm.HC`. The distribution stores Terry A. Davis's
unchanged `Doc/EdPullDown.DD` as `Doc/EdPullDown.DD.Z`. Each terminal
reads the current file on the boot volume and owns its checked states and
shortcuts. Early startup checks both spellings because minimal test images
can omit the file. The HolyC entry calls `MenuFile` unconditionally.
`DocBorderNew` prints each control separately and binds the title to
`Fs->task_title` before formatting the address. The focused editor
supplies the File, Edit, Insert, Program, View and Help pull-downs at the
screen's top edge and through the GUI key.
`DocEd` lets `Refresh(2, TRUE)` request full refreshes for entry into the
editor. Subsequent frames follow the document refresh cadence, as in
`Adam/DolDoc/DocEd.HC` and `Adam/WinMgr.HC::Refresh`.
`DocTerm.asm` and `DocEd.asm` adapt those entry points to the HolyC ABI.
`DocRecalc.UCPP` uses the reference `SCX` width for layout and advances
the displayed glyphs and pixel shift at eight characters per second.
`DocRecalcLib.UCPP::DocUpdateTaskDocs` refreshes the border color from
the selected drive source and copies the visible editor's filename
into its task title. It leaves constant colors and titles to their
callers.

## Task settings and drawing callbacks

`Adam/TaskSettings.UCPP` follows `SettingsPush`, `SettingsPop2`, and
`SettingsPop` in `TaskSettings.HC`. The 392-byte `CTaskSettings` layout
and its callback types come from `Kernel/KernelA.HH`. Settings form a
stack for each task and cover the directory, draw and end callbacks,
song and animation tasks, window bounds and attributes, document
flags, and palette. The pop applies the screen settings again after a
forced refresh. It saves whether autocomplete has a live task and
passes that setting to `AutoComplete` on pop. `Adam/AutoComplete/ACTask.UCPP`
starts and stops the pane task and raises it without changing keyboard focus.

HolyC can call `SettingsPop2(task,tmpse)` to restore the display settings
without removing the saved record. `SettingsPop` calls the same helper on
each side of the refresh, as in Terry A. Davis's `Adam/TaskSettings.HC`.
It restores the cursor, highlight and scroll flags one bit at a time.
`Adam/TaskSettings.asm` supplies the three HolyC entries. A push calls
`CAlloc` and `DirCur` with the selected task. A pop removes the record
before calling `Cd`. The guest heap hooks see the settings commands as
the callers of the directory and memory routines.

`WinBorder` in `Adam/Win.UCPP` preserves the one-cell geometry changes
and previous-state return from `Win.HC`. `GrUpdateTaskWin` in
`Adam/Gr/GrScrn.UCPP` calls the visible task's `draw_it` with a task-owned
alias of `gr.dc2`, using the HolyC stack convention. The manager and
direct calls use the same `DCAlias` and `DCDel` entries. This also applies
when the task shares a heap between data and code. The caller chain for
`draw_it` runs through `GrUpdateTaskWin`, `GrUpdateTasks`, `GrUpdateScrn`,
`WinMgrSleep` and `WinMgrTask`. The callback can change RBX. The caller
lets the callee pop its two arguments and restores the saved registers
from the stack.

`GrUpdateTaskWin` saves and zeroes the scroll coordinates before calling
`DrawCtrls`. A throw skips the scroll restore. If the window belongs to
the current task or the owner no longer validates, the handler declines
the exception. The outer handler sees `sys_task_being_scrn_updated` still
set and the heap hook sees `throw` release the declined handler.
As in `Adam/Gr/GrScrn.HC::GrUpdateTaskWin`, a valid application's failed
window is hidden and the refresh continues after the diagnostic and
delay. A failure that the window handler declines, such as an
exception in the window manager's own wallpaper, enters the debugger
from `GrUpdateTasks` with `Exception in WinMgr`. Continuing from the
debugger returns the exception to the window manager's handler and
drops the failed refresh. The handler also ends an active border drag,
as leaving the nested drag loop does in `Adam/WinMgr.HC::WinMgrTask`.
It discards a pending document release and drops the saved grab target.
If Ctrl and the mouse button are still held, the next grab starts from
the window's current scroll offsets.
`TaskEnd` in `Kernel/KTask.UCPP` defers
deletion while the window manager uses that task and schedules the
task's end callback before teardown.

## Screen composition and VGA

`Adam/Gr/GrScrn.UCPP` builds the text background and glyph layer in
`gr.dc2`, then overlays nontransparent pixels from `gr.dc`.
`Kernel/FontStd.UCPP` and `Kernel/FontCyrillic.UCPP` preserve Terry A.
Davis's two 256-glyph fonts from the corresponding HolyC sources.
`SysGrInit` in `Kernel/KMain.UCPP` initializes `CTextGlbls`, the VGA
aliases, border characters and raw-screen buffer. `CtrlAltF` in
`Kernel/KeyDev.UCPP` exchanges the active and auxiliary fonts.
`CtrlAltCBSet` registers the F shortcut in the keyboard callback table.

`RawPutChar` in `Kernel/Display.UCPP` follows `Kernel/Display.HC`. It
handles the raw cursor, dollar commands, control characters, and
scrolling. The graphics path writes the standard 8×8 glyphs to all four
VGA planes and to the raw screen cache. The text path writes character
and attribute pairs. Backspace at cell zero keeps the cursor within
the screen buffer. `KDRawPutKey` and `KDRawPutS` route raw output from
`Kernel/KeyDev.UCPP` to the display and keep the serial mirror for boot
logs. Normal output continues through DolDoc. `VGAFlush` asks the
window manager to redraw when raw mode ends.

`Kernel/KDbg.UCPP` follows `Kernel/KDbg.HC` for `RawPrint`, `RawD`, and
`RawDm`. The timed reports temporarily turn on raw output, clear the
input filter, and restore both settings and the interrupt state.
`TaskRegAddr` maps x86 register numbers to saved `CTask` fields.
`Dr` prints the saved register set. `RawDr` adds the symbol,
disassembly, and border in the right half of the raw screen. The
native panel checks that the instruction bytes are mapped before
calling the compiler module's `Ui` through a HolyC stack adapter.
`TextLenAttrStr` in `Adam/Gr/GrTextBase.asm` clips packed character
and attribute cells. `TextPrint` in `GrTextBase.UCPP` formats through
the native variadic bridge and uses the clipped text-layer writer.
The typed memory fills in `Kernel/KUtils.asm` use the reference
`REP STOSB/W/D/Q` sequences and return the end pointer. The native
compiler exposes their typed signatures and packed text attribute
constants. `Adam/DolDoc/DocRecalcLib.UCPP` implements the cursor,
cursor highlighting, and scrollbar flag setters and returns the
previous visibility state. The compiler also exposes the task's
window width and height used by the original `CharDemo.HC` and
`Maze.HC`. These demos run their own HolyC code and draw callbacks;
the host driver supplies keyboard and mouse input, not game logic.
The distribution includes Terry A. Davis's original `Demo/Games/RainDrops.HC`
from the pinned TempleOS tree (blob `10ba418ea351faa1c09370de433d3fdf54a4bff1`).
Its draw callback tests the two gates through the `U32 down_bitmap[8]`
field in `CKbdStateGlbls` and copies the frame with an opaque `GrBlot`.
`make test-raindrops` holds and releases each gate key, restarts the game,
samples moving drops and checks the HolyC prompt after exit. The same
driver accepts the stock DVD with `--raindrops-reference`.
The distribution also includes Terry A. Davis's original
`Demo/Templates/Game1.HC` and `Demo/Games/CircleTrace.HC`.
`make test-game-template test-circle-trace` exercises the original
song and animation tasks, menu stack, keyboard and mouse input,
draw callbacks, window updates, and restoration of task settings.
The CircleTrace test waits for `BlkDevAdd` to finish before saving
the original registry pointer. It checks the command echo before
submitting each registry command. After tracing the circle, it reads
the score from the compressed registry file on the RAM disk and checks
that cleanup restores the original pointer. The driver accepts the stock DVD with
`--game-template-reference` and `--circle-trace-reference`.
The original `Demo/Games/Collision.HC` and `Demo/Games/Whap.HC` are
also distributed unchanged. Collision exercises fixed-point animation;
Whap runs its original linked mass and spring system and accepts mouse
input. Both tests verify the original task state after exit. Whap needs
`sqrt2` from `Kernel/KernelA.HH`; the bootstrap compiler now also defines
the other missing floating-point constants from that header with their
original binary64 bit patterns, including the infinity character alias.
The tests accept the stock DVD with `--game-collision-reference` and
`--whap-reference`.
The distribution also includes the original `Demo/Games/Halogen.HC` and
`Demo/Games/TheDead.HC`, expanded without modification from the pinned
TempleOS DVD. Halogen's Git copy has CRLF line endings. TheDead's Git copy
is 76 bytes shorter than the DVD file and its embedded sprite records
are incomplete. The DVD copies have SHA-256 values
`33474f3b6f933f430dca7d67439e9b467547bba665a5d8f9dd59c3235d5d90b5` and
`b5b99d2d1509d0d4519a25dd13cf82cf528b88c8315f9b2c293c49c403efeadb`.
`make test-halogen test-the-dead` checks acceleration, steering, movement,
firing, enemy creation, frame updates and restoration of the original task
state. The corresponding `-reference` modes run the games from the stock DVD.
The distribution includes Terry A. Davis's original Span application in
`Apps/Span`, with all eight files expanded byte-for-byte from the pinned
TempleOS DVD. Its source includes the original bridge editor, ODE solver
callbacks, materials, and packed bridge serialization. The `test-span`
and `--span-reference` lifecycle tests construct a bridge through mouse
and keyboard input, save and reopen its data on a writable RedSea RAM
disk, run and pause the simulation, and verify restoration of the task
and terminal state. See [Span provenance](Span.md) for the source hashes.
The distribution also includes Terry A. Davis's original BigGuns, FlapBat
and TreeCheckers games, expanded unchanged from the pinned TempleOS DVD.
Their respective source SHA-256 values are
`d03a46547f643b5b0b02de2172932a7f3a93f6951fe9125e3a92342185c7c1b4`,
`b0000d22e8870f7be275f60e9ce98de724582aad3cc0ab5b9dba786ea84e8ad4`, and
`4dd9e4f5f4426b6b45d8c9ce51f18ecc9aef33969860d4cf8f1f3941af72c439`.
`make test-big-guns test-flap-bat test-tree-checkers` checks the moving
projectile and recoil, animation and wing controls, and a mouse-controlled
board turn, respectively. All three verify frame updates and restoration of
task state and terminal execution after exit. FlapBat uses a writable RAM
disk for its score registry. The corresponding `-reference` test modes
run the same lifecycle checks on the original DVD.
The original DunGen, CastleFrankenstein and BlackDiamond game payloads
are expanded unchanged from the pinned DVD. Their source SHA-256 values
are respectively `eca0cf31068a93d0570683ac16673f7f0d6bb6c8a97b18070d4f706948bd7e28`,
`2eb19bbf98230d18dfafd109e96c350be602a909de25df05ef50d4a5b22d8dc2`, and
`78534f1bf2d7e174986405db301c74b11c44c54b15d0bf0299d9631e7127e37e`.
`make test-dun-gen test-castle-frankenstein test-black-diamond` and their
stock reference modes check the two map rasters, initial monster counts,
movement, attack mode, rotation and restart, or downhill scrolling,
steering and seeded obstacle order. They verify world rendering in VGA,
score-registry writes on a RAM disk and restoration of task state on exit.
The remaining original applications KeepAway, Titanium and X-Caliber
are distributed with their ten unchanged files expanded from the pinned
TempleOS DVD. The main source SHA-256 values are respectively
`94eeb6d87f66cafb29fa32627df6e8f9fbed62f77ae6dcd55006d820ace4e025`,
`d1832e5a5f984528d9f87ec19aee4af8927ea23bf2f063e86f67b7fa0a426231`, and
`fd7c92aa35481075188a24c9222420739adf491fcfb54823eabfbe4e3410bd32`.
X-Caliber's `XCCtrls.HC` has SHA-256
`9248a6ac5f505c5d049f0e93a5e609266218a05b8163be9f71a92cd75f297a13`.
Terry A. Davis's [original `Misc/OSTestSuite.HC`](OSTestSuite.md) supplies the input sequences for
`make test-keep-away test-titanium test-x-caliber` and their stock reference
modes. The tests launch the original `Run.HC` files, check mouse motion and
jumping, firing while steering, and the shot panel, thrust and firing,
respectively. They verify score registry writes on a RAM disk and restoration
of the original task's callbacks, menus, controls and ODE queue after exit.
The distribution includes Terry A. Davis's original Strut application
(`Apps/Strut/{Load,Run,Strut}.HC`) and the Zing and ElephantWalk games.
Their files are byte-for-byte expansions from the pinned TempleOS DVD.
Strut's main file retains eight hard-space bytes that the Git snapshot
replaces with spaces. Zing retains four additional embedded sprite bytes.
The source SHA-256 values for the three main files are
`497232d6e9059dc72f11b987953ea8f9a0f5efac7ffbf847a768748f2e2af0dc`,
`1557a3c48635a2dfd746708af35a045a7406949ade38902be8f05ffa777469fe`, and
`e68378015b665e9cea44e30feacd10bc5f353ee97bef943d94d772dee64f008d`,
respectively. The unmodified applications retain their original sprite
records.

`make test-strut test-zing test-elephant-walk` verifies ship editing,
mass and spring queues, play/edit transitions, arrow velocity and queue
cleanup, and keyboard movement of the embedded elephant sprite.
ElephantWalk also checks three fixed seeded raster poses against the
stock DVD, including a depth-buffer-backed device context. The live
movement check waits for a complete sprite and measures its centroid,
so a partially drawn or rotated frame does not count as movement.
The driver checks the task's callbacks, control queue, ODE queue and
settings after exit. Reference runs use the same modes with `-reference`
on the pinned stock DVD.
The bootstrap puts its first status line in
`gr.text_base`. `GrUpdateScrn` calls `gr.fp_final_scrn_update` on an
on-top alias of the composite. `WinFinalUpdate` invokes `DrawMs` before
packing the frame. Cursor callbacks receive their original HolyC stack
arguments. The HolyC entry creates the alias even when the hook is
empty. A throw from the hook skips `DCDel` and presentation, as in
`Adam/Gr/GrScrn.HC`. [ScreenFrames.HC](../Linux/Fixtures/ScreenFrames.HC)
checks both return paths and frees the alias after catching the throw.

The running window manager uses this same path. As in
`Adam/WinMgr.HC::WinMgrTask`, its outer handler beeps and restarts
without publishing the failed refresh.
The compiler attaches the HolyC signatures to the callback
slots. Terry A. Davis's unchanged `Demo/Graphics/Grid.HC` saves and
replaces the cursor callback through its original typed declaration.
The presenter reads the VGA run-level flag again after this callback,
as in `Adam/Gr/GrScrn.HC::GrUpdateScrn`. A hook can switch the output to
text mode for the current frame. The text-mode presenter samples blink
at presentation time, and the graphics background and foreground each
sample it when their layer is drawn.

`GrScrn.UCPP::GrUpdateTextModeText` takes the pending flush once and
passes the live text, cache and VGA pointers to `GrAsm.asm`. The cell loop
shares the selection, inversion and blink operations with the background
and foreground loops. As in `Adam/Gr/GrScrn.HC::GrUpdateTextModeText`, the
text path clears bit 15 after applying the attributes. It writes the cache
before the video word, even when a caller redirects video into RAM.
See [VGA scanline checks](VGAScanlines.md) for the VMware comparison.

`Adam/Win.UCPP` translates `DrawWinGrid`, `WinGrid`, and `CtrlAltG`
from `Adam/Win.HC`. `WinFinalUpdate` draws the grid and coordinates
before the progress bars, menu, and pointer. The grid form edits the
shared `ms_grid` record through `PopUpForm` and restores its saved
settings on cancel. The shifted shortcut calls `GridInit`.
Applying or resetting the grid rescales the mouse's three prescale
coordinates by the old speed divided by the new speed.
`Compiler/AdamRecords.UCPP` supplies the field formats from `CGridGlbls`
in `Kernel/KernelA.HH` to the native compiler.

`Adam/Win.asm` contains the HolyC adapters for `Adam/Win.HC`. The window
calls share register restores by argument count using the same NASM macro
as `Kernel/KUtils.asm`. `DrawMs`, `WinFinalUpdate` and `WinMsUpdate` keep
their returns inline. `DrawMs` assigns all 32 bits of the XOR color before
calling the cursor routine. Leaving the upper half intact would carry
dithering flags from the previous drawing operation into that callback.
The final update draws progress bars on the supplied bitmap even when the
presenter will use text mode.

The window manager uses the value of `Pow10I64(-2)` from
`Kernel/KMathB.HC` when translating two-place decimal literals from
`Adam/Win.HC` and `Adam/WinMgr.HC`. The scales in `WinMsUpdate`,
`WinCalcIdles` and `WinMgrSleep` follow `Compiler/Lex.HC` and round at
compile time. `make test-window-overlays` checks the raw speed and idle
values, window order, cursor callbacks and text attributes. It captures
four 640 by 480 bitmaps for the bars, grid, combined overlays and text-mode
update. Run the same fixture on the stock DVD with
`TestBoot --window-overlays-reference`.

`GrAsm.asm::GrUpdateTextBGRow` decodes background attributes in the
packed text cell. At the desktop's 640-byte stride it writes the eight
scanlines with fixed offsets. Other strides use the reference's pointer
increments. Both paths keep the store order in
`Adam/Gr/GrScrn.HC::GrUpdateTextBG` and use the live `gr.to_8_colors` table.

`GrUpdateTextFG` follows `Adam/Gr/GrScrn.HC` when adding pan offsets
to the TextBase glyph displacement. A carry out of the packed field can
place a glyph 32 rows of pixels lower. The native row renderer draws
the foreground with the existing font and pixel-mask tables. It skips
trailing empty scanlines when the zero mask leaves the background
unchanged. `make test-text-foreground` checks the carry, signed offsets,
clipping, underline, selection, inverse video, and blink against the
stock screen coordinates.

`Adam/Gr/GrScrn.UCPP::DCBlotColor8Cpp` draws the graphics canvas over the
text layer, as in `Adam/Gr/GrScrn.HC`. It skips fully transparent
32-byte spans and copies spans of ordinary palette indices as four
words. In mixed spans, `GrOverlayWord` skips transparent words and reads
the destination only for words containing both transparent and opaque
pixels. The window manager and the HolyC entry share the forward copy
when the destination overlaps a later part of the source.

The distribution includes Terry A. Davis's unmodified
`Demo/Graphics/NetOfDots.HC` from the pinned reference (blob
`0a8e028fdd55882c6eccb1fbdf3f37e4c22cadff`). The original Demo Index
opens this example of drawing into the persistent graphics canvas.
`make test-net-of-dots` checks the complete canvas against the stock
DVD capture, verifies the red pixels on VGA, and checks that a keypress
clears the canvas. It also checks the composited bytes for all 256
possible pixel values.

`DCBlotColor4` in `Adam/Gr/GrAsm.asm` caches eight indexed pixels at a
time and packs their low four bits into VGA planes, following
`Adam/Gr/GrAsm.HC::_DC_BLOT_COLOR4`. A cache hit skips the plane writes.
The scan uses one index for the source word, cache word, and four plane bytes.
It handles an odd first word before processing two words per loop iteration.
On a miss, the native routine treats the eight pixel bytes as rows of a
bit matrix. It transposes the matrix in registers, then writes the low
four bytes in plane order. The two scanline entry
points share one loop so the kernel and its test configurations fit below
the DVD loader at `0x96600`. The screen update can zoom those planes
before copying them to VGA. In
`Adam/Gr/GrScrn.HC::GrUpdateVGAGraphics`, TempleOS writes changed words
one plane at a time. The native screen update groups planes that need the
same 64-pixel pattern at the same address. One VGA map-mask write selects
the planes for each group. The cache scan walks each plane in address order
and compares eight words at a time. If any word differs, the scan copies
the changed words and records their plane bits. If a band is clean, the
update skips building and traversing its lists.
`GrAsm.asm::GrUpdateVGAWords` walks each group. It shares the byte
translation macro with both scanline routines. The macro reads the live
`rev_bits_table` eight times, as in `GrAsm.HC::_GR_UPDATE_LINE64`.
Separate registers hold the input and translated bytes so each index
can advance independently of the previous table read.
[Scanline tests](VGAScanlines.md) cover aliases and custom tables. The final
map mask selects plane 3. On the hardware aperture, the assembly packs
adjacent changed words into runs of up to 512 bytes for `REP MOVSQ`.
A lone word takes one store from R8, as in `GrAsm.HC` with RAX.
`GrUpdateVGAFlushPlane` copies every word on a forced flush, including
cache hits. A byte table that can observe writes to the cache or aperture
uses the original word order through `GrUpdateLine64` and
`GrUpdateLine64FlushCache`.
The flush consumes the image-cache flag and selects the plane mask in the
sequencer, as in `Adam/Gr/GrScrn.HC::GrUpdateVGAGraphics`. The graphics
controller retains its index, enable set/reset, data rotate, and bit mask.
The redirected VGA probe checks those registers across a forced flush.

For the grouped hardware path, one 16-bit write to the VGA sequencer
sets register 2 in the low byte and the map mask in the high byte.
This saves one port instruction per selection. A flush or redirected
framebuffer still uses the original pair of byte writes. In
`Adam/Gr/GrAsm.HC::_DC_BLOT_COLOR4`, each unchanged word skips all four
plane stores. The NASM loop checks four successive words together and
enters the converter at the first difference. It loads subsequent words
after the preceding writes so overlapping buffers retain forward order.
`make test-color-planes` compares the entire allocation with a scalar
implementation for every combination of changed words, including short
prefixes and unaligned buffers.

`GrUpdateVGAGraphics` takes the destination from `text.vga_alias`, as
TempleOS does. Grouped writes require the standard 640 by 480 display,
the hardware aperture, and disjoint
RAM buffers entirely between the legacy VGA window and the uncached device
window. Buffers that touch the physical VGA aperture use plane order because
the map mask also controls writes through that address. A redirected
RAM destination receives each plane in order because RAM does not apply
the VGA map mask. Overlapping buffers
also use plane order so each plane sees the preceding plane's cache writes.
The zoom test checks a redirected full flush, colliding delta writes from
two planes, and an unchanged word.

`make test-raw-vga` checks the aperture and the image cache for all 15
nonempty map masks, mixed plane data, and a forced repaint. The overlap
probe checks all four plane writes after one update at a band boundary.
A second probe maps the cache through the uncached window from
`Kernel/Mem/MemPhysical.HC::UncachedAliasAlloc` and checks the same words.
`VGAApertureProbe.HC` places the image cache at the physical VGA aperture.
It reads each VGA plane back to verify that earlier cache writes did not
spill into planes the reference would select later.
To measure window movement, run
`build/Linux/TestBoot --window-drag qemu-system-x86_64 build/unholyos.iso build/window-drag`.
Use `--window-drag-reference` with the stock DVD for the same keyboard
and mouse input. The test reports completed window updates per second,
sampled guest FPS, and the distance the window moved in text columns.

`WinMgrTask` schedules refreshes at the reference 1001/30000-second
period using rational jiffy deadlines. It has its own task and stack.
The manager owns the persistent screen context's window geometry.
`DrawStdMs` calls `GrArrow3` with the reference cursor angle and pen
width. `DrawWaitMs` follows `Adam/Gr/GrComposites.HC`. It draws the thick
light-red outline and the red overlay, then restores the pen and color.
`make test-wait-cursor` calls it directly and through `gr.fp_draw_ms`.
In VGA text mode the bootstrap inverts the cursor cell while encoding the frame so the stored text
attribute stays stable between refreshes.

Adam uses `Adam/Gr/GrScrn.UCPP` and its HolyC entry points in
`GrScrn.asm` for the screen routines. `GrScaleZoom` updates the mouse
scale and offset on all three axes. The compiler opens Terry A. Davis's
original `GrScrn.HC` for help and preserves the private declarations.
The original startup image still compiles that file from the boot media.
After loading the graphics sources,
`GrEnd.UCPP` registers `CtrlAltZ` to double the scale, or halve it with
Shift, and `CtrlAltS` to copy a screenshot. The compiler supplies the
three native function declarations and links their help to the original
`GrEnd.HC`, which remains on the media for the original startup image.
`DCBlotColor8` uses the same drawing path for disjoint images and copies
forward byte by byte when writes can feed back into the source.
`GrZoomInScrn` follows the plane layout and padding in
`Adam/Gr/GrScrn.HC`. The assembly loop writes pairs of adjacent slices
from the selected zoom table, then duplicates the scanline when the source,
table and destination allow it. If the output can change the source or
table, the routine reads each row again and writes one slice at a time.
This preserves the read order in Terry A. Davis's `GrZoomInScrn`. The HolyC
compiler exposes `GR_SCRN_ZOOM_MAX` and `gr.scrn_zoom_tables` with the
stock array dimension and 256-byte slice layout. `make test-zoom-planes`
checks the tables and every VGA pixel at 2× through 8×.

In `GrUpdateTextBG` and `GrUpdateTextFG`, the next text row starts
seven scanline strides plus 640 bytes after the previous one. With a
wider device context, that differs from eight full strides. A negative
vertical pan skips one stride of input cells before the normal 80-cell
walk. The bottom clear ends at the nominal text grid boundary.
[GrLayoutProbe.HC](../Linux/Fixtures/GrLayoutProbe.HC) compares a
648-pixel context, signed panning, hidden edges, changed mask and
color tables and overlapping zoom buffers with the original DVD.
Run `test-adam-startup` or use
`--gr-text-composition-reference` with the stock DVD.

`CtrlAltS` spawns the native `Scrn2Clip` task, which captures the zoomed
screen and replaces the DolDoc clipboard with one bitmap sprite.
`make test-doc-clipboard` drives
the PS/2 chords for both directions of zoom and for screen capture. It
checks the mouse scale, the captured color strip, and the pasted sprite.

`Adam/WinMgr.UCPP` implements Ctrl grab scrolling from `WinMgrTask` in
`Adam/WinMgr.HC`. It captures the eligible window at the pointer,
snaps horizontal and vertical drag offsets to eight pixels, and resets
all three offsets on Ctrl-right. The selected task may be the desktop
if its `WIF_SELF_GRAB_SCROLL` flag is clear. The window manager applies the offsets
before drawing the next frame. `WinScrollNull` and `WinScrollRestore`
in `Adam/Win.UCPP` expose the reference HolyC ABI and keep the border
document in place during a pan. The visible AutoComplete pane, including its
border, ends an open grab and blocks a new one. A left drag already in progress
keeps its original window until release, following the inner loop in
`Adam/WinMgr.HC::WinMgrTask`. `make test-window-grab` drives these transitions
on the distribution DVD. It waits for the guest to finish setting up
the pane before pressing Ctrl so buffered keystrokes cannot open a dialog.
The same runner accepts `--window-grab-reference`
with the stock TempleOS DVD.

`Adam/Menu.UCPP` follows the allocation and drawing code in `Adam/Menu.HC`.
`Adam/MenuParse.UCPP` keeps `MenuNewSub` in the compiler module with the
HolyC lexer and expression evaluator. A direct call starts at the current
token, reads one entry with its children and leaves the next token for the
caller. `MenuNew` reads the whole list. `MenuDelSub` frees the selected
entry and its children, leaving its siblings intact. The adapters in
`Adam/Menu.asm` also expose `MenuTask`, `MenuEntryWidth` and `DrawMenu`
to HolyC. Menu files still use lexical includes.

As in Terry A. Davis's `Adam/Menu.HC`, the parser uses `Lex` and
`Compiler/PrsExp.HC::LexExpressionI64` for each supplied argument.
`MenuNew` keeps its compiler control off the task queue. A callback in a
menu expression or a `#exe` block therefore sees the caller's compiler
in `Fs->last_cc`, even when the callback creates another menu.
`Linux/Fixtures/MenuArgProbe.HC` checks the queue during evaluation,
the order of nested calls, fractional and 64-bit values, omitted fields
and the next token after a single command.

The kernel owns the menu records. `CMenu` and
`CMenuEntry` keep the reference record layouts and `CTask.cur_menu`
points to the top of the menu stack. A throw while evaluating a menu
argument keeps its original tag, including zero. The private compiler
entry `MenuParseCpp` takes the compiler control, target task, first entry
slot and a reference to `CMenuParse`. The record holds the caller, the
`MenuNewSub` address and a pointer to `CMenuSource`. A null pointer asks
for a single entry. For a whole list, `CmpCtrlNew` and the first `Lex`
run before `MenuNew` allocates the menu. Each level calls `MenuNewSub`
on the HolyC stack. An expression can walk back through the parent
entries to `MenuNew`, `MenuFile` and either push routine. The kernel
binds `__unholyos_sysv.MenuParseSrc` at offset 264.

`MenuEntryFind` takes two copies of the path and calls `StrFirstRem`
and `MenuSubEntryFind` for each component, as in `Adam/Menu.HC`. An empty
path returns the menu header. `MenuPop` restores the previous menu before
`MenuDel` frees the entries.

A HolyC call propagates an exception directly to the caller. As in
`Adam/Menu.HC`, a failed parse can leave a partial menu and compiler
allocations on the task heap. The native startup path uses
`Adam/MenuParse.asm` to catch the exception, unwind the stream and code
queues, free the partial menu and rethrow the original tag.
`ZeroTagProbe.HC` checks `MenuNew` and `MenuNewSub` and then parses a
valid command. Menu syntax errors throw the `Compiler` exception.
`LexExceptReport` follows the source-position report
in `Compiler/CExcept.HC`. It prints the token, file link and source line,
and passes the location to `FixSet` even during boot. The linked
`LexExcept` path records the location before startup releases the lexer context.
If loading Adam fails, the debugger keeps this one link. The rollback
report excludes its allocation from the private source table totals.
The malformed `TaskRep.HC` test checks the retained filename and line as
well as zero remaining code and data bytes from the failed load.

`PrsStmtNative.UCPP` and `PrsExpNative.UCPP` pass parser errors through the same source
report in `LexStmt2Bin`. The expression error report follows the token
diagnostic when the original `PrsExpression` would find the operator stack
still populated. `CmpJoin` repeats the source position and `Cmp` returns
the number of errors. On a parser failure the HolyC `ExeFile` removes
the child compiler and returns zero. `ExeFile2` propagates `Compiler`
with the child still on the queue. Boot failures print
the source position while the startup namespace can still roll back.
Boot-phase debugger entry and warnings from partially declared functions
remain pending.

`Compiler/PrsStmtNative.UCPP` reports missing global declaration terminators as
`PrsStmt.HC::PrsGlblVarLst` does. It also reports the expected delimiters
and keywords for conditional, loop, switch, and catch statements.
`Compiler/PrsVar.UCPP` follows `PrsVar.HC` for negative array bounds, missing
closing brackets, and aggregate initializer braces. The original
`Demo/GlblVars.HC` is included byte for byte from the pinned tree.
TempleOS reads its omitted first array bound as zero and reports a
missing semicolon at the first nested initializer. The
`test-statement-diagnostics` target checks this case and the callers,
colors, message, token, source link and line for malformed declarations
and statements. It also checks the warning for the unused array in
`SDVec` before the demo runs.
For a duplicate label the diagnostic points to the repeated name. For a
missing colon it points to the token after the name.

`Compiler/PrsExpNative.UCPP` follows `PrsExp.HC::PrsFunCall` for missing
argument separators. After the first variadic value, a comma starts
another argument. Any other token ends the list, so `Print(0,1 4);`
reports a missing closing parenthesis at `INT:4`. The desktop test
checks the follow-up parse error on calls as well. The startup probe
checks the first diagnostic and symbol rollback for malformed calls,
function pointer declarations and array parameters. The declaration
messages come from `PrsVar.HC::PrsType`, `PrsArrayDims` and `PrsVarLst`.

`Adam/WinMgr.UCPP` follows `WinKeyNavMenu` and the mouse menu loop in
`Adam/WinMgr.HC`. Mouse selection starts at the screen's top edge.
The GUI key opens keyboard selection, the arrow keys position the
highlight, and releasing the GUI key sends the highlighted command
to the focused task. UnholyOS tracks that virtual cursor during
drawing so the input pump can keep sampling the physical mouse.

## Wallpaper progress bars

`Kernel/KStart32.asm` holds the four contiguous 80-byte `CProgress`
records declared by `Kernel/KernelA.HH`. The zero-initialized storage is
in the kernel BSS. The `SYS_PROGRESS*` labels and the typed HolyC
`progress*` globals address the same fields as `sys_progresses`.
The C++ view stores `t0` and `tf` as IEEE-754 bits for the freestanding
floating-point helpers. HolyC sees both fields as `F64`.

`Adam/Win.UCPP` follows `DrawProgressBars` and `WinFinalUpdate` from
`Adam/Win.HC`. The bars draw before the menu and mouse. Adam installs
`ProgressBarsRegTf` in its own namespace from `Adam/WinRegistry.UCPP`.
The loaded module carries the writer to keep the DVD kernel within its
boot limit. The timer check uses the stored bits, so a negative-zero
start time still records elapsed time.

`Kernel/KMisc.asm::ProgressBarsRstHC` resolves the writer in the caller's
hash table through `CallExtStr` before clearing the four records. Dictionary
installation uses the first bar through `ACProgressTask`.

## DolDoc and plain-text conversion

`Adam/DolDoc/DocPutSExtras.UCPP` exposes `DocPrintPartial` and
`DocPrintAtomic` from `DocPutS.HC`. The loaded module carries the
formatter, and `DocPutS.UCPP` routes terminal output to it after DolDoc
initialization. Partial output retains unfinished DolDoc commands
between calls, including when the task prints to its output document.
It sends control characters through the key handler and inserts runs
of printable text together. Atomic output recalculates the document
while holding its lock and restores the caller's cursor flag.
`make test-doc-print` checks these paths in the shell.
`make test-doc-callbacks` also checks the AOT imports.

`DocPutS.HC` temporarily replaces the closing dollar with a zero byte.
A HolyC expression can see the shorter string in its caller's frame.
`DocPutS.UCPP` restores the dollar after parsing and passes a separate
copy without cursor bytes to `PrsDollarCmd`. The native file reader
carries the text length and parent document through private entries
that share the public return sites. This keeps a binary attachment out
of the command text and preserves the path for nested files.

`DocPrintAtomic` and `EdCharIns` call the variadic `DocPrint` with
`"%s"` and one argument. Their caller reclaims the arguments.
`DocPutKey` and `DocPrintPartial` save the native callee-saved registers
before entering a user hook, which pops its own arguments. The key
device hooks in `MakeDoc.HC` enter through the same public functions.

`Adam/DolDoc/DocPutKey.UCPP` follows the lock and scheduling order in
`Adam/DolDoc/DocPutKey.HC::DocPutKey`. The user hook runs before the
document lock. A nonzero return consumes the key. The stock guest also
consumes a test callback's I64 result of 0x100 through the Bool slot.
The handler captures undo state and dispatches under the same lock.
Commands that open the file picker, AutoComplete help or a widget editor
temporarily release it. The handler drops only its own lock before yielding
and skips that yield for `DOCF_DONT_SWAP_OUT`.

The scan-code switch reads all eight low bits. The raw E0 prefix in bit
seven distinguishes a supplied code from a mapped cursor key. The key-up
flag in bit eight leaves that byte intact. These rules apply to direct
HolyC calls as well as keys passed in by the editor.

`Adam/Opt/Utils/ToDolDoc.UCPP` follows Terry A. Davis's `ToDolDoc.HC`.
It opens each selected file as plain text and writes it back with doubled
dollar signs so the DolDoc parser will display them literally. The file
mask recurses by default and accepts the reference's file utility flags.
`ToDolDocProbe.HC` checks the saved bytes, including tabs, repeated
conversion, recursion flags, and compressed files. The GCC and Clang
builds matched the pinned TempleOS result in QEMU 8.2.2.

`Adam/Opt/Utils/ToTXT.UCPP` follows `Adam/Opt/Utils/ToTXT.HC` by Terry
A. Davis. `Doc2TXT` walks the recalculated entry coordinates. It
expands tabs to eight-column stops, transliterates six CP437 symbols,
and omits HTML and sprite payloads. `ToTXT` applies the requested wrap
width, restores the caller's task settings, and writes the converted
document. It stops if the output path exceeds the filename field.
The three conversion commands are loaded from `Compiler.BIN` before
Adam starts. Their HolyC entries live beside each implementation, so
the low-memory boot image only supplies their shared file and document
services.

`make test-doc-to-txt` runs the same HolyC probe used on the pinned
TempleOS disc. The probe checks saved bytes for empty documents, tabs,
blank lines, extended characters, literal dollars, link text, and
inline HTML. It also checks default filename extensions, an explicit
output path, eight-column wrapping, and restoration of the window width.

The distribution includes Terry A. Davis's original `Data.HC`,
`DefineStr.HC`, `FileRead.HC`, `TextDemo.HC`, and `TreeDemo.HC` under
`Demo/DolDoc/`. `make test-doldoc-demos` verifies the packaged bytes and
runs each program through the HolyC terminal. The probe checks define
substitution, the text and attribute cells from both markup spellings in
`TextDemo.HC`, and the parsed and plain-text profiles
of `Doc/Welcome.DD`. It expands the generated tree to reveal a file from
a RAM disk and observes the variable that backs the live data field.
The runner's `--doldoc-demos-reference` mode executes the original programs
from a TempleOS DVD under the same QEMU machine, CPU, and memory settings.

## DolDoc windows

`Adam/Gr/GrInitB.UCPP` follows `WinZBufFill` and `WinZBufUpdate` to
assign depth in task queue order and track which windows remain visible.
The bootstrap keeps its depth buffer empty until the first window update.
Each visible window fills its own rows of the depth buffer. Cells outside
every visible window retain their previous depth, as in
`Adam/Gr/GrInitB.HC:WinZBufUpdate`. The usual full-screen window manager
covers those cells on the next update. HolyC can inspect and modify
`gr.highest_uncovered` and `gr.win_uncovered_bitmap`. The C++ clear is
bounded by the bitmap's 8,192 bytes when the highest depth reaches 65,535.
The scan reads four 16-bit depths at once. If the next four repeat the same
pattern, their visibility bits are already set. `WindowCoverageProbe.HC`
checks the resulting bitmap for repeated groups, four distinct depths,
and depths 0, 65,534 and 65,535. It also checks which bytes are cleared
and how the top and covered windows clip pixels.

The distribution includes Terry A. Davis's original
`Demo/Graphics/WinZBuf.HC` (blob `f2a2ba1203c2586e7b9db697d13199d3cbba929c`).
It draws one pixel per character cell using the low four bits of its depth.
The QEMU test compares all 4,800 pixels with the live depth buffer, drags
the title bar, checks the new map, and exits to the terminal.

`Demo/Graphics/PanText.HC` is Terry A. Davis's original HolyC demo
(blob `c6b4bd40d9744c6f3288026476305f01aa9e8768`). The existing Demo Index
link opens it from the distribution. `make test-pan-text` runs the file
from the DVD and checks both pan axes and the restored text origin.

The distribution also includes Terry A. Davis's `Demo/Graphics/Palette.HC`
(blob `a337ad2be3be7a078db47289b2e82ec3408f21e3`) at its Demo Index path.
`make test-palette-demo` checks the grayscale and yellow VGA stages and
the palette restored by `SettingsPop`.

The DVD includes Terry A. Davis's `Demo/Graphics/Grid.HC` (blob
`b9e7197e39d41d4abda346aa7710c5c5e09720b2`) and `Demo/Graphics/Lines.HC`
(blob `003bea3ddc909b567b4efb6d1c6aa58f0b48b411`) at their Demo Index
paths. The distribution tests check Grid's cursor and snap spacing
and Lines' drawing, cleanup, and return to the prompt.

The distribution includes Terry A. Davis's `Demo/Graphics/Transform.HC`
(blob `aa1f4070762cc1723ea836f24d06654493605a5b`), including its embedded
tree sprite. The test seeds the demo, compares the initial and tilted
tree positions with the pinned guest, and checks that Escape restores
the control list and draw callback. It checks one and four vCPUs.

The DVD includes Terry A. Davis's `Demo/Graphics/Shadow.HC` and
`Demo/Graphics/CharAnimation.HC` at their Demo Index paths. Shadow uses
the bytes decompressed from `Shadow.HC.Z` on the stock TempleOS 5.03 DVD
(blob `18944ef938c4ed98de8a4007b44129edf4e90adf`). The pinned Git blob
(`aef853f9959396486907a2ce73e8e8ebebfbc333`) is missing five bytes
inside the embedded mesh. CharAnimation matches the stock DVD and
the pinned Git blob (`fb4a73a20c84d3fcd308bf7cc1634c5a07276614`).

`make test-shadow-demo` checks the lit mesh, the moving shadow, and the
restored draw callback on Escape. `make test-char-animation` checks all
four animated space glyphs, draws one through the VGA text layer, and
checks that ending the Animate task restores the original font. The
`--shadow-demo-reference` and `--char-animation-reference` modes run
the same checks on the stock DVD.

The DVD includes Terry A. Davis's `Demo/Graphics/FontEd.HC` at its Demo
Index path. Its 3,351 bytes match the pinned Git blob
(`f5b071901873c86614db2cf8c8f9a187bc3f3ba8`).
`Adam/DolDoc/DocFile.UCPP::DocWriteCpp` opens the `CEdFileName` form when
prompted and returns without writing on cancellation, following
`Adam/DolDoc/DocFile.HC::DocWrite`. The native filename form also
serves the copy and move commands in `Adam/DolDoc/DocTerm.UCPP`.

`make test-font-editor` opens the unmodified program, paints and erases
a glyph through VGA, and checks the output of Save As on a guest RAM
disk. The `--font-editor-reference` mode runs the same checks on the
stock DVD.

The DVD includes Terry A. Davis's `Demo/Graphics/WallPaperFish.HC` at
its Demo Index path. The build uses the 6,512 bytes expanded from
`WallPaperFish.HC.Z` on the stock TempleOS 5.03 DVD (blob
`0d7240dc24776be1564922725848be6e1652634e`). The pinned Git blob
`3c017f77cc0ac641991b2893e52bb62b8dddd361` omits a byte at the start of
the fifth sprite's DolDoc binary record. `make test-wallpaper-fish`
loads the demo in Adam, checks its sprite frames and motion, and restores
the previous wallpaper callback.

The DVD includes Terry A. Davis's `Demo/Graphics/WallPaperCtrl.HC`
(pinned blob `35cc02968e48c16069c1b4487cb69ade84108b9c`). Its sliders
attach to the window manager's control list when Adam runs the program.
`make test-wallpaper-ctrl` checks that a foreground window blocks the
wallpaper click, an exposed slider captures a drag outside its bounds,
and `SliderDel` removes the control. All 4,340 pixels in the slider panel
match the stock DVD after the two positions are set to 29 and 24.

The DVD includes Terry A. Davis's `Demo/Graphics/Slider.HC` (pinned
blob `5801088d23641ec1fec5b0e6457cf96ff4dfca16`). The interactive test
clicks both sliders, drags the left slider outside its bounds, and checks
the values printed by HolyC and the removal of the control on exit.

The DVD includes Terry A. Davis's original `Demo/Graphics/Cartesian.HC`
(pinned blob `251eeebeb5d92924074b47153b9645d8c3f91e3d`). The demo compiles
the entered expression with `ExePrint` for each point. `make test-cartesian`
plots `x*0.5` in a 400×240 terminal and checks all 307,200 indexed canvas
bytes against a stock DVD capture. It checks the visible axes and line,
then presses Escape and verifies that the canvas is cleared.

The distribution includes Terry A. Davis's unchanged `Demo/Graphics/Life.HC`
(pinned blob `b3c57ae990c61a73d5e355f79237c9c40b6dc78a`).
`Compiler/PrsStmtNative.UCPP` accepts the comma in `I64 cur_dc,;` as
`Compiler/PrsStmt.HC::PrsGlblVarLst` does. `make test-life-demo` runs the
source directly. `make test-life-aot` compiles it with `Cmp`, loads the
result, and runs the same interaction. Both tests draw with the mouse,
observe the cells evolve, and verify that Escape restores the terminal.
The stock DVD comparison uses `ExeFile`. Stock `Cmp` requires explicit
declarations such as `CDC` in its input.

The distribution includes Terry A. Davis's original
`Demo/Graphics/PredatorPrey.HC` (pinned blob
`e5d8efb8eebbd2ec0e13e4704c740d9d280124ce`). `make test-predator-prey`
checks the two visible population trajectories with one and four vCPUs.
It sends a key and waits for the queued trajectories to finish, the plot
to clear, and the HolyC prompt to return.
The stock DVD copy has two nonbreaking spaces in the introduction.
The reference test uploads the pinned source so both guests execute
the same file bytes.

The DVD includes Terry A. Davis's original `Demo/Graphics/Hanoi.HC`
(pinned blob `f120c07af0adea928001514542dd97a23b456e47`) and
`Demo/Graphics/MouseDemo.HC` (pinned blob
`62ddef76dc97aff56b4604ee5357ec273faa7e8a`).
`make test-hanoi test-mouse-demo` checks the packaged source bytes
and runs both demos. Hanoi draws the poles, starts the first two disk
moves, and exits on a keypress. MouseDemo plots at the pointer and
clears its drawing on left click.

The DVD includes Terry A. Davis's original `Demo/Graphics/MathAudioDemo.HC`
(pinned blob `f3bd36afee700116e26ca313a17ff105724429fc`).
`make test-math-audio-demo` advances through all nine plots with keypresses.
It compares the curve color masks in the central 400×155 pixel region
with captures from the stock DVD running the pinned source, then checks
that the terminal accepts another HolyC expression.

The DVD includes Terry A. Davis's original `Demo/Graphics/SunMoon.HC`
(pinned blob `2fbbb6eb7fb9686865dcaf8436ce7f33f23a4c84`).
`make test-sun-moon` checks the sun's red and yellow checkerboard,
the moon's movement and gray dither, and the return to the HolyC prompt.
The runner reports elapsed guest time for the 64-step animation.

The DVD includes Terry A. Davis's original `Demo/Graphics/Balloon.HC` and
`Demo/Graphics/Elephant.HC`. Balloon matches the pinned checkout. Elephant
comes from `Demo/Graphics/Elephant.HC.Z` on the stock TempleOS DVD.
Its expanded SHA-256 is
`adc85a7f295c3eec42a9b158daaaa41d836acebdc1fe032ccad1d130c657e39f`.
Its HolyC text matches the pinned checkout byte-for-byte. The checkout's
binary trailer dropped five bytes and changed eight others. The stock
trailer contains all six sprite records at their recorded lengths.

`make test-vga-sprite-animations` captures Balloon's moving bitmap,
checks Elephant's animated sprite, and verifies that Escape restores
the prior draw callback and song task. The standalone test measures
the window update rate during a two-second Elephant sample.

The DVD includes Terry A. Davis's original `Demo/DateTime.HC`,
Define.HC, Exceptions.HC, NullCase.HC, ParenWarn.HC, RandDemo.HC, and SubSwitch.HC.
The core-language demo test runs these files from the boot DVD. It checks
the date fields, ordered switch output, saved warning text, and the
Spanish prompt with a mixed-case reply. The exception demo runs twice
to check both the inner handler and a rethrow to the outer handler.
The random demo draws both point plots and prints the signed 16-bit
sequences for seeds 1 and 2. The test checks these values and verifies
that reseeding with 1 repeats the first sequence.
Terry A. Davis's original Demo/ScrnCodes.HC draws all 256 character
codes into the text layer. The same DVD test checks every cell and
verifies that dismissing the demo restores the previous draw callback.
The DVD also ships Demo/Print.HC, Demo/MemDemo.HC, and Demo/MsgLoop.HC.
The test checks printed format examples, the heap diagram's three bucket
ranges, and keyboard messages through the exit from the message loop.

The DVD also includes Terry A. Davis's original `Demo/MultiCore/Primes.HC`
(pinned blob `606fec4b5dca43768ef8c975fa66c9c453d4f357`).
`make test-primes` checks all four runs in the source, including the
multicore runs on four vCPUs. It checks the worker counts, prime counts,
and last prime below one million after the queued jobs return.

The DVD includes Terry A. Davis's original `Demo/MultiCore/MPPrint.HC`
(pinned blob `5a2407d973d973175c2a23b72af31622d41602e8`).
The multicore test runs the demo from the DVD on one, two, and four vCPUs.
It waits for each Seth queue to finish the demo's jobs before counting
all 1,000 writes and checking the count for each CPU in the shared DolDoc.

The DVD includes Terry A. Davis's unmodified `Demo/MultiCore/MPRadix.HC`
(pinned blob `21e7103b4029c9cfeed25cb258fd78051ee46d41`). `make test-mp-radix`
runs its three million-record sorts with four vCPUs and compares each
128-byte dump with the stock DVD's output after `Seed(1)`. A separate
HolyC caller checks the pivot addresses passed to the eight- and sixteen-byte
record comparators.

The original `Demo/MultiCore/MPAdd.HC` and `Palindrome.HC` are on the
DVD. The multicore demo tests check addition results and the benchmark
grid, then compare the original Bible's palindrome records per worker
with the pinned TempleOS output.

`Demo/MagicPairs.HC` and `Demo/Templates/MultiCore1.HC` are included
unchanged. The range test checks spawned worker totals and the factor
pairs returned by queued jobs on one and four vCPUs.

The DVD includes Terry A. Davis's original `Demo/Graphics/PoleZeros.HC`
(pinned blob `7082eff22197bb697c0c7ad893420741b1e5390f`).
`make test-pole-zeros` checks the indexed canvas against stock DVD captures
with one and four vCPUs. It opens the demo, holds and releases the right
mouse button to switch between phase and magnitude, and drags a zero
with the left button. It also checks that red plot pixels reach VGA and
Escape clears the plot and returns to the HolyC prompt.

The DVD includes Terry A. Davis's `Demo/Graphics/SpritePlot3D.HC` and
`Demo/Graphics/Speedline.HC` at their Demo Index paths. SpritePlot3D
comes from the stock TempleOS 5.03 DVD (blob
`a7a3372cb79e77c7aeb592c2a98530baffeeea31`). The pinned Git blob
(`147d3eccf435c20c1ca31c36b3bf2c8287252742`) is missing three bytes
inside the embedded sprite. Speedline matches both sources (blob
`3e3d8d6d3d854b30a185b3ea277ee8e7e84fae6f`). The distribution tests
check the rotating sprite and compare both original and tilted
400-by-400 rasters with the stock DVD using a fixed dither seed.
Speedline's test checks the stroke from a PS/2 drag. Both tests verify
restored window state on Escape.

The DVD includes Terry A. Davis's `Demo/Graphics/Pick.HC` and
`Demo/Graphics/Pick3D.HC`. The stock TempleOS 5.03 DVD copies have blobs
`be2abcc094b0c22cefbbbccbfb2d27d2de19543a` and
`8fd2cf6c5901da6c93245095c0724f17224ac789`. The pinned Git copies are
missing seven and eight bytes inside their embedded sprites, respectively.
Pick3D uses adjacent class declarations in the original source.
`make test-pick-demo` checks the selected sprite, squared distance and
dragged position. `make test-pick-3d` moves a seeded point with the PS/2
pointer, restarts the scene and checks that Escape removes the frame
pointer and restores the draw callback.

The DVD includes Terry A. Davis's `Demo/Graphics/LightTable.HC` at its
Demo Index path. The stock TempleOS 5.03 DVD copy is blob
`42d4e25abb87639495bb946ba4aa1792d51534fd`. The pinned Git blob
`d64606c486773832e5c58480a24f06486c15c903` omits one byte and changes
another in the embedded sprite data. `make test-light-table` accepts the
default 16 MiB shadow bitmap size, starts a 256-photon burst, waits for
the window manager to draw, and checks restart and Escape on two guest CPUs.
It also checks a 4,771-bit mirror line in the original demo's shadow bitmap.
`Compiler/BackB.UCPP::ICBitOps` follows `Compiler/BackB.HC::ICBitOps` by
skipping carry materialization when a function discards the bit result.
LightTable passes its `U0` plot callback to `Line`, which uses the low
byte of the callback result to decide whether to continue. Materializing
the previous bit caused the line to stop at the first newly set bit.
The index expression matters too. In `Demo/Graphics/LightTable.HC::BmpPlot`,
`Bts(bmp,y*bmp_width+x)` leaves the row offset in RAX. Keeping the final
sum there instead stopped the line when its low byte reached zero.
`BackB.UCPP::ICBitIndex` uses RDX for the sum in place of the temporary
selected by `Compiler/OptPass6.HC::OptPass6Lag`.

`Compiler/OptPass4.HC::OptIC4` folds a field, frame or global address into
the memory operand of BT, BTS, BTR and BTC. The displaced LEA rule excludes
R12 and R13, the two registers in `REGG_LOCAL_NON_PTR_VARS`. With a direct
address, a discarded result leaves RAX intact. A computed address can
leave its value in RAX. A used result clears EAX before the operation
and copies carry into AL. Even a low bit needs BT here. Only a conditional
branch can use TEST and read the zero flag instead.

`Compiler/BackLib.HC::ICModr1` has a limitation for a pointer explicitly
assigned to R12. Its plain displacement form omits the SIB byte. In a
TempleOS guest, `Bts(p,3)` emitted `41 0F BA 2C 03` and left the intended
word unchanged. The CPU consumes 03 as the SIB byte. The C++ encoder
includes 24 before the immediate to keep the access on the named word.
`Linux/Fixtures/OperandLoweringProbe.cpp` checks the R12 encoding.
`BitOperandProbe.HC` compares the register, frame, global, indexed and
computed forms in the JIT and a loaded module. It also checks the
source lines before and after address folding.

The DVD includes Terry A. Davis's raw VGA lectures at their original paths.

- `Demo/Lectures/GraphicsCPULoad.HC` (blob `80f22b30b0d25b9ae28452914894d2203db60648`)
- `Demo/Lectures/MiniGrLib.HC` (blob `8b008001c4edbd42cba6320526cb60de03fc8001`)
- `Demo/Lectures/ScrnMemory.HC` (blob `137fcc0e9fe0285b105983ecf7ac0c2590f4e0ec`)

`make test-raw-graphics-demos` runs all three files from the DVD. It checks
the 32 transfer and load reports from GraphicsCPULoad and compares the
full MiniGrLib and ScrnMemory frames with the stock DVD captures.
The HolyC compiler publishes the VGA memory, I/O port, and map-mask
definitions from `Kernel/KernelA.HH` through `Compiler/AsmInit.UCPP`.
GraphicsCPULoad measures direct VGA writes through `text.vga_alias`.
The window manager has a separate refresh path.

`Adam/Gr/GrScrn.UCPP` starts the visible-window pass with the window
manager, as in `Adam/Gr/GrScrn.HC::GrUpdateTasks`. After clearing that
window, it calls `gr.fp_wall_paper` with the window manager's task.
Other windows draw over the result in task order. The next graphics
refresh expands the text layer. The bootstrap installs its kernel
banner in this slot. `Kernel/Display.UCPP::BootTextLayer` expands the
saved message bytes into text cells. `Adam/WallPaper.UCPP::WallPaperInit`
replaces the banner after registry initialization, following `StartOS.HC`. The
wallpaper draws the date, frame rate, free memory, CPU load and key name
on the top row. It draws block pool, disk, progress and task statistics at
the bottom, along with the original sprite for the terminal button.
Its caller labels resolve through the current CPU's task symbol tables.
Translator-generated symbols can differ from names in the original
TempleOS compiler and kernel. The HolyC code can read
`sys_code_bp` and `sys_data_bp` through the
typed `CBlkPool` bindings in `Compiler/KernelRecords.UCPP`. Both names
alias the assembly storage declared in `Kernel/KernelB.HH` and defined
by `Kernel/Mem/PageTables.asm`. `Kernel/KMisc.UCPP::BlinkCpp` implements
the jiffy-based phase used by the terminal button. `TermBttnNew` publishes
the control in the desktop task's queue. A click reaches it only where a
foreground window leaves the desktop uncovered.

`Adam/WallPaper.UHPP` describes the 1,184-byte `CWallPaperGlbls` and
144-byte `CTaskWallPaperData` records from `Adam/WallPaper.HC`.
`WallPaper` reads and updates the second record in place at
`CTask.wallpaper_data`. The original 32-update interval for caller names
and heap totals is unchanged. The native startup allocates the shared
state before calling the same initialization routine as HolyC.
Calling `WallPaperInit` again adds a terminal button and sets the drawing
callback while keeping the existing `wall` pointer.

`Adam/Gr/GrTextBase.asm` clips and writes text cells.
`Adam/Gr/GrTextBase.UCPP` fills rectangles and draws the original CP437 frame.
`TextBorder` writes the four corners, the horizontal edges and then the
vertical edges. A frame entirely inside the scrolled window and screen
needs just one bounds check. Clipped frames use `TextChar` for the four
corners, then intersect each edge with the window and the screen.
The `solid` byte in `GrTextBase.HC::TextBorder` selects an offset in
`text.border_chars`. Offsets 2 and 3 work alongside 0 and 1. Larger
offsets would read past the 16-byte table for the last corner. The
native routine uses offset 1 for those out-of-range inputs.
`Adam/Gr/GrInitB.UCPP` builds the byte masks and repeated colors from
`GrSetUpTables`. The HolyC entry `GrRopEquU8NoClipping` in
`Adam/Gr/GrAsm.HC` and the NASM entry `_GR_ROP_EQU_U8_NO_CLIPPING` in
`Adam/Gr/GrAsm.asm` accept all eight bits of the color. Both blend eight
scanlines in order, take the underline bit from the character and pop
three arguments. A blank glyph returns before reading the destination.

`GrUpdateTextFG` in `Adam/Gr/GrScrn.UCPP` passes rows to
`GrUpdateTextFGRow`. Like `GrScrn.HC`, the presenter keeps only the
foreground nibble after applying selection, inversion and blinking.
With the usual zero mask for a blank scanline, it skips empty writes
and stops once the glyph shifts to zero. If a program changes
`gr.to_8_bits[0]`, the row calls the NASM entry to draw all eight
scanlines of a nonempty glyph. `make test-color-planes` exercises
both paths and checks the stack and register results.

Terry A. Davis's `Adam/MakeAdam.HC` loads `Gr/SpriteMesh.HC` before
`DolDoc/DocGr.HC`. Both define a private `DrawIt`. The mesh editor keeps
its original callback. Adam loads the [original DocGr source](../Adam/DolDoc/DocGr.HC)
after the graphics files. Its later declaration puts the dither picker
first in the hash table. A later `DrawIt` call and the `MN:DrawIt` link
both select the picker. Its native entry point is
`Adam/DolDoc/DocGr.UCPP::DitherColorDrawItCpp`.

`Compiler/AdamSourceLinks.inc` records the original definitions for the
document buffers, clipboard, `DocEntryRun`, `HostChgDsk`, sprite editor
results and the globals from `MakeDoc.HC` and `God/GodExt.HC`. The
`doldoc` and `god` definitions both have zero flags.

`Adam/DolDoc/DocDblBuf.UCPP` provides the task's put, display, and border
document accessors. The rest of `DocDblBuf.HC` loads with the compiler
module from `Adam/DolDoc/DocDblBufOps.UCPP`. Start copies the document's
settings and callbacks and leaves the new buffer hidden. Swap displays
the pending document, clears the old display, and reuses its allocation
for the next frame. End keeps the pending document and frees the former
display. The recycled document keeps its own parent and window task.
`DocRecalcLib.UCPP` draws the display and border
documents using `RECALCt_TO_SCRN` in `DocRecalc.UCPP`. This path handles
text cells, attributes, tab stops, scrolling offsets, and cursor placement.
As in `DocRecalc.HC`, partial screen passes use cached entry coordinates to
stop at the bottom of the visible region. Full passes update entry positions,
cursor coordinates, and scroll ranges. They also consume pending
scrollbar requests. `WinMgrSleep` measures the frame rate for the full-pass
interval. `DOCF_DO_FULL_REFRESH` and `DOCF_BWD_MOVEMENT` override that
interval. `DocRecalc.HC::DocRecalc` gives another owner four jiffies
to finish editing. The screen pass reads the lock bit while it waits
and calls `DocLock` once the bit clears. It checks the document
signature again after taking the lock. Full passes with a cursor also
update the editor's More indicator. `DocRefreshWaitProbe.HC` checks
the wait, timeout, existing owner, invalidation and indicator.

In `Adam/DolDoc/DocNew.HC::DocLock`, the owner and the lock bit have
separate roles. A task that already holds the lock returns false.
If the bit is clear but the document still names that task, it takes
the lock and preserves the saved break state. Only a new owner calls
`BreakLock`. `DocUnlock` clears the owner and the lock bit before
delivering a deferred break. `DocLockOwnerProbe.HC` checks both saved
states, nested calls and unrelated flag bits.

`Adam/WinMgr.UCPP::WinMgrSleep` follows the elapsed-time schedule in
`Adam/WinMgr.HC`. It advances `winmgr.ideal_refresh_tS` by
`1001/30000` seconds and converts the remaining delay to jiffies before
rendering. A late PIT interrupt can delay a wakeup, while subsequent
frames still use the elapsed-time schedule.

Page Up and Page Down follow `Adam/DolDoc/DocPutKey.HC`. Each command
moves by the window height minus one row and passes Shift through to
`EdLineUp` or `EdLineDown` for selection. In a hex editor entry, the
cursor column and `CDocEntry.hex_ed_width` determine the row. End and
Ctrl+Down select or deselect the entries through the end of the document
and call `DocFormBwd` to position the cursor in forms.

Terry A. Davis's `Adam/DolDoc/DocRecalc.HC` measures each clickable
entry before `DocFormBwd` selects the field. A click in the label
after a button puts the cursor on that button and keeps the distance
to the label. A click on the button itself keeps the character column,
even when it exceeds the button's `max_col`. `DocFormCursorProbe.HC`
checks 54 positions across a label, a skipped button, two active buttons
and a link, including clicks outside both ends of the line.

`Adam/DolDoc/DocChar.UCPP::EdLineUp` follows the backward entry scan in
`Adam/DolDoc/DocChar.HC` and exposes the same HolyC call.
`DocPutKey` uses it for Up and Shift+Up. Ctrl+Up follows the reference
Home path. `DocRecalc` keeps the cursor after the prompt marker when
movement lands in the prompt prefix on an earlier command line.

`RECALCt_FIND_CURSOR` finds the closest cell in the laid-out text and
updates the document cursor. `Adam/WinMgr.UCPP` finds the top visible
window at the pointer, selects the entry on mouse-down, and draws a
double-line border while the button is pressed. Releasing a button with
a left expression sends Space to the document task. `DocPutKey.UCPP`, `DocChar.UCPP`,
and `DocRun.UCPP` handle numeric commands, the Escape flags, and entry
and link callbacks. Right-click selection sends Enter to the document
task. As in `Adam/DolDoc/DocRun.HC::DocEntryRun`, the link callback runs
before the entry's expression and callback fields are read.
`DocCallbacksProbe.HC` changes a left expression and enables a right
expression from inside the link callback. Entry callbacks run with the
document unlocked. The runner reads the macro flags and text after the
entry callback returns. The same probe replaces a left macro and adds a
right macro from the corresponding callbacks. When a synchronous macro
throws, the runner moves the cursor to the bottom and propagates the
exception to the caller. The callback can still read the caller's
`_has_action` value. Only a normal return updates it. Collapsing a
branch flips `DOCEF_CHECKED_COLLAPSED` and leaves the refresh flag alone.
The two handler addresses in `Fs->last_except` belong to `DocEntryRun`.
`DocEntryTry` in `DocRecalc.asm` keeps its HolyC frame while the native
code runs the action. The handler calls `DocBottom` on that frame.

For ordinary macros, `DocEntryRun` calls `In("%s",macro)` or
`InStr("%s",macro)`. Only popup macros need a copy before `DocUnlock`.
The assembly entry removes the three words left by each variadic
input call. A button or link callback cleans up its own arguments
and can change RBX. The command, key and list actions use the same
frame for `Msg`, `HashFind`, `PopUpPickLst`, `DocDataFmt` and
`DocDataScan`. The list lookup requests the first matching definition
in the window task's table.

In Terry A. Davis's `Adam/DolDoc/DocRecalc.HC`, a live tag callback
receives the locked document, the entry and the memory task from the
start of the pass. The old tag has been freed. The entry still holds
its address until the callback returns. An exception leaves the
document locked and reaches the caller. [DocActions.HC](../Linux/Fixtures/DocActions.HC)
checks the caller frames, action results, cursor and locks on both
the normal and exception paths.

`Adam/DolDoc/MakeDoc.HC` loads the editor after the kernel. The native
build puts layout, highlighting and entry actions in `Compiler.BIN`
alongside the hex editor, keyboard commands and `DocInit`. This leaves
space below the relocated DVD loader. The kernel calls the module
through `KExts.asm`. Direct HolyC
calls and native callers enter the same `DocRecalc` and `DocEntryRun`
frames. `DocRecalcLib.UCPP` supplies `DocBottom` and the hold-aware
`DocClear` pass.

`Adam/DolDoc/DocTerm.UCPP` creates the put, display, and border documents
from `DocTermNew` in `Adam/DolDoc/DocTerm.HC`.
`DocGet.UCPP` follows `DocScanLine` to read text from the edited document.
`DocGetKey` recalculates the current output document after echoing the
key. Escape clears an active filter and waits for another key.
As in `Adam/DolDoc/DocGet.HC::DocGetKey`, recalculation here leaves the
scroll position alone. The window manager requests cursor tracking on
the screen pass. In a 78-column window, `EditorFrames.HC` checks that
Enter on a 127-character line leaves the old origin in place. Drawing
an eight-character prompt moves the origin to column eight. The terminal
tests let `Refresh(2)` draw the newline before printing answers to long
commands so the first columns of the result stay visible.

`Message.UCPP` yields from the `GetKey` or `GetMsg`
frame so a task-end callback can identify the interrupted caller.

`DocGetStr.UCPP` follows `DocGetStr2` in `Adam/DolDoc/DocGet.HC`. On Escape,
it copies the selected entry, moves to the end of the document, and runs
the copied entry's action. Prompt and color tags pass through `PutS`.
The input loop reads `DocPut` again before scanning the line because a key
handler can redirect output to another document.
[DocInputSwitch.HC](../Linux/Fixtures/DocInputSwitch.HC) checks both
documents after Enter and Shift+Escape, including the prompt callbacks.
For multiline input, each line break goes through `MStrPrint` before
`DocScanLine` reads the next line. An empty line still contributes a
newline. As in [`DocGetStr2`](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Adam/DolDoc/DocGet.HC#L98-L168),
the read releases the document lock even if this task held it on entry.
Shift+Escape takes the early return and leaves that lock alone.
`Kernel/SerialDev/Message.UCPP` dispatches
`GetStr` and `GetS` through DolDoc or the raw keyboard path.
`PopUpViewDoc` and `PopUpViewPrint` in `Adam/DolDoc/DocPopUpGet.UCPP` follow
`Adam/DolDoc/DocPopUp.HC`. A child task runs `DocEd` and exits when the
view closes. The document stays with its caller for `PopUpViewDoc`.
`PopUpViewPrint` allocates its formatted document in the child task. The
C++ functions return `NULL` when they cannot start the viewer job.
`PopUpNoYes`, `PopUpGetI64`, and `PopUpRangeI64` follow the same reference
file. `PopUpRangeI64` cancels a nonpositive step and stops at signed
integer overflow.
The floating point prompt and ranges use the HolyC stack ABI for their
F64 arguments and results. `PopUpRangeF64` and `PopUpRangeF64Exp` stop
when the next value fails to advance or is unordered.
The two range functions reuse a `STR_LEN` buffer for each label, as in
Terry A. Davis's `Adam/DolDoc/DocPopUp.HC`. The private `StrPrintBuf`
entry in `Kernel/StrPrint.UCPP` grows the output on the heap if the label
and its terminator would exceed that buffer. The HolyC `StrPrintJoin`
entry keeps its original four arguments. `PopUpRangeProbe.HC` checks
the selected values independently of the printed labels. With endpoints
1 and 8 and four log steps, the second entry has bits `3FFFFFFFFFFFFFFF`
on the original DVD.

The button, list, and range functions build their documents with
`DocNew`, `DocPrint`, `PopUpMenu`, and `DocDel`. Each call keeps the
HolyC frame of the chooser. For example, a header containing a color
command goes through `DocPrint(doc,"%s",header)` before `DocPutS`
parses the command. The log range calls `PopUpRangeF64Exp` after
computing the factor. The text and number prompts call `MStrPrint`,
`PopUp`, and `Free` in the parent task. The child returns a copy of
multiline input allocated for the parent.

`PopupFrames.HC` checks the heap callers and stack balance for fourteen
choices. It assigns the Boolean results to an `I64` so it can detect
any bits left above the low byte when a user cancels a dialog.

`Compiler/RuntimePopUp.inc` supplies the 25 declarations from
`DocPopUp.HC`. `PopUpCd` and `PopUpGetStr2` stay private. The source
links open the original declarations in `Adam/DolDoc/DocPopUp.HC.Z`.
`Adam/MakeAdam.UCPP` loads the native definitions before `Adam/AExts.HC`.
When a forward declaration repeats a translated function, `AdamExterns`
checks the executable address against the system export before removing
the redundant declaration. The original `Adam/MakeAdam.HC` includes
`AExts` first and gets the definitions later through `DolDoc/MakeDoc`.

`Kernel/KTask.UCPP` starts `UserCmdLine` and runs the native compiler using
the line stream from `Compiler/CMisc.UCPP` and `Compiler/Lex.UCPP`.
`CmdLinePmt` adds the trailing semicolon used by the reference's lexer
lookahead. It sends the directory through `Print` and the prompt character
through `PutChars`. A device that handles strings and individual keys can
tell those paths apart. A single newline leaves the first prompt line
available for question-mark help. A longer reply starting with a newline
counts as a line.

[PromptInput.HC](../Linux/Fixtures/PromptInput.HC) checks the key, string
and input callbacks for ordinary reads, numeric defaults and prompts
entered through `Lex` and `LexGetChar`. It also checks seven document
reads, including Ctrl+Shift+Enter, an empty middle line and three reads
with the document already locked. Run `make test-doc-tree` in the guest
test suite or `make run-vmware-doc` to compare both systems.

`User` spawns `UserCmdLine`, waits for the task to become idle, and
formats optional startup text before passing it to `XTalk`, as in
`Kernel/KTask.HC`. `UserCmdLine` and `SrvCmdLine` call the named
`UserStartUp` and `SrvStartUp` hooks through `_CALLEXTSTR` in the current
task's hash chain. `MakeAdam.UCPP` enters `/Adam` to load its sources and
returns to the root before startup calls any Home override.
The loaded compiler module runs `MakeHome.UCPP`,
which first looks for the complete `~/MakeHome` override. The native
sequence enters the boot drive root for the built-in `MakeHome`, then
runs `HomeLocalize`, `MakeBoot` and `MakeUtils`. The utility
loader enters `/Adam/Opt/Utils` and returns to `/Adam/Opt` before the
wrappers load. Startup runs `HomeWrappers`, loads both symbol maps, then
runs `HomeKeyPlugIns` and `HomeSys`. Each source search prefers
the Home directory and also checks the drive root for regular and
compressed source. `HomeLocalize.UCPP` supplies the default keyboard
repeat rate, time offset and mouse scales. `HomeSys.UCPP` publishes the
native defaults in Adam's symbol table when there is no `HomeSys` source.
The loaded compiler also supplies `HomeWrappers.UCPP` and `HomeKeyPlugIns.UCPP`
when their respective source files are absent. The assembly adapters use
the HolyC calling convention. The search wrappers retain the `/*` and `*`
masks, argument defaults, and public declarations from `HomeWrappers.HC`.
The default Home declarations inherit the last help index in
`HomeWrappers.HC`, `Cmd Line (Typically)`. Their source links open the
corresponding lines of Terry A. Davis's `HomeWrappers.HC`, `HomeKeyPlugIns.HC`
and `HomeSys.HC` under `::/Doc/Source`. Keeping the original files there
leaves `~/` available for overrides. The two `BootRAM.HC` declarations
use the `Call` index and link to lines 29 and 30 of the installed source.
Only the native defaults replace the temporary declaration links.

In `Adam/DolDoc/DocLink.HC`, `DocFileEd` distinguishes a direct match
from a file found in a parent directory. In Tour 7, Shift-Esc from
`Ed("~/HomeWrappers.HC.Z")` returns zero for the inherited copy and one
for an account copy. The inherited file still opens under the Home name.
`MakeDocHelp.UCPP::DocLinkFallbackModule` returns both paths for this case.
The private `DocFileEdHomeHC` entry receives the Home name in a sixth
slot. It passes that name and the archived source to `DocReadHomeHC`.
`DocRead` reads the archived bytes and keeps the Home name for the title
and saves. Both adapters share the public routine's return sites. The
public HolyC entries keep their original arguments. Explicit source
links still open the archive.

The five HolyC commands from `Adam/DolDoc/DocLink.HC` load from
`Compiler.BIN` with the search commands and source lookup code. The
editor and terminal get their entry points from `DocImportsBind`.
The private Home entries still share the public return sites. The
module keeps its own exception guard so `SysTry` and `SysUntry` return
to `DocFileEd`. This keeps the heap-debug kernel below the DVD loader
at `0x96600`.

For a file on disk, `DocFileEd` copies the path twice. `StrLastRem` leaves
the directory in the first buffer and the basename in the second. The
editor frees both in that order after rejecting a bad name or returning
from `DocRead`. A throw during the read leaves both buffers in the task
heap. [DocFileFrames.HC](../Linux/Fixtures/DocFileFrames.HC) checks this
sequence and follows the calls through `DocCenter`, `DocCollapse` and
`DocDel`. A document with no explicit name uses `blkdev.tmp_filename`.
When that pointer is null, `DocNew` leaves the name empty.

On a read error, `DocFileEd` restores `Silent` and leaves the requested
line alone. The catch in `Adam/DolDoc/DocLink.HC` leaves
`Fs->catch_except` clear, so the caller of `DocFileEd`, `Ed` or `Plain`
receives the exception. A missing file on a valid drive instead returns
false with line one under `EDF_BAIL`. The native editor releases the
temporary Home path on both exits. On the distribution DVD,
`MN:DocFileEd`, `MN:EdLite` and `MN:DocWrite` can use the translated
bodies when there is no live source link. Their `Cpp` names open the
adapters.

The guest paths in `Adam/DolDoc/DocFile.UCPP` use the original `FileRead`
and `FileWrite` entries. The line editor, undo capture, `Plain`, `Fix`,
`Man`, `E` and the debugger's raw editor keep their own HolyC call sites.
An exception during autosave leaves the undo record and lock in place.
The early loader still takes errors as return values. `FileGuard` frees
temporary buffers during unwinding without replacing the original throw.

Terry A. Davis's `Adam/DolDoc/DocLink.HC::DocLinkChk` restores the
directory only on normal return. A missing file returns false and the
caller gets its directory back. An exception while evaluating an address
link leaves the document's directory selected. `DocFileCalls.HC` checks the
direct call, damaged archives, missing drives and write failures on
34 separate RedSea RAM disks. It compares the error, task and drive
state, saved callers and the frames at `Fs->except_rbp`.

`EdLinkCvt` calls `FileNameAbs` once for a file link. Its private
`FileNameAbsLinkHC` adapter reports whether `FileFind` found the file.
A live symbol can use this result without searching the same drive again.
When a file directly under the boot drive's `Home` directory is missing,
`DocLinkFallbackModule` checks the installed default at the drive root
before trying `/Doc/Source`. For an inherited file,
`EdLinkCvt("~/PersonalMenu.DD")` keeps the requested name under `Home`.
`DocLinkFile` searches the parent directory and returns the compressed
file at the root. This follows `Adam/DolDoc/DocLink.HC` and the lookup
order in `Kernel/BlkDev/DskFind.HC`. The RedSea DVD uses the prefix from
`FsFileLookup` to distinguish a parent hit from an account copy.
`Linux/Fixtures/DocHomeLinks.HC` checks the names, plain and formatted
searches, and a direct link to the root menu on the DVD and hard disk.

The distribution carries Terry A. Davis's pinned `MakeBoot.HC`,
`MakeUtils.HC`, and their includes at the original paths so a copied
`Demo/AcctExample/MakeHome.HC` can load them. Only the built-in
`MakeBoot` publishes the native `_HI_CALL` and `_HI_MEMCPY` labels and
their `HiCall` and `HiMemCpy` declarations. Publishing them when the
compiler loads would make the assembler reject the labels in
`Adam/Opt/Boot/BootRAM.HC` during account startup. The HolyC entries in
`BootRAM.asm` take stack arguments and return with `RET 8` and `RET 24`.
The native reboot code uses separate System V entries.
The compiler exposes
`KernelA.HH`'s `CKernel`, `CFAT32Boot`, and `CRedSeaBoot` using the native
records' offsets. `Adam/DolDoc/MakeDoc.HC::doldoc` is exposed with its
packed layout and a shared duplicate-entry mask for both versions of
`DocOptDoc`.
`HomeKeyPlugIns.HC::MyPutKey` is registered at `0x20000000`, ahead of the
input filter and editor, and advertises its shortcuts to `KeyMap`. The native
key description points to the assembly entry for `MyPutKey`.
Adam normally ends startup in `/Adam`. A child's task-local definition
can override the inherited hook. `TaskInit` takes the initial window bounds
from `text.cols` and `text.rows` once graphics is initialized.
The native user hook in `HomeSys.UCPP` loads
the original `::/Doc/Start.DD` without overriding the window bounds from
`TaskInit`, as in `HomeSys.HC::UserStartUp`. Both `UserStartUp` and
`SrvStartUp` preserve any bounds the caller set before entering the hook.
Each hook calls `DocTermNew`, sets `DISPLAYf_SHOW` and calls
`WinToTop` with its default depth update, then `WinZBufUpdate`.
Only the user hook calls `Type` and `Dir`. On small test discs
without `Doc/EdPullDown.DD`, startup omits the menu.

`StartUpTasks` calls `User` twice. Each call waits for the task to
be idle, as in `Kernel/KTask.HC`. The first window then comes to the
front. `WinTileVert`, the boot time message, `XTalk`, `Silent` and
`ACInit` use the guest call stack. The compiler module now imports `DocTermNew`,
`Type`, `Dir`, `WinTileVert`, `tS`, `XTalk` and `ACInit` as HolyC entries.
The three Home startup names, `WinScrollsInit`, `ViewAnglesNew` and
`ViewAnglesDel` have native source anchors. The original declarations
keep their HolyC source links.

`Adam/ADefine.UCPP` follows `ADefine.HC` and formats `DD_OS_NAME_VERSION`
from `sys_os_version`. The start document and the HTML converter both
use the resulting `TempleOS V5.03` string. `Adam/Win.UCPP` follows `WinToTop`, `WinFocus`,
`WinRefocus`, and the reference tiling functions. The window manager
restores focus on a refresh after the focused task exits. The terminals
use generic frames below the wallpaper status line. `UserStartUp` calls `Dir`
after showing each terminal.

`Adam/DolDoc/DocFile.UCPP` follows `DocRead`, `DocInsDoc`, `DocType`
and `Type`. It reads through the task's file path and inserts copies
of the parsed entries at the cursor. `DocNew.UCPP` duplicates the
entry-owned strings and attachments, including each attachment's use
count. As in `Adam/DolDoc/DocFile.HC`, a HolyC call to `DocInsDoc`
removes soft breaks and splits the destination before it calls
`DocEntryCopy`. Each new entry is in the list by the time the next
copy starts. Native calls stage the entries so a failed allocation
can release them. Inserting a document into itself also takes a copy
before it changes the source list.
At the minimum column the text stays intact. A split
within the text moves the cursor to the suffix. At the end of the text
the cursor advances to the next entry and keeps its column.
In raw mode `DocPutS.UCPP` scans
the source document into lines for output. `DocRead` enters the
document's directory while it parses the file and restores the caller's
directory afterward. `DocPlainFlags.UCPP` and `DocBin.UCPP` resolve
`DOCEF_BIN_PTR_LINK` by attachment number or tag. `DocBinFindNum` compares
the full signed 64-bit argument with the unsigned 32-bit attachment number.
`DocBinPtrRst` returns the destination number. Only a request without a
positive number advances `cur_bin_num`. When an attachment has several
users, replacement drops one reference to the old data and appends the
copy with the original use count. A missing target clears the entry's
number. An empty link leaves it alone. In `DocRecalc.HC`, the sprite
fallback tests `DOCEF_HAS_BIN` on the document itself. This is the
`DOCF_FORM` bit, so a form can recover a missing pointer by number.
The native `DocRead` rejects a recursive read. In that case the internal
`DocBinPtrRst` returns -1 to stop parsing the command and clear its flags.
This keeps the cycle out of `DocBinsValidate`. The HolyC entry point has
no parent read context and keeps the reference number or zero result.
Saving preserves the `BP` reference and omits the
external binary from the appended data. `DocType` dispatches graphics
files through `DocGR` and appends the requested trailing newlines.

`Adam/DolDoc/DocFile.HC::StreamDoc` maps to `DocFileStream.UCPP` and the
`DocFile.asm` adapter. They link into the compiler module to fit under
the DVD loader's memory limit and use the existing DolDoc lock exports.
`DocLineRead` and `DocLineWrite` link into the same module from
`DocFileLines.UCPP`. Both open the document in plain-text-with-tabs mode
and use one-based line numbers. Reads copy text into the requested
task's heap. When a line starts with text, `DocLineWrite` frees the old
tag before it calls `StrNew`. Otherwise it inserts text with `DocPrint`.
It then calls `DocTop`, saves the document and returns `NULL`.

`Adam/DolDoc/DocRecalc.UCPP` follows `DocWordWrapDel`, `DocSplitTag`, and
`DocWordWrapAdd` in `DocRecalc.HC` for ordinary editable text. `$WW,1$`
enables word wrapping. Text splits at the preceding space when one is
available within the reference's search range, and the inserted soft
newline is omitted from serialization. A change in window bounds or
cursor position permits rejoining the fragments before reflow.

HolyC can call all five helpers from Terry A. Davis's `DocRecalc.HC`.
`DocSplitTag` uses the caller's coordinates for a cursor, search marker
or soft break. It copies the settings and page number from the entry
before the break. The HolyC entry links the suffix and moves the cursor
before it terminates the prefix. The next call to `StrNew` sees both
fragments. The native find loop reserves its marker before it changes
the list so it can report a failed allocation. The native
base entry also clears `DOCEF_REMALLOC_DATA` because the short record
has no data pointer for `DocEntryDel` to free.

`DocRecalcXY` takes the window origin and both absolute margins. Its
last two arguments point to 64-bit coordinates. `DocTmpAttr` writes the
color into the entry before applying cursor inversion to the display
attribute. `make test-doc-recalc-entries` checks these fields and the
wrap helpers through the HolyC calling convention. Complex tag editing
and the full range of wrapping and highlighting still need comparisons.

The layout loop and hex editor both use
`DocCharDist` from `Adam/DolDoc/DocRecalcLib.UHPP`. The products wrap at
64 bits and the cursor search compares the result as a signed integer,
as in Terry A. Davis's `DocRecalcLib.HC`. Both can inline the calculation.
HolyC calls it through `DocCharDistHC` in `Kernel/KUtils.asm`.

`DocDelToNum` counts every entry it visits, including held and filtered
entries. Its native return value tells the layout loop whether it deleted
anything. HolyC sees the original `U0` signature. `DocDelToEntry` stops
after the named entry even when that entry survives. The
[library probe](../Linux/Fixtures/DocRecalcLibrary.HC) checks both
stopping rules and the column the cursor takes from the next entry.
The boot test checks the 14 source links and help topics, including
the window manager's private `DocUpdateTaskDocs` definition.

`Compiler/PrsExpNative.UCPP` handles `TK_INS_BIN` as in `PrsExp.HC`. It retains
the attachment's exact byte length in the generated image and gives
HolyC a `U8 *` to the bytes. `Adam/Gr/Gr.UHPP` maps the packed element
records from `Gr.HH`. `SpriteNew.UCPP` follows `SpriteElemSize` and
`SpriteSize` in `SpriteNew.HC`. It bounds reads when the caller supplies
the attachment length. Adam compiles Terry A. Davis's unmodified
`Adam/Gr/SpriteNew.HC` at startup in `MakeGr.HC` order and registers
`Doc/Sprite.DD`. Before loading `GrSpritePlot.HC`, Adam binds all seven
functions to the HolyC adapters in `SpriteNew.asm`. The source owns
the element size table and the nine direction codes in `polypt_map`.
Startup validates both arrays. A failure in a later source file restores
the previous size table before the compiler releases the private data.

The HolyC entry for `SpriteElemSize` takes a queued pointer. The packed
record starts 16 bytes later at `CSprite.start`. It uses signed counts,
including negative lengths for some malformed records. `SpriteSize`,
`SpriteTypeMask` and `SpriteSelAll` mask off the selection bit while
advancing. Selection leaves the end marker untouched. The walkers stop
on a nonpositive step, and the mask reports bit 30 for an invalid type.
For the three text types, `SpriteNew.UCPP` counts the terminating byte,
as `SpriteElemSize` does in `Adam/Gr/SpriteNew.HC`. The standalone walker
uses the live base sizes. DolDoc uses the packed header sizes in `Gr.UHPP`
and stops the scan at the attachment boundary. A missing terminator makes
the bounded step fail. [SpriteBounds.cpp](../Linux/Fixtures/SpriteBounds.cpp)
checks every starting position in a page against an inaccessible next
page, with and without the selection bit.

`Kernel/KernelA.UHPP` and
`Compiler/AdamRecords.UCPP` expose the two signed 32-bit fields of
`Kernel/KernelA.HH`'s `CD2I32` for polyline element lengths. Adam then
compiles Terry A. Davis's unmodified `Adam/Gr/GrSpritePlot.HC`. Before
loading `SpriteMesh.HC`, Adam binds its eleven functions to the HolyC
adapters in `GrSpritePlot.asm`. The compiler
publishes `Kernel/KernelA.HH`'s `COLORROP_COLORS_MASK` and the `U32`
`CDoc.cur_bin_num` field for that source. The Git snapshot of
`Demo/Graphics/SpritePlot.HC` omits `0x05` from the `SPT_THICK` record.
The distribution uses the DVD version with pen width 5. The lexer probe
keeps the pinned Git bytes in `Linux/Fixtures/SpritePlot.HC`.
`GrSpritePlot.UCPP` checks the entire stream before drawing a bounded
DolDoc attachment. HolyC's `Sprite3` draws one element at a time. It
reads the size from Adam's table after each drawing callback. With
`just_one_elem` set, it stops before looking for a terminator, as
required by the editor's queued records. `Sprite` gets the current output
document from `DocPut` and calls `DocSprite`. The latter locks the document,
calls `SpriteSize`, copies the data to the document's heap and queues the
attachment before calling `MStrPrint`. Only that call expands the binary
number. `DocPrint` receives the result as a single string argument.
The HolyC entries and C++ callers use the same guest call sequence.
`GrSpritePlot.HC::DocSprite` writes `bin_data` before testing the entry.
The rewrite rejects an invalid size or document and discards the attachment
if the command produces no entry, a short entry or a conflicting binding.
`CDocBin.num` and `CDoc.cur_bin_num` are unsigned 32-bit fields.
`CDocEntry.bin_num` holds the same bits as a signed value.
`Sprite3` draws points, packed point paths, lines and polylines with
the active pen width. In `Adam/Gr/GrSpritePlot.HC`, a polyline keeps
the last endpoint but reads the count and next pair again after each
`GrLine3`. The bounded DolDoc path caps that count at the original
record length. A packed point path takes its step count before the
first plot. Thin offscreen paths can read eight directions from three
bytes at a time. Transforms and writes that overlap the directions
still read each step after the previous plot. `SPT_TEXT` goes through
`GrPrint3` so the first glyph cannot change the remaining text.
In `DocRecalc.UCPP`, screen refresh and cursor search call `DCAlias`
on `gr.dc2` before scanning the entries. The alias belongs to the
window task even when the document has no sprites. `DCDel` runs after
any recursive layout pass and before the depth buffer is released.
Bitmap and rectangle elements pass through `GrBlot3` and `GrRect3`.
The two flood-fill elements pass through `GrFloodFill3`; the boundary-color
variant clears the secondary color for that element and restores it before
the next one. These elements support depth, transforms, and planar symmetry.
`SPT_MESH` and `SPT_SHIFTABLE_MESH` pass the original packed vertex and
triangle lists to `Gr3Mesh`. Shiftable meshes add their origin to the
device context when transformation is enabled and to the vertices otherwise.
As in `GrSpritePlot.HC`, the element tests `DCF_TRANSFORMATION` again
after drawing. A callback that clears the bit leaves the translation
in the context.

`GrComposites.UCPP` follows Terry A. Davis's `Gr3Mesh` in
`Adam/Gr/GrComposites.HC`. It transforms vertices before reflection,
reverses the reflected triangle winding, and calls the context's lighting
function before rasterizing each triangle. The default transform and
lighting callbacks can call their C++ implementations directly. Guest
callbacks use the HolyC stack convention. A lighting callback can change
the triangle indices, so the rasterizer reads them again. It restores the
caller's color and skips triangles whose indices fall outside the vertex
array. The reference assumes valid indices. The compiler publishes the
mesh records and their zero-length payload fields from `Gr.HH`, along
with the `I64` size table from `SpriteNew.HC`.

`Gr3Mesh` uses the current data heap at each allocation. A transform
callback can change that heap before the reflected pass. Both passes
request storage even for zero vertices. An empty heap raises `OutMem`.
[GrCompositeProbe.HC](../Linux/Fixtures/GrCompositeProbe.HC) checks
these allocations, the order of text formatting and transformation,
and overlapping text and bitmap memory. The sprite text test runs
the probe both from source and as a loaded module.

`Sprite3B` applies its temporary translation and restores the caller's
context. `Sprite3` dispatches packed circles, ellipses, regular polygons,
and open and closed B-splines to the existing 3D draw calls. The
`SPT_ROTATED_RECT` case in `GrSpritePlot.HC` composes a temporary matrix
from the device context, the negated angle, and the transformed
origin. Restoring the original matrix through `DCMat4x4Set` also
recalculates the pen scale, as in the reference.
Both rectangle matrices live on the task heap during the transform
callback. A bitmap element allocates only the temporary `CDC` header
and borrows its pixels from the sprite. The raster path reads packed
polyline points without an aligned-pointer cast and skips the coordinate
adjustment pass when the sprite has no offset.

The spline and mesh cases allocate their vertex copies before drawing.
Like `SpriteInterpolate`, they raise `OutMem` if that allocation fails.
The exception leaves the drawing state at the point of failure. For
example, a shiftable mesh has already added its translation to the
context when the vertex allocation fails. `make test-sprite-native`
runs [SpriteHeapProbe.HC](../Linux/Fixtures/SpriteHeapProbe.HC) with
an empty block pool, then checks live heap usage during bitmap and
rectangle callbacks and verifies that both draws free their allocations.
The TempleOS V5.03 DVD and the rewritten guest both printed
`Sprite heap 3FFFFFF DONE` for the 23 allocation failures, two callback
checks and one copy without a bitmap. The native serial trace records
the caught exceptions. As in `Kernel/Mem/MAllocFree.HC`, these failures
skip `AdamLog`, which would need to allocate from the exhausted heap.

`GrBitMap.UCPP`, `GrPrimatives.UCPP`, and `GrComposites.UCPP` provide the
graphics text routines used by `SPT_TEXT`, `SPT_TEXT_BOX`, and
`SPT_TEXT_DIAMOND` in `GrSpritePlot.HC`. The 3D calls transform the
origin and draw the glyphs in 2D. `GrVPutS` consumes the text offset
commands while keeping the glyph positions, as in Terry A. Davis's
reference. The diamond trims each line and expands its diagonals to
enclose the text. The compiler exposes the packed `CSpritePtStr`
header and its trailing string.
For untransformed `SPT_TEXT`, the native dispatcher draws the literal
string directly rather than allocating a formatted copy for `%s`.

`Sprite3Mat4x4B` and the three axis wrappers follow `GrSpritePlot.HC`.
The draw uses the temporary matrix with the existing pen scale and
restores the previous matrix pointer and transform flag. `SpriteExtents`
draws with the same bounds-only context and midpoint offset as the
reference. `GrDC.UCPP` permits the `I32_MAX` coordinate range when
`DCNew` has no bitmap. `Sprite2DC` uses the measured bounds to allocate
and draw the image.

`SpriteInterpolate` follows `GrSpritePlot.HC`. It blends the coordinates
with 32.32 weights and uses the nearer endpoint for discrete fields.
The second endpoint supplies those fields at exactly one half. The
rotated rectangle angle is blended, while ellipse and polygon angles
come from the chosen endpoint. `SpriteAngleBlend` rounds the first
product to F64 when the compiler would convert the second weight.
The second product stays on the x87 stack through the addition.
As in `Adam/Gr/GrSpritePlot.HC`, the first record sets the number of
points to blend. If the second record is longer and supplies the result,
its extra points and triangles stay intact. Each variable record advances
by its own length. Fixed records share one size lookup. The two integer
weights sum to 2^32, so one full-width product of the difference gives
the same high word, including for negative coordinates.

Incompatible element types raise `Graphics`. The native routine frees
its copy before throwing. It also rejects a negative count or a shorter
second point array to avoid reading or writing past that record.

`Adam/DolDoc/DocRecalc.UCPP` follows the `DOCT_SPRITE` case in
`DocRecalc.HC`. It uses `DCF_LOCATE_NEAREST` on the task's device-context
alias and compares pixel distances with the text cursor candidates.
Hidden sprites can receive the cursor, while entries marked
`DOCEF_NO_CLICK_ON` are skipped. For a regular tag in a find-only pass,
TempleOS exhausts the tag counter to -1. With `DOCEF_FROM_START`, that
places the tested pixels one character after the tag.

`DocRecalc.HC::DocRecalc` rebuilds numeric binary labels such as `<12>`
from the entry's current resource number on a full layout pass. Partial
screen refreshes leave the label in place. A sprite also supplies its
displayed label as the resource title when the resource has none.
`DocBinTagProbe.HC` checks the label, following text position, and title
in both guests.

`SpriteTypeMask` in `SpriteNew.UCPP` walks the packed attachment within
its declared length. `DocRecalc.UCPP` uses that mask to apply the preview
transform to mesh and shiftable mesh sprites. It samples time once per
refresh, rotates Z, Y, then X, and shares one depth buffer across the
mesh entries in that refresh.

`Adam/AMouse.UCPP` installs the grab-scroll callback and defines the
three packed sprites from Terry A. Davis's `Adam/AMouse.HC`. The
window manager calls `DrawGrabMs` through the HolyC callback. DolDoc
draws the placeholder when `SpriteTypeMask` detects an invalid
attachment. Scrolling tags and the sprite editor remain pending.

`GrInitA.UCPP` registers the two sprite element name lists from
`GrInitA.HC`. Each call makes new definitions and copies their data.
The index entries still point at the original writable strings, as in
`Kernel/KDefine.HC`. `Gr.UHPP` follows the packed queued `CSprite` layout in
`Gr.HH`, including the 16-byte queue prefix and the overlaid element
records. `SpriteNew.UCPP` exposes the queued-element size and summary.
`SpriteCode.UCPP` writes the text form used by the sprite editor.
`Sprite2Code` calls `SpriteElem2Code` for each record and reads the live
record size after writing it. Each bitmap byte and path digit creates a
separate DolDoc insertion, including padding and transparent pixels.
`SpriteCodeParse.UCPP` translates `Code2Sprite` and `Code2SpriteElem` from
`SpriteCode.HC`. `GrInitB.UCPP` builds the private 512-bucket name table from
the reference list. The parser uses the HolyC expression compiler for
coordinates and reads bitmap and polypoint payloads through the DolDoc lexer.
After `SpriteBitMap.HC`, Adam compiles Terry A. Davis's original
`SpriteCode.HC` and binds all four functions. Both directions use
`SpriteCode.asm` in the loaded compiler module. Keeping the writer beside
the parser leaves room below the DVD loader at `0x96600`. Only
`Sprite2Code` and `Code2Sprite` are public.

`Sprite2Code` passes the address of the queue record, 16 bytes before
the packed type. Each `DocPrint` has the original format, argument count
and argument words. For example, the bitmap loop prints a hex digit,
a transparent pixel or padding with a separate call for each byte.
[SpriteWriteFrames.HC](../Linux/Fixtures/SpriteWriteFrames.HC) evaluates
a DolDoc expression in the element name. It checks the document and
record pointers, the `%Z` arguments and the saved return addresses.

`Code2SpriteElem` uses the caller's lexer, leaves it on the semicolon
and returns a record with two zeroed queue links. A standalone bitmap
record keeps the number of pixels in the input, even when the dimensions
specify a different count. The reader frees its temporary buffers and
rethrows the lexer exception with its original callers. In a complete
document `Code2Sprite` handles that exception and returns a null pointer.
The packed reader shares the return sites in `Code2SpriteElemHC`. The
document owns its scratch buffers, so the parser can write each record
directly into the stream. Both readers pass the original compiler
control and element type on the stack. A coordinate can call HolyC and
inspect `LexD2I32` or `LexD3I32` above `Code2SpriteElem`.
[SpriteEdText](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Adam/Gr/SpriteEd.HC)
puts the message in a word-wrapped document and reopens the draft.
Ctrl+R keeps the editor calls on the HolyC stack through `EdSpriteIns`
or `EdSpriteEd`, `SpriteMainEd`, `SpriteEd` and `SpriteEdText`.
The editor's private entry into `Code2Sprite` shares its return sites
and reports whether the lexer still owns the draft.

The compiler module supplies the lexer and expression entry
points in `Compiler/Lex.HC`, `LexLib.HC`, `PrsExp.HC`, `CMisc.HC`, and
`CExcept.HC` through HolyC stack adapters. The bootstrap compiler keeps its
native parser state in the active operation's stack frame.
As in `Compiler/Lex.HC`, `Code2Sprite` attaches the document above the
initial source frame. `LexFilePop` releases a nonempty source when the
lexer reaches its end. An empty document stays with the caller. An early
syntax error leaves the unread draft available for editing. The C++ editor
clears its pointer when the lexer releases the document, so it cannot
reopen or delete a released draft.

`Code2Sprite` writes the optional size after evaluating all expressions.
It reports the location, returns null and clears the size after a syntax
error. It rejects an underfilled bitmap before
packing it. The reference packer
copies the full extent declared in the header even when the source supplies
fewer pixels. The host bootstrap puts the parser in the loaded compiler
module to fit below the DVD loader.

`SpriteEd.UCPP` translates `Sprite2SpriteQue`, `SpriteQue2Sprite`,
`SpriteEdUpdate`, and `SpriteEdText` from `SpriteEd.HC`. It preserves the
queue and attachment when the text dialog is canceled. A failed parse opens a
diagnostic document and returns to the draft if it still exists. The
in-memory document link
and Terry A. Davis's `Doc/SpriteEdText.DD` keep the original target and bytes.
The media builder stores the help document as `Doc/SpriteEdText.DD.Z`.
It allocates the replacement before releasing the existing attachment.
`DocPutKey.UCPP` handles Ctrl+R on formatted, non-form documents. The editor
uses `DocWidgetWiz.HC::PopUpSpriteType` for a new resource and
`SpriteMain.HC::EdSpriteEd` for an existing attachment. HolyC `EdSprite`
returns the completed DolDoc command with the supplied resource number.
`SpriteMain.UCPP::EdSpriteIns` allocates a one-element sprite on the
document's heap, inserts the command and releases the lock before opening
the editor. Canceling deletes the entry. `DocBinsValidate` then renumbers
the remaining attachments. Unlike `SpriteMain.HC::EdSpriteIns`, this path
checks for a null entry before writing `bin_data`.

`EdSpriteEd` works on a copy. Canceling restores the original pointer and
length. Saving clears the selection bits and frees the old data. If the
caller already held the lock, both commands leave the document locked on
cancel and unlocked on save. The rewrite returns early if the existing
entry has no attachment or data. `Linux/Fixtures/SpriteResourceFrames.HC`
checks these lock transitions, cursor placement, bin numbers and bytes
with and without a new transform element.
`SpriteMain.UCPP`,
`SpriteEd.UCPP`, and `SpriteSideBar.UCPP` translate the paired menus and
element list. The edit menu applies text changes to the working sprite.
Adam compiles Terry A. Davis's original `SpriteSideBar.HC` after
`SpriteCode.HC`. Its element list uses `&SPf_SEL` as a bit index.
`Compiler/PrsExpNative.UCPP` follows the reference's unary `&` on an integer
literal by preserving the literal's bits and giving the result a pointer type.
Adam binds all four sidebar functions after that file compiles.
`SpriteSideBarPickNew` sets both selection bits on each menu entry.
`SpriteSideBar2SpriteQue` reads the bit in `type`, skips negative and
out-of-range rows, and makes a separate copy for every repeated row.
Each successful cursor match changes the index used by later comparisons.
Without a match the cursor lands on END. A forward walk replaces the
repeated calls to `SpriteSetSettings` with null outputs. The first backward
jump builds an index of the original queue. If the index allocation fails,
the walk restarts at the first element.

Adam then compiles the original `SpriteEd.HC`. For the shipped file,
`GrInit3Cpp` creates `ST_SPRITE_ED_MENU` and Adam binds all 23 functions
to their native entry points. Calling `GrInit3` again installs a fresh list in
the caller's task with the same 15 string addresses. `SpriteEd` reads
the current list for the task title, including the return to Main Menu.
The boot test checks the source links, native addresses, menu text and
the 88-byte `CEdSprite` record. The HolyC queue converters use the current
`SpriteNew.HC::sprite_elem_base_sizes` through the kernel service table,
including the END size. The C++ reader for a document attachment still
checks the on-disk record length against the available bytes.
`SpritePolyPtPlot` receives a queue head from HolyC and appends a point.
The freehand and transform loops use a separate `Line` callback that stores
the path encoder in the drawing context's `body` field.

Adam compiles the original `SpriteMain.HC` with the `AExts.HC` declarations
for `EdSprite` and `DocBinsValidate`. `MakeGr.UCPP` then binds all 21 private
functions to their native entries in `SpriteMain.asm`. The boot test checks
the addresses, source links and five private menu constants. The HolyC
entries keep their full argument lists, including the two unused coordinates
in `SpriteScrnInit`. `SMTextFamily` takes 12 stack slots and `SMBitMap` takes
16. Ctrl+R enters the same editor through `DocPutKey.UCPP`.
Both command evaluators in `Kernel/KTask.UCPP` follow
`Kernel/KTask.HC::ExeCmdLine` for the task title. The sidebar shows the
running `SpriteSideBarTask` command in its title bar. The evaluator
restores the previous title and title mode when it returns.
Exit commits the attachment with selection cleared. Abort restores the
original attachment or removes a newly inserted entry. The sidebar keeps
the owning editor task's heap for its rebuilt queues, so the queue survives
the sidebar task. The asynchronous servant inherits the editor task's hash
chain for HolyC symbol lookup.

The DVD and hard disk store Terry A. Davis's original `Doc/SpriteMain.DD`,
`Doc/SpriteEd.DD`, `Doc/SpriteSideBar.DD`, and `Doc/Resource.DD` under
their original compressed names. `SpriteMenuProbe.HC` uses the physical
keyboard and mouse to enter the menus, save and abort text edits, and make
a new sprite. The edit menu also follows `SpriteEd.HC::SpriteSetOrigin`
and the pointer-driven Set Origin, Shift Selected Elems, and Insert Shift
SubOrigin actions. Set Origin keeps the tag width and preceding shift
elements in the anchor calculation. Insert Clip Sprite's copies each sprite
in clipboard order before the sidebar's current insertion point. The queue
probe exercises signed 32-bit coordinate wrapping, both mesh formats, and
selection preservation.

The point and rectangle commands follow `SpriteEd.HC::SpriteSelUnselShiftPts`.
They draw blinking handles over the document and update the packed points
while dragging. The width and height handle adjusts ellipse and polygon
dimensions separately from the center point. The editor displays a working
attachment during the gesture. It replaces the queue on accept and restores
the previous attachment on Shift+Esc or allocation failure. The control-point
record keeps the reference layout. `SpritePtQueNew` stores the address of
the parent `CSprite` in `g`, 16 bytes before the packed type byte. Only
the bytes from `CSprite.start` onward belong to that element. The C++
editor computes the address of the type byte without accessing either
queue link. It reads and writes unaligned I32 coordinates with fixed-size
copies. HolyC calls use the live size table to find the next record.
Document attachments also have a bounded reader.

The HolyC `SpriteTransform` export and the Transform Selected Elems command
follow `SpriteEd.HC::SpriteTransform` and `SpriteTransformQue`. The public
call keeps the input bytes intact and marks the returned elements selected.
The menu applies the matrix to the current selection or to every element
when the selection is empty. The queue rewrite keeps the reference shape
conversions, 32.32 coordinate transforms, bitmap resampling, and compressed
point paths. Adam binds both entry points, `SpriteSetOrigin`, and the
circle, ellipse, rectangle and bitmap helpers after compiling `SpriteEd.HC`.
The editor transforms the selected elements in the existing queue. It
replaces the attachment only after it can pack the entire result.
`SpriteTransformBitMap` copies the full `DC2Sprite` allocation,
including END, before freeing the temporary image.

The kernel entry point in `GrDC.UCPP` and the sprite editor use the same
inline `Mat4x4MulXYZ` in `GrExt.UHPP`. It keeps the products and sums modulo
2^64, then takes the signed high word. The HolyC adapter reads all three
inputs before writing any output, including when arguments alias.

`SpriteEd.HC::SpriteTransformQue` builds a linked list of points for each
transformed PolyPt, then removes adjacent duplicates and encodes the path.
The C++ loop packs each direction as the points arrive. It compares signed
32-bit coordinates starting at (0,0), reads the live direction and offset
tables, and uses the original `Line` walk for gaps longer than two pixels.
The first endpoint duplicates the preceding point. Adjacent endpoints
require only the final point. For two steps, the arithmetic right shift
of the endpoints' sum gives the same midpoint as the high word of the
32.32 line walk, even for negative coordinates. The encoder writes each
complete byte once. Any final partial byte goes directly into the sprite.
A short path uses 128 bytes of local storage. Longer paths grow the buffer
as needed.

The sprite-code test compares the complete packed output for two matrices
against the pinned TempleOS DVD. The matrices exercise rotation, scaling,
reflection, shear, and translation. The editor test checks the saved bytes
after a selected transform, a canceled transform, and an all-element
transform.

The Sprite Main Menu drawing actions follow `SpriteMain.HC::SpriteMainEd`
and its drawing helpers. The editor replays preceding color, thickness,
shift, and planar symmetry elements at the sidebar's insertion point.
For sprite entries, `DocRecalc.HC::DocRecalc` records the tag's column
count in `max_col`. The editor uses that width to place its origin at
the end of the tag.
Point and flood fill add one element on a click. Lines, arrows, rectangles,
and circles finish on release. Ellipse and polygon collect extents before
rotation. The second drag reads the center, radii and side count back from
the packed I32 fields. The editor reapplies the current settings before
the final refresh on Exit or Abort.

`SMPolyPoint` uses the same direction encoder as `SpriteTransform`. Its
first comparison uses the full I64 starting position relative to the
origin. Subsequent points have the I32 values that `SpritePolyPtPlot`
would store in the queue. `SMPolyLineFamily` collects pairs of coordinates
until right-button release, then writes either pairs or triples with zero
Z. It restores the pen even when there are too few points to save. Both
tools read the current `SpriteElemQuedBaseSize` for the final allocation.
The drawing calls go through the kernel's existing HolyC exports
using module-side adapters in `SpriteMain.asm`. The drawing test compares
the saved attachment against TempleOS after changing color and thickness,
drawing around a sub-origin, and enabling and clearing symmetry. Run it
with `make test-sprite-drawing`.

`SpriteMain.HC::SMScrnBitMap` previews the inclusive drag rectangle above
other windows. It drops the screen zoom to 1 for the capture and restores
the previous zoom afterward. Both menu actions insert a bitmap at origin
`(0,0)`, with rows padded to a multiple of eight bytes. The transparent
action replaces the chosen color with `TRANSPARENT`. The GCC and Clang
builds and TempleOS saved the same 373-byte sprite stream under QEMU 8.2.2
with PC, `qemu64`, one vCPU, and 512 MiB. The test checks the saved bitmap
extents, pixels, and padding.

`SpriteMain.HC::SMTextFamily` uses a multiline DolDoc prompt for plain
text, boxes, and diamonds. It previews text as the pointer moves and inserts
an element on release, relative to the document sprite's origin. An
empty prompt returns to the menu without adding an element. The compiler
module contains the popup routines from `DocPopUp.HC` in
`Adam/DolDoc/DocPopUpGet.UCPP`.

`GrComposites.HC::GrTextDiamond3` uses the HolyC binary64 value of
`DIAMOND_SLOPE_MAX`. It is one representable step above the C++ value
of `2.75`, which affects the rounded outline at the slope limit.

`SpriteMain.HC::SMBitMap` uses the proposed extents or a drag rectangle
to convert the sprite to a bitmap. If the sidebar points to a bitmap, it
renders and replaces that element alone. The editor stores the position,
dimensions, and eight-byte-aligned pixel rows in the original packed format.
Aborting from the bitmap menu discards the bitmap edits and keeps the
conversion. Aborting from the Sprite Main Menu restores the attachment
from before the editing session. For a whole-sprite conversion after
`SPT_SHIFT`, Abort retains the position relative to the shifted origin.
Exit and Continue use the original document origin.

`Adam/Gr/SpriteBitMap.UCPP` translates the bitmap menu, drawing tools,
clipboard, undo snapshot, color replacement, trimming, outline and etch
passes, and GR export from `SpriteBitMap.HC`. It runs in the compiler module
and calls the resident graphics routines through HolyC adapters. The DVD
includes Terry A. Davis's unchanged `Doc/SpriteBitMap.DD` as the menu help.
Adam compiles his original `Adam/Gr/SpriteBitMap.HC` after `SpriteMesh.HC`
in `MakeGr.HC` order. For the shipped file, `GrInit4Cpp` installs
`ST_SPRITE_BITMAP_MENU` and Adam binds all seven functions to
`SpriteBitMap.asm`. Calling
`GrInit4` again creates a list in the caller's task and keeps the same
27 string addresses. The nine arguments to `SpriteBitMapEd` include the
unused document pointer, four separate bounds and the image pointer.
The adapter copies the image and bounds back on every return, including
`SPE_ABORT`. The `SPE_*` results come from `MakeGr.HC`.

`GrBitMapEdAddOutline` and `GrBitMapEdEtch` take a new `DCExt` snapshot
for each pass. In the interior, three eight-byte reads cover the
neighborhoods of six adjacent pixels. The editor uses the individual
offsets at the edges and whenever a program changes `gr_x_offsets` or
`gr_y_offsets`. Every selected pixel still goes through `GrPlot` in scan
order. This preserves brush placement, collision counts and the random
sequence used for dithering. `GrBitMapEdTrimToExtents` reads screen
bitmaps through `GrPeek` for window clipping and coverage.

`make test-sprite-bitmap` drives the editor from a DolDoc sprite. GCC and
Clang builds and the pinned TempleOS DVD wrote the same 162-byte sprite
after dragging extents, undoing a point, drawing a rectangle, pasting a
transparent clip, and trimming. The three runs also wrote the same 59-byte
sprite after selecting an existing bitmap, accepting the proposed extents,
and aborting a point edit. The replacement kept the following point element
and its coordinates. A HolyC probe also calls the outline,
trim, and etch functions and checks the resulting pixels and bounds.
It opens the bitmap menu directly, selects Trim to Extents,
and verifies the resulting pixel, bounds, and restored DolDoc entry flags
after returning to the Sprite Main Menu. A second direct edit trims the
image and then cancels the Line tool with Shift-Esc. The caller receives
the trimmed 1×1 image and its updated bounds alongside the abort result.
The probes used QEMU 8.2.2 with `-machine pc -cpu qemu64
-smp 1 -m 512 -boot d`, booting `build/sprite-code-test.iso` or the TempleOS
DVD through `Linux/TestBoot`. Use `--sprite-bitmap-reference` with the TempleOS
DVD to repeat the reference run.

`SpriteMain.HC::SMMesh` and `SMShiftableMesh` open the mesh editor from the
Sprite Main Menu. The C++ editor works on a copy when it opens an existing
mesh and replaces that element on save. A shiftable mesh stores its origin
before the vertex and triangle counts. The remaining mesh records use
12-byte vertices and 16-byte triangles. The original editor's in-memory
vertex, triangle, and frame records occupy 68, 64, and 312 bytes.

`Adam/Gr/SpriteMesh.UCPP` translates the mesh viewport, viewing angles,
selection, placement, clipboard, and transforms from `SpriteMesh.HC`.
Adam compiles Terry A. Davis's original `Adam/Gr/SpriteMesh.HC` after
`GrSpritePlot.HC`, as in `MakeGr.HC`. Its startup call to `MeshClipInit`
initializes `sys_clip_vertex_head` and `sys_clip_tri_head`. The editor
shares these queues with HolyC callers. Before loading `SpriteBitMap.HC`,
Adam binds all 44 mesh functions to the native entries in `SpriteMesh.asm`.
The original definitions and source maps stay available. If startup fails
later, `MakeGrAbort` restores the prior entries.

`MeshLoad` numbers vertices in queue order. A temporary array maps each
triangle index to its vertex. If that allocation fails, the loader uses
the original `MeshVertexFindNum` search. The standalone HolyC function
has no length argument and an unknown index yields a null vertex. The
editor rejects invalid indices before drawing. The menu also checks the
packed byte count. `MeshSave` resets the frame counts as it copies each
queue. Canceling `SpriteMeshEd` leaves the caller's byte count untouched.

`MeshCursorW` stops when the rounded correction is zero. At that point
the next iteration would repeat the same matrix operations. Other
positions keep the 128-iteration limit. `DrawIt` accepts a caller's
312-byte frame. Only the interactive editor keeps a lock outside the
frame. Each worker draws its share of the grid and triangles, then uses
`LOCK BTR` to clear its bit in the packed completion word. The drawing
task yields until the posted workers finish. A wrapper clears the bit
if a callback throws, so an interrupted draw can still release its frame.

`make test-sprite-mesh-editor` checks an existing mesh after swapping and
inverting axes and reversing its triangle. The probe also places vertices
in a shiftable mesh, forms a triangle, and duplicates it through the
clipboard. A direct HolyC call to `SpriteMeshEd` transforms its own
triangle and pastes the menu clipboard into the same mesh. The test
checks the resulting 112-byte mesh, the restored draw callback and a
second edit canceled with Shift-Esc. QEMU 8.2.2 used PC, `qemu64`, and
512 MiB. GCC matched the pinned TempleOS DVD with one vCPU, and Clang
matched it with two. Both
comparisons produced identical 71-byte and 135-byte sprite streams.
The probe checks the guest's processor count. Run `build/Linux/TestBoot --sprite-mesh-editor-reference
qemu-system-x86_64 TOS_Distro.ISO capture-dir 2` to repeat the reference
comparison with the pinned DVD.

## Directory listing

`Kernel/BlkDev/DskFind.UCPP` follows `FilesFind` and `FileFind` in
`DskFind.HC`. `FileSysRedSea.UCPP` reads a bounded directory extent,
exposes the first record as `.`, resolves the `..` cluster, and skips
deleted records. `DskStrA.UCPP` applies the case-sensitive wildcard,
exclusion, and file-class masks used by the reference. `DskDirA.UCPP`
sorts the returned `CDirEntry` records by the reference keys and emits
the `PutDirLink` macro. Flattened file-only lists clear parent pointers
when the corresponding parent records are freed.

`Dir` prints its Directory macro even in raw mode. It copies the first
result's full name before stripping the last component. That keeps the
original path intact during output. Both listings pass the column widths
to `Print` and use `PutChars` for the newline. `PutFileLink` includes the
link type in the format string, so a hook sees two arguments for a file
and four for a file with a line number. Raw links pass just the name and
optional line number. `DirectoryListing.HC` checks the text, argument
counts and callers on RedSea and FAT32 RAM disks.

The two `DirTreeDel` routines in `DskDirA.HC` free subdirectories before
the parent. Only the second version frees user data. `DirectoryCleanup.HC`
checks both orders with a heap hook. It also checks the destination heap
of `DirCur` in `DskStrA.HC` and the order in which `HomeSet` in
`DskDirB.HC` frees the old path, copies its replacement into Adam's heap
and releases the temporary name.

`DirNameAbs` and `FileNameAbs` in `DskStrA.HC` trim the input with
`MStrUtil`, copy it and format each component with `CatPrint`. A percent
sign in a directory name can therefore raise `StrPrint` before a file
operation opens the drive. `PathLookup.HC` checks the exception code,
caller names and saved frame pointers in fifteen cases. It also checks
which file wins when a local `.Z` copy and an uncompressed parent copy
both exist on RedSea and FAT32.

`DirFile` copies the first candidate for its default result. The original
leaves unsuccessful candidates allocated, even when a parent matches.
The public call preserves that heap usage. The editor's private
`DirFileChecked` helper frees those candidates. `PathFrames.HC` checks buffer sizes,
callers and release order for path, extension and string operations,
including the second copy that `MStrPrint` makes in `Kernel/StrPrint.HC`.

`Kernel/BlkDev/DskDirB.UCPP` follows `Dir`, `Cd`, and `IsDir` in
`DskDirB.HC`. `KDate.UCPP` supplies the `Date2Struct` conversion used
by the short listing. `Cd` visits each path component and retains the
valid prefix when a component fails. `DskDirContext.UCPP` ports
`DirContextNew` and `DirContextDel`, using the native `CDirContext`
record to save the task's drive, directory, and mask. `FilesFind`,
`FileFind`, and `IsDir` use those contexts to resolve RedSea DVD,
RAM, and mounted read-only FAT32 paths and restore the caller's working
directory. The Directory link in `Dir` opens the File Manager picker
through `PopUpCd`, following `Adam/DolDoc/DocPopUp.HC`. The native
implementation lives with the picker functions in
`Adam/DolDoc/DocPopUpGet.UCPP`.

The public directory commands call the HolyC allocator and string routines
through their own frames. `Cd` and `Drv` free the previous path before
installing its replacement. When the argument to `Cd` points into
`Fs->cur_dir`, the native routine copies it first so it can still read
the path after freeing that allocation. `DirContextNew` sizes its work
buffers from the untrimmed input. Only the first pattern in a list
selects a directory. `PathFrames.HC` checks 200 allocations and frees
across ten calls, including both changes to the root directory during
`IsDir("/")`. The private checked routines return errors to native
callers that still hold files or locks.

`FileNameForm` and `PopUpFileName` in `Adam/DolDoc/DocPopUpGet.UCPP`
follow `Adam/DolDoc/DocPopUp.HC`. They use the `CEdFileName` form and
allocate the returned string in the caller's heap when run as a popup.
`FileNameForm` caps an overlong default at the capacity of `CEdFileName.name`.

## FAT32 reads and writes

The HolyC adapters in `FileSysFAT.asm` and `FileSysRedSea.asm` pass a
`CDrv *` to `FAT32Init` and `RedSeaInit`. Both retain a lock the caller
already owns. As in Terry A. Davis's `FileSysFAT.HC` and
`FileSysRedSea.HC`, a direct call changes the drive in place. A failed
read leaves the fields already assigned, including a newly allocated
working sector. `RedSeaInit` checks both signatures. `FAT32Init` uses the
reserved sector count and two FAT lengths to calculate the data area.
The separate boot and partition scans still validate the volume layout
before publishing a drive.

[InitCalls.HC](../Linux/Fixtures/InitCalls.HC) runs 40 calls on private
RAM devices. It checks drive fields, buffers and locks, task switches,
and the arguments and return addresses on the stack after a throw.
The two-argument `FAT32Fmt`
entry takes a drive letter and a quick-format flag. It skips the prompt
and directory change in `Fmt` and retains the native safeguards for
read-only media and partitions backing mounted images.

Terry A. Davis's `Kernel/BlkDev/DskFmt.HC` chooses RedSea when `Fmt`
receives a FAT32 request for a RAM disk or a file-backed image.
`FileSysFAT.HC::FAT32Fmt` can write a FAT32 volume to either device
directly. `DrvTypeSet` visits partition tables only on ATA.
[Fat32RAM.HC](../Linux/Fixtures/Fat32RAM.HC) checks the two calls
separately on disposable RAM disks at offsets zero and three. It checks
the prefix, the end of the quick-format region, both FAT copies, FSInfo,
a chain that crosses a FAT sector and a remount.

On write protection, `RedSeaAllocClus` and `FAT32AllocClus` leave the
attempted changes in the selected sector. RedSea still has the run in
its free list because the failed write preceded the queue update.
FAT32 follows the new links past those clusters on retry. The native
drive cache records the failed allocation outside the guest's `CDrv`.
[RAMWriteRetry.HC](../Linux/Fixtures/RAMWriteRetry.HC) checks both
an immediate retry and a retry after `DrvFATBlkClean`. It also checks
that `DrvIsWritable` reports the read-only bit while `BlkWrite` honors
an explicit override on a RAM disk. A blocked format changes `fs_type`
before the first write fails. The old geometry and disk bytes remain
intact. `Fmt` selects the drive first, while the two direct entry points
leave the caller's drive selected.

`Kernel/BlkDev/FileSysFAT.UCPP` follows `FileSysFAT.HC` for `FAT32Init`,
`FATFromName`, `FATNameXSum`, `DirLongNameFill`, `FAT32CDirFill`,
`FAT32FileFind`, `FAT32FileRead`, and `FAT32FilesFind`. The disk structures
in `KernelA.UHPP` retain the reference's 512-byte boot and FSInfo sectors
and 32-byte directory records. Mounting checks the partition extent,
sector and cluster sizes, FAT capacity, root cluster, and FSInfo
signatures before exposing the volume. Cluster numbers map to the data
area starting at cluster 2. Internal byte-range reads reject invalid,
cyclic and short allocation chains. The HolyC whole-file entry follows
the block count instead. DOS modification timestamps convert to `CDate`.

`Kernel/KernelA.HH` places the `CFAT32FileInfoSect *fis` field at byte
112 of `CDrv`. The native compiler exposes that pointer and the packed
512-byte sector. As in `FileSysFAT.HC::FAT32Init`, a mounted FAT32
drive owns a resident copy. On a live drive `FAT32Init` reads the boot
record, first FAT sector and FSInfo in that order through `BlkRead`.
The direct call replaces the FSInfo buffer before reading the designated
sector. During partition discovery the root link usually fits in the
first FAT sector, so the mount can check it without reading that sector
twice. That scan treats `0xFFFF` as absent FSInfo. Drive deletion releases
the buffer.

`ATAProbe` and `ATAPIStartStop` expose the signatures in `Kernel/KernelC.HH`
and share the controller lock and PIO routines in `Kernel/BlkDev/DskATA.UCPP`.
The start/stop call accepts an absolute deadline in `tS` seconds and
records the time it issued the packet command in `CBlkDev.last_time`.
With a nonpositive timeout it uses the driver's finite polling bound.
The ATA report probe checks the two devices, the empty IDE units,
the stop and start commands, and the optical sector read after starting.

`Kernel/BlkDev/DskATA.HC` also defines routines that HolyC can
call by address. Their stack adapters are in `DskATA.asm`. The compiler
provides the command, status and register constants from `KernelA.HH`.

* `ATABlkSel` loads the high register bank first for extended commands.
  Its count includes the high byte even though the PIO driver normally
  sends at most 128 sectors. `ATACmd` sets `last_time` even for a NOP.
  The separate `ATANop` routine leaves the timestamp alone.
* `ATAWaitNotBUSY` and `ATAWaitDRQ` sample the requested status bit
  three times before yielding. They accept an absolute deadline in
  seconds. A nonpositive value disables the deadline. In
  `ATAPIStartStop` and the public `ATAPIReadBlks2`, the command owns
  the channel and pauses between samples. Its packet and data phases
  test DRQ alone. `ATAPIWaitReady` reads the status and feature ports
  in the order in `DskATA.HC`. The empty statement after the test
  means its result does not change a successful return.
* `ATAGetDevId` returns the device type. When asked to keep the record,
  it replaces the old pointer with a 512-byte IDENTIFY record on Adam's
  heap for an ATA disk and clears the pointer for an optical or missing
  device. A probe that discards the record uses stack space and leaves
  the caller's pointer alone.
* `ATAReadNativeMax` returns the last LBA and stores it in `max_blk`.
  It checks word 86 of the IDENTIFY record and uses the extended command
  when the control port is present. If both register banks return the
  same three bytes, it clears `BDF_EXT_SIZE` and keeps the low 24 bits,
  following the QEMU workaround in the original. The HolyC entry
  `ATAInit` uses this result for SET MAX and preserves an existing
  device lock. Automatic mounting still uses the user-addressable
  sector count from IDENTIFY and leaves the device limit unchanged.
* `ATAGetRes` clears the destination, handles a single data phase or
  a full transfer and drains any excess words. `ATAPIWritePktWord`
  takes a HolyC argument count followed by the words on the stack.
  The caller removes the arguments. The driver sends each low 16-bit
  word in big-endian order. `ATAPISetMaxSpeed`, `ATAPISeek`,
  `ATAPISync` and `ATAPIClose` use this packet format.
* `ATAPIReadCapacity` returns the last optical LBA and optionally stores
  the native sector size. It leaves the mounted device's 512-byte block
  limit and any existing caller lock intact. The internal mount helper
  converts the packet response to 512-byte blocks and retries a media
  change.
* `ATAPIReadTrackInfo` sends READ TRACK INFORMATION for the low 32
  bits of the requested block. The caller owns the 48-byte `CATAPITrack`
  response. HolyC keeps both members named `reserved` at offsets 4 and 34.
  Lookup finds the first. C++ calls the second one `reserved2`.
  The IDE entry uses the original single read and waits without a
  deadline for DRQ. On drives that reject the command, that wait may
  never finish. The test issues a timed request before calling the entry.
  AHCI uses the existing packet transport with a seven-second timeout.
  Firmware-only DVD access has no packet interface and returns null.
* `ATAWBlks` splits a request at `CBlkDev.max_writes` and adds each
  completed batch to `blkdev.write_cnt`. A call to `ATAWriteBlks` alone
  leaves that counter unchanged. On optical media `ATAWBlks` converts
  512-byte blocks to native sectors, keeps a caller's device lock and
  synchronizes the drive even for an empty request.
* `ATAPIWriteBlks` takes a native sector number and count. The raw IDE
  path follows the two seeks and the 0x04 and 0xAA packets in Terry A.
  Davis's `Kernel/BlkDev/DskATA.HC`. It transfers 32-bit words and counts
  the complete 512-byte blocks in each data phase. The outer `ATAWBlks`
  count is additional. The raw caller supplies complete native sectors.
  The higher-level `BlkWrite` rejects partial optical sectors because its
  source buffer can end at the last requested byte. It also rejects
  writes to a disc that backs another mounted image.
* `ATAPIReadBlks2` takes a native sector number, count, absolute
  deadline and optional device lock. The IDE entry makes one read
  attempt. `ATAPIReadBlks` reads a window around a 512-byte block
  range. It allocates before checking the count, uses the device's
  first drive for the volume and cache key, and takes the forwarded
  device lock separately for each IDE attempt. `ATARBlks` splits
  requests at `max_reads` and selects the disk or optical path for
  each batch. A direct read can use more than that limit in one
  window. [ATA reads](ATA.md) describes how the driver bounds the
  copy and handles failed transfers.

`DskATA.UCPP` reads ATA IDENTIFY capacity and LBA28 sectors using PIO.
`DskAddDev.UCPP` reads the primary MBR and follows extended links from
their base, counting nonempty entries in `CDrv.prt_num` in the order
used by `DskAddDev.HC::BlkDevAdd`. A [numbered mount](ATA.md#numbered-mounts)
stops at the requested entry, including an extended link. On a partial
remount, later drives retain their records. `BlkDevAddBootHD` selects a
single volume for the native boot partition setting and the AHCI write
window. The compiler exposes the 16-byte
`CMBRPrt` and 512-byte `CMasterBoot` records from `Kernel/KernelA.HH`,
including the four packed entries at byte 446. The standard DVD mounts
B and T. In `Kernel/BlkDev/DskAddDev.HC`, `BlkDevsInitAll` follows the
configured device list for every boot source. `MountIDEAuto` runs only
when the kernel configuration requests it. For tests that start with a
mounted partition, `KCFG_MOUNT_PRIMARY_HD` adds the primary IDE master
and assigns free drive letters starting at `C:`. FAT32 and
RedSea entries receive filesystem validation. NTFS and other disk types
keep their reference drive records for low-level access. ATA devices
retain the caller's write-protection flag, as in TempleOS. `DskBlk.UCPP` dispatches reads and protected
block writes to that device. `DskATA.UCPP` implements `ATABlkSel` and
`ATAWriteBlks` using LBA28 and LBA48 PIO transfers under a channel
lock. Each sector uses 128 doublewords, matching `RepOutU32` in
`Kernel/BlkDev/DskATA.HC`. `BlkWrite` uses the live `max_writes`.
The driver waits for the final BSY to clear without an extra FLUSH
CACHE command. As in `ATAWriteBlks`, a guest write checks DRDY and
DRQ before each sector and yields on each miss. The final busy wait
checks BSY three times before yielding. Early native byte writes can
run before the scheduler starts and poll with PAUSE.

A direct `ATAReadBlks` or `ATAWriteBlks` keeps the caller's interrupt
state during the transfer. If the call acquired the controller lock,
it releases it and yields on success, as `BlkDevUnlock` does in
`Kernel/BlkDev/DskBlkDev.HC`. A caller that already held the lock
keeps it. `AtaUnits.HC` checks both cases with a second task on the
same CPU and alternates transfers between two disks on one channel.

[The ATA probes](ATA.md#persistent-pio-errors) check the command
counts, final ERR and cached data on a failed write. Whole-file
writes on ATA use private entries inside `ClusBlkWrite` and
`BlkWrite`. They keep the guest frames and cluster order. They check
the final status before `FAT32FileWrite` or `RedSeaFileWrite` adds
the directory entry. A direct HolyC block or stream write keeps
the original return on an idle ERR.
Both drivers allow three retries during transfer. The native PIO
loop restarts each failed batch from its original sector and buffer.
If a failed command leaves the channel occupied, the driver resets it
under the same channel lock and reselects the drive before returning or
retrying. The byte-range helper preserves untouched bytes of partial
sectors. Raw writes require
the device to be writable or `BDF_READ_ONLY_OVERRIDE` to be set; the
read-only flag remains in effect for filesystem mutations.
The driver follows extended partition chains and uses multiple mode
when the device reports an active setting. It requires 512-byte logical
sectors. See [IDE addressing](ATA.md) for controller discovery and the
limits of the hardware tests.

The generic path and lookup helpers in `DskFile.UCPP` dispatch to either
filesystem; directory contexts, `Cd`, masks, recursive listings, whole-file
reads, and parent search use the same native `CDirEntry` ABI. Names follow
the reference's case-sensitive lookup and limited long-name support:
The HolyC entry points in `Kernel/BlkDev/FileSysFAT.asm` pass raw
records to `FileSysFAT.UCPP`. As in Terry A. Davis's `FileSysFAT.HC`,
`CDate2Dos` wraps the seven year bits and drops odd seconds.
`Dos2CDate` decodes the two words. `FAT32DirFill` adds the caller's
offset and fills a missing timestamp in the caller's record.
`FAT32CDirFill` subtracts the offset and keeps all 32 cluster bits.
Mounted writes use the same seven year bits, including the wrap at
the start of 1980 and 2108.

`FATNameTo` pads 11 bytes but keeps writing non-dot characters past
the third extension byte. A direct caller needs space for the whole
result. `FATNameXSum` and `FATFromName` read only the short alias.
The raw `FAT32DirFill` confines that alias to its 32-byte record and
uses at most two 13-character slots. The original loop can index past
`fat_long_name_map` for longer input. The mounted writer calls the
same formatter for new entries. Two names such as `Case.TXT` and
`case.TXT` produce identical short aliases. TempleOS distinguishes
them by their long slots. Other FAT readers may treat them as duplicates.

`DskDirB.UCPP` resolves the parent before calling `RedSeaCd` or
`FAT32Cd`. As in `FileSysRedSea.HC` and `FileSysFAT.HC`, these calls
look up one directory in the current drive. Only the caller changes
the path. A HolyC caller reaches `PrintErr` through the live filesystem,
`Cd` and `DirContextNew` frames. The optional `FileSysISO.HC::ISO1Cd` path
prints the name separately, before the error. The reference kernel's
`MakeBlkDev.HC` omits this filesystem.

Terry A. Davis's `Kernel/BlkDev/FileSysFAT.HC::DirLongNameFill` takes
the low byte of 13 code units from slot one and 12 from slot two. A zero
low byte ends that part of the name. The reader keeps this 25-byte prefix
even when the disk holds a longer name. Bit 6 starts a new name and
sets the checksum. Only continuation slots check the type, reserved
cluster field and saved checksum. The low six bits select the character
positions, so a gap in the ordinals need not discard the name.
Deleted and short entries clear the name but leave the checksum in
place. A checksum mismatch at the short entry selects the alias.

`FAT32FilesDel` uses the adjacent long entries even when lookup selected
the alias. The writer groups the deletion marks by sector, starting
with the short entry. For a damaged run longer than the VFAT maximum
of 20 slots, UnholyOS marks only the short entry. The pinned routine
walks back through the current and previous directory clusters.
[Fat32LongSlotProbe.HC](../Linux/Fixtures/Fat32LongSlotProbe.HC) checks
lookup across clusters 2 and 9, file contents, a directory listing and
the bytes around a deleted alias in a subdirectory.

`FAT32FileFind` and the write path check the attributes and name before
decoding the matching entry's cluster and timestamp. The HolyC entries `FAT32FileFind` and
`RedSeaFileFind` accept a drive, directory cluster, leaf name, result
pointer and flags. Unlike the higher-level `FileFind`, neither allocates
a full path. Both raise `FUF` before clearing the result if the flag
mask is invalid. The writer accepts up to 25 ASCII characters. Boot-time
selection of the active FAT and complete diagnostics remain pending.

On a mounted FAT32 drive, exact lookups and whole-file reads use the
selected FAT sector. `Kernel/BlkDev/FileSysFAT.HC::FAT32FileFind` calls
`ClusRead` for each directory cluster. `FAT32FileRead` calls
`ClusBlkRead` for the sectors covered by the file size. Both follow
the full 32-bit links. See [FAT32 reads](FAT32StreamRuns.md) for
the comparison with the original DVD.

The HolyC `FileRead` entry calls `RedSeaFileRead` or `FAT32FileRead`
through its own stack frame. Both readers call `Name2DirClus`, look up
the leaf and read complete sectors through `BlkRead` or `ClusBlkRead`.
They set the byte at the logical end to zero. The reported file size
is unchanged. A cold resident read retains these sector bytes in Adam's
cache. A cache hit copies only the logical bytes.
Internal byte-range reads and ISO9660 reads retain their existing bounds.
Like Terry A. Davis's `Kernel/BlkDev/DskFile.HC::FileRead`, the HolyC
entry tries the requested name and its alternate locally, then
searches all parents for each name in turn. Each pass opens its own
directory context. If a directory is missing, `Cd` reports the failed
component on each attempt. A successful directory change reaches the
raw reader, which unlocks the controller and drive even when the caller
already owned them. A resident hit bypasses the directory changes.
The raw readers clear their size and attributes after `DrvChk`.
`FileRead` leaves the caller's outputs untouched if the lookup, data
transfer or directory restoration throws. Both `FileRead` and
`FileWrite` restore through `DirContextDel`.

[WholeReads.HC](../Linux/Fixtures/WholeReads.HC) exercises 46 calls per
filesystem and checks the saved frames before leaving each catch block.
It also changes six FAT links in memory and checks six RAM transfers,
including a destination that overlaps the selected FAT sector. Run
`make test-storage-lifecycle` or the paired VMware document test.

`make -j2 test-storage-services` runs the I/O and file utility tests
on separate discs. Both include the same project prelude. The utility
disc also runs the ISO writers and all three tree error programs.
`make test-tree-errors` builds a disc with just those three programs.
For a single guest session, build `build/storage-services-test.iso`
and pass it to `build/Linux/TestBoot --storage-services qemu-system-x86_64`.
That run allows up to a minute and stops after 30 seconds without
another successful HolyC program.

Before the Adam server starts, internal `FileReadCpp` calls use
`FileReadBoot`. The compiler loads its opcode dictionary before it can
safely yield on a drive unlock. This early path walks the absolute
name and reports a missing file once. Once the server starts, C++
callers use the same directory search as HolyC.

`FAT32AllocClus`, `FAT32FreeClus`, `FAT32DirFill`, `FAT32DirNew`,
`FAT32MkDir`, `FAT32FilesDel`, and `FAT32FileWrite` follow the corresponding
reference allocation, directory, and whole-file operations. Allocation
checks the available chain before changing either FAT, retains the
reserved high bits and groups link updates by FAT sector. Each group
updates both copies and restores the primary sector if the mirror fails.
This follows the sector granularity of `DrvFATBlkClean` in TempleOS.
As in `Kernel/BlkDev/FileSysFAT.HC`, the free-space scan requires all
32 bits of a slot to be zero. A contiguous allocation records only the
first cluster and length. The release path checks the chain for cycles
and overlap with the root directory, keeping one sector at a time under
the drive lock. Only a fragmented chain needs a second walk to save the
cluster numbers for rollback. For a replacement, `FAT32ChainSafe` records
the cluster count and whether the links are consecutive. The release
uses those results while the caller holds the drive lock. Closing a stream
uses the same walk to check its byte length against the chain. No result
survives a change to the FAT. Deletion rechecks the chain if it printed
the file name, since an output callback can run during the print.

Terry A. Davis's `FileSysFAT.HC::FAT32MkDir` estimates directory space
by shifting the requested count plus two by `FAT32_ENTRIES_BITS`.
That shift multiplies by 16 even though an entry takes 32 bytes.
On the test volume, 40 requested entries reserve one 1,024-byte
cluster. `FileSysRedSea.HC::RedSeaMkDir` rounds 43 records of 64 bytes
up to six blocks for the same request. Both direct calls create the
child in the task's current directory. The separate path argument sets
the cluster in the child's `..` record. The native calls require a
writable current drive of the specified type and return failure when
allocation fails. The original routines return true after their catch
blocks.

Noncontiguous allocation starts after the resident FSInfo
recent-allocation hint. It records the last allocated cluster and
sets the free count to unknown. Contiguous allocation and freeing leave
the hint alone. Native allocation publishes its FSInfo update after
the sector write succeeds. Whole-file replacement
writes a new chain before replacing the directory entry and reclaiming
the old chain. Large file writes group contiguous clusters and yield
between PIO batches while the drive stays locked, so the desktop can
display write progress. Directory growth allocates and zeroes a cluster
before linking it. Deletion tracks adjacent long slots even across a
cluster boundary.

In `FileSysFAT.HC::FAT32DirNew`, HolyC evaluates the bit mask before
the subtraction in the available slot count. All 16 slots are available
at a sector boundary. Deleted slots followed by the end marker can
hold a longer name. An exact fit moves just the end marker into the next
sector or a new cluster. A name too large for the remaining slots goes
in the next sector, with the skipped slots marked deleted. The guest
writes those slots before it allocates the next cluster. The private
image builder can roll back an allocation failure.
[Fat32DirSlotProbe.HC](../Linux/Fixtures/Fat32DirSlotProbe.HC) compares
whole clusters against records from `FAT32DirFill` and checks that the
two case variants remain individually accessible.

`FAT32FilesDel` releases the chain of each matching entry. With
`del_dir` set it can remove a directory. `DelTree` visits its children
first. Recovery from failed writes is best effort. FAT32 writes support
RAM disks, writable images and writable ATA partitions.

An explicit `BlkDevAdd` call with `whole_drv` creates the initial raw
drive record that `DskPrt.HC` expects. It probes ATA sector zero and
exposes the device's capacity after `drv_offset` without requiring a
partition table. Reinitialization checks that this range still fits.
With `make_free` set, `BlkDevAdd` can remount a registered ATA device
at the same drive letters. It validates all selected partitions before
replacing that device's drive records. A failed validation, busy drive,
or drive letter owned by another device leaves the existing records in
place. `Kernel/BlkDev/DskAddDev.HC::BlkDevAdd` calls `DrvMakeFreeSlot`
as each entry is visited. Staging the replacement keeps the current
mounts usable when validation fails.

`Adam/ABlkDev/DskPrt.UCPP` follows `DskPrt.HC::DskPrt` for attached ATA
devices. It uses the reference cylinder size, 63-sector headers, three
primary slots, extended partition size, and EBR links. It remounts the
result and calls quick FAT32 format for each volume. The table writer
keeps the previous sectors until the new table mounts and attempts to
restore them after a write or remount failure. The command honors the
device's existing write policy. It rejects a plan with no primary slot,
which would place the reference's first EBR over the MBR at sector zero.
When the requested drive is absent, `DskPrt` calls `Mount(TRUE)`.
It allocates one `CPlannedDrv` per partition. The list stays on the
task heap through the confirmation and format calls. The command
unlinks and frees the entries in order when it returns.

`DskPrt.UHPP` shares the 25-byte `CPlannedDrv` layout with the compiler.
HolyC exposes both links, the block count and the primary flag, along with
the private definitions of `ROUND_DRV_TO` and `DRV_HEADER`. The entry point
in `DskPrt.asm` passes the argument count and a pointer to the fractions
on the caller's stack. The caller removes the arguments.

The DVD also carries Terry A. Davis's original `Adam/ABlkDev/DskPrt.HC`.
`make test-dsk-prt-source` compiles it in the guest and checks the primary
and extended partition records, FAT32 boot records, and a cold remount
on a disposable ATA image.

`Kernel/BlkDev/DskATA.UCPP` exposes the `U0` HolyC entry points
`ATAReadBlks` and `ATAWriteBlks` used by the original partitioner. They
address the registered device by absolute sector and share the native
PIO and controller locking. The raw read counts
transferred sectors, and the raw write leaves `blkdev.write_cnt` to
the higher-level writer, as in `DskATA.HC`. A successful raw write leaves
existing `BlkRead` cache entries visible until the caller invalidates
them. Both `ATAWriteBlks` and `ATAWBlks` leave the selected FAT sector,
pending edits and FSInfo in memory alone. The native driver still
checks other devices that alias the same backing store and protects
mounted image files. The adapters raise
`'BlkDev'` on rejected transfers and preserve the native write policy.

`Adam/ABlkDev/Mount.UCPP` follows `Mount.HC::Mount2` and `Mount`.
The four entry points in `Mount.asm` pass their HolyC frames to the
input, drive and document functions. `MountPorts` only calls
`ATARepFind` for a device number in the range printed by `ATARep`.
HolyC source links open `Adam/ABlkDev/Mount.HC.Z`.
`Mount2` is private. Its help index retains the trailing semicolon.

`Mount2` writes the device slot to the configuration before resolving
an ISO filename. A path exception leaves that line in a caller's document.
An exception also skips the interactive command's `DocDel`. Both paths
propagate [filename errors](DrivePaths.md) to HolyC. As in `Mount.HC`,
the final pair of filename buffers stays live until the loop ends.
An earlier pair can stay on the task heap after another ISO selection.

`Mount2` collects the selected drive settings and writes the HolyC calls
to the supplied configuration document or executes a temporary
document. A confirmed whole-device mount enables writes for that
ATA device so the initial format and the calling `DskPrt` can finish.
For an occupied letter, `make_free` remounts the same physical ATA
device. The rewrite keeps unrelated devices at their existing letters.
ATAPI registration starts with the reference `FSt_ISO9660` marker and
zero size. Reading a supported RedSea disc initializes the drive.
`DskATA.UCPP::ATARBlks` and `ATAPIReadBlks` implement the reference's
[DVD read-ahead and cache order](ATA.md#changing-an-optical-disc).
`DskCDDVD.asm` passes the HolyC drive and starting block to
`DskCDDVD.UCPP::ISOInitCpp`. Like `DskCDDVD.HC::ISOInit`, it starts at
the containing device sector and reads through `BlkRead`. A terminator
leaves the end of the attempted read in `size`. On failure the caller
sees `Drv` after the offsets and root are cleared. On a RedSea descriptor
the direct call sets the device limit from the volume size, subtracts
the drive offset and enters `RedSeaInit`. A nested read failure retains
the sector count from the last successful step. Even a failed
`DrvLock` clears the offsets and root. The automatic mount
checks the volume against the device limit before accepting it.

Boot probing and volume descriptor reads use `ATAPIReadBlks2` directly.
`DskCDDVD.UCPP::ISOInit` uses the packed `CISOPriDesc` fields. The reference
`DskCDDVD.HC::ISOInit` enters its descriptor switch only for `CD001`.
For a supplementary descriptor with a non-RedSea publisher, it keeps
`FSt_ISO9660`, records the root extent in optical sectors, and sets the
drive's logical size in 512-byte blocks. The allocation-sector cache is
reserved for RedSea media on this path. This enables `BlkRead` and the
raw image reader through the logical end of the disc. The pinned
`Kernel/BlkDev/MakeBlkDev.HC` includes RedSea and FAT32. UnholyOS also
uses `Kernel/BlkDev/FileSysISO.HC` for single-extent Joliet reads.
The [ISO directory checks](ISO9660.md#directory-dates-and-filenames)
cover the shared date record and filename conversion.
`DskClus.UCPP` uses the optical cases in `DskCluster.HC::ClusterNumNext`,
`Cluster2Blk` and `RClustersBlks` for the [ISO file stream](ISO9660.md#optical-file-streams).
`DskCFile.UCPP` keeps the HolyC buffer and cursor visible. Private copy
handles read linear extents directly. `DskCopy.UCPP::DelChecked` reports
the unsupported filesystem before restoring the caller's directory.
UnholyOS reports the same diagnostic for other identifiers, clears drive
geometry before probing, and restores the physical capacity if the RedSea
header fails validation. On this media-change path a rejected descriptor
leaves the drive size at zero.
The supplementary volume extent must fit the physical media, and its
root must lie inside the declared volume.
READ CAPACITY handles the removal and medium-change sense responses that
QEMU can return in sequence after a swap. It reads the sense data with the
controller held and retries each response once. `DskDrv.HC::DskChg` calls
`ATAInit` before rereading the descriptor.
`Kernel/BlkDev/DskAddDev.UCPP::BlkDevsInitAll` allocates the device
and drive tables and sets up the 26 letter mappings. As in Terry A.
Davis's `DskAddDev.HC`, calling it again leaves the previous tables
allocated. A task can still hold a pointer to an old drive. Native RAM
ownership and FAT cache records follow each pair of tables without
changing the guest record sizes. The guest packer uses compact drive
records for `Mount2` output and compiles custom `kernel_cfg->add_dev`
documents with the HolyC compiler.

`Kernel/KCfgImage.UHPP::CKCfgInput` reads integer expressions from
`Kernel/KCfg.HC::KCfgNew` and `Adam/ABlkDev/Mount.HC::Mount2`. As in
`Compiler/Lex.HC::Lex`, the digit before a binary or hexadecimal prefix
contributes to the value. For example, `1b01` gives 5 and `1xFF` gives
511. The packer requires at least one digit after the prefix and rejects
literals wider than 64 bits. It recognizes a
[subset of KernelA.HH constants](KernelConfiguration.md#compatibility-limits)
and checks the final result against the destination field.

`Adam/ABlkDev/Mount.HC::Mount2` reads a leading number with `Str2I64`
to select a reported device. For an explicit port it copies the input
into the assignment to `bd->base0` or `bd->base1`. `CKCfgInput::Device`
evaluates that expression before checking the native 16-bit boot
fields. The original `CBlkDev` holds 32-bit values. The packer leaves
room for `ATAR0_CMD` and, on ATA, `ATAR1_CTRL`, as used by
`Kernel/BlkDev/DskATA.HC::ATABlkSel`. A blank DVD selection emits
`GetBaseUnit(bd);` and takes a different path through the packer.

`CKCfgInput::CharConst` follows the character loop in `Compiler/Lex.HC`.
It keeps an unknown escape as two bytes and treats a pair of dollar
signs as one. `CKCfgInput::Layout` follows `PrsSizeOf` and `PrsOffsetOf`
in `Compiler/PrsExp.HC`. Each dot adds a member offset. A size query
uses the last member's full extent, including any array dimensions.
The guest uses `Compiler/PrsExp.UCPP::PrsLayoutCpp` to walk the current
task's class and member records. It calls the same size routines as the
parser for functions, exports and globals. It accepts a bare class
member offset and requires `offset` for a global member. As in
`Compiler/Lex.HC::lex_ident`, a definition replaces the identifier in
the token stream. `Compiler/Lex.UCPP::LexDefineCpp` looks it up in
the task's hash table. `CKCfgInput::Space` returns to the previous
input when the replacement text ends. This keeps the operator order
when the expression crosses a definition boundary.

`Kernel/KCfgMembers.inc` takes these values from the packed C++ records
so the host packer can resolve the [supported types](KernelConfiguration.md#compatibility-limits)
before the guest symbol table exists. The `U0` marker `CDirEntry.start`
uses the offset of the next field, `attr`, because C++ has no zero-byte
integer type. The same rule places `CKernel.start` at `boot_base`.
The native `gdt_align` bytes correspond to the alignment directive in
`Kernel/KernelA.HH`. HolyC code can query the aligned `CKernel.sys_gdt`
and its members, but the padding has no HolyC name.

`CKCfgInput::Integer` follows the operator order in `Compiler/CInit.HC`.
It saves the middle value of a comparison chain in a local variable
where `Compiler/PrsExp.HC` emits `IC_PUSH_CMP`. This lets the host packer
evaluate chains without generating code. Parentheses start a new chain.
As in `Compiler/OptLib.HC::OptFixupBinaryOp1`, an unsigned operand
selects unsigned division, remainder, comparison and right shift.
Unary minus makes the result signed, as in `Compiler/OptPass012.HC`.

`CKCfgInput::Math` follows the bit scans in `Kernel/KernelB.HH` and
the byte swaps in `Kernel/KMisc.HC`. The standalone packer counts bits
in parallel within a word because it runs without the kernel's
`set_bits_table`. [ConfigBits.HC](../Linux/Fixtures/ConfigBits.HC)
checks each single-bit value and its complement, the boot records
and the expressions used to configure RAM drives.

For `Kernel/KUtils.HC` and `Kernel/KMathB.HC`, the signed routines keep
the reference remainder rules. For example, `RoundI64(-5,4)` gives -4
and `FloorI64(-5,4)` gives -8. `CeilI64(-1,4)` gives -4 because it tests
the sign before adding 3. `CKCfgInput::Scale` leaves the pool calculation
to `Kernel/Mem/MemPhysical.asm::Scale2MemHC`. The host check in
`Kernel/KCfg.UHPP::KCfgScale2Mem` uses the same low 64 bits of the
product and signed division as `Kernel/Mem/MemPhysical.HC::Scale2Mem`.

`Kernel/KMain.HC::SysGlblsInit` inserts the cache expression into
`DskCacheInit`. `Adam/ABlkDev/Mount.HC::Mount2` emits a block count
minus one for RAM drives and writable images. The native packer folds
constant subexpressions and leaves a standalone `Scale2Mem` in the
three original sizing fields. For other calculations that need the boot
machine, `CKCfgInput` writes the operands and operators in postfix order.
`KCfgBootSize` in `Kernel/KMain.UCPP` reads them when each size is needed.
`KCfgApply` implements the integer operations for both paths.

The boot record in `Kernel/KCfgBoot.UHPP` and `Kernel/KStart32.asm`
has 26 slots to match `BLKDEVS_NUM` in `Kernel/KernelA.HH`. Each
`Adam/ABlkDev/Mount.HC::Mount2` entry takes one slot. The first device
still starts at byte 200. With 26 entries, the path buffer starts at
byte 1,032. The `CFG5` record takes 3,080 bytes in all. When repacking
a kernel the packer checks both its signature and its record size.
`CFG2` through `CFG4` keep eight slots in 744 bytes. `CFG1` has eight
shorter slots in 384 bytes and no path buffer.

An otherwise invalid minimum of `U32_MAX` identifies a calculation. The
maximum holds its length and the limit holds the offset into
`CKCfgNames::paths`. A zero byte follows each calculation. The kernel
checks the bounds and operand count. The `KEX1` marker identifies
kernels that can read these expressions. The offsets of `HDV1` and
the configuration signature relative to the entry point stay fixed.

`KHC1` before `KEX1` marks kernels that can call a compiled size
expression. A minimum of `U32_MAX-1` selects this path. The length counts
code and literal data. The offset points to the first instruction at a
16-byte boundary in the target kernel. The guest image writer in
`Compiler/Native/NativeKernelImageIO.UCPP` expands the caller's definitions
and layout queries, then gives `Compiler/CMain.UCPP::CmpBufBinCpp` the
expression and the declarations it needs. `CmpBuf` and `AOTBinMake` use
the usual HolyC calling convention and relocation records. `BootCode`
resolves imports against the target kernel's exports before the packer
moves them past any embedded drive. Absolute sites use the address of
the code in that image. The compiler's own symbol addresses never go
on the DVD.

`KMD1` before `KHC1` adds the `StreamDoc` path from
`Kernel/BlkDev/DskAddDev.HC::BlkDevsInitAll`. If a statement falls outside
the `Mount2` format, `KernelImageMount` compiles the entire document.
The private function starts with `CBlkDev *bd` and `I64 i=DRVS_NUM`, the
value left by the drive table loop. It uses the declarations in
`KernelA.HH`, `CompilerA.HH`, `KernelB.HH`, `KernelC.HH` and `KExts.HC`.
`GetBaseUnit` has its own import because the original function precedes
`BlkDevsInitAll` in the same file.

The first drive letter is then 0xFF. Its block count record holds the
code marker, length and offset. The function can use the rest of the
2,048-byte buffer after the cache program and alignment padding.
`BlkDevsInitAll` calls it once after any `MountIDEAuto` call, before
choosing the current drive. The guest image writer still uses individual
drive records for ordinary `Mount2` output.

`Kernel/KCfg.HC::KCfgAddDev` chooses the account drive before calling
`Mount2`. `KCfgImage` accepts A and B when the configuration includes
that RAM drive. `Demo/AcctExample/TOS/TOSCfg.HC::TOS_DVD_DBG_CFG` uses
A this way. As in `Kernel/BlkDev/DskAddDev.HC::BlkDevAdd`, mounting the
drive during startup lets `BootRAM` reuse an existing RedSea volume.

`DskAddDev.HC::BlkDevLockFwdingSet` groups ATA and ATAPI devices by
command port. An ATAPI alias registered with control port zero shares the
same controller lock as a device registered with an explicit control port.
The generated `GetBaseUnit` call probes for the boot disc before
prompting for ports. `KCfgImage` carries the guest's `CFG_DONT_PROBE`
setting to `kcfg_dont_probe`. When set, `GetBaseUnit` goes straight to
the prompt.
An explicit ATAPI replacement uses the same drive letter when the drive
can be released. The native checks reject replacement through remapped
letters or while a drive is locked or backs a mounted image.

`Kernel/KMain.HC` emits a zero-filled gap and a `BINFILE` after
`SYS_KERNEL_END` for `CFG_DBG_DISTRO`. The native linker places
`SYS_KERNEL_END` at the original patch table. `NativeKernelDistro` in
`Compiler/Native/NativeKernelImage.UCPP` inserts the expanded file and
moves the patch records without changing the exported addresses.
`Kernel/KStart16.asm` reads the new offset through GS as in
`Kernel/KStart16.HC`. The `CFG4` and `CFG5` signatures distinguish this
entry code from earlier kernels with a fixed table address. Byte 14
of the configuration record marks a packed distribution.

`make test-native-kernel-image` checks the last usable byte before the
DVD loader and rejects an overlapping or oversized payload. The guest
packs the same compressed input from an ELF and an installed kernel.
After a cold boot the test reads the expanded bytes at
`SYS_KERNEL_END+16` and checks `SYS_BOOT_PATCH_TABLE_BASE`. This test
uses a nine-byte payload. It does not mount a debug RAM disk.

`DskFmt.UCPP` follows `DskFmt.HC` for `Fmt` and partition type updates.
`FAT32Fmt` in `FileSysFAT.UCPP` uses the pinned sector-per-cluster
thresholds, boot record, FSInfo signatures, two FAT copies, and root
cluster allocation. `BlkWriteZero` in `DskBlk.UCPP` clears the metadata
region for a quick format or the entire partition for a full format.
The ATA FAT32 formatter accepts mounted FAT32 and RedSea volumes and the
type `01` entries that `DskPrt.HC` prepares for formatting. Volumes below 65,525 clusters
use the boot record and sector layout written by the pinned formatter.
The native formatters use the `CDrv` overload of `DrvTypeSet`. It checks
the full partition chain and updates the active and type bytes in the volume's
own MBR or EBR record. It rejects writes when the chain loops, overlaps,
or extends beyond the device. The mount path retains validated partition
entries when traversal encounters a bad link. `Fmt` honors confirmation
and checks the device's write protection.

The HolyC entry in `DskFmt.asm` takes a drive letter and a 64-bit file
system type. `DskFmt.UCPP::DrvTypeSetCpp` follows `DskFmt.HC::DrvTypeSet`
and counts only data partitions from `first_drv_let`. It uses raw ATA
reads and writes. A repeated table or a chain longer than `DRVS_NUM`
ends the search so a cyclic image cannot hang the guest. For an invalid
type the C++ routine returns a private negative status. The assembly
entry raises `Drv` with the original HolyC frame still on the stack.

The HolyC `BlkWriteZero` entry and both formatters follow
`Kernel/BlkDev/DskBlk.HC`. They write up to 2,048 sectors per call to
`BlkWrite` and yield after every batch, including the last. Larger
requests on devices other than RAM disks set the first progress bar to
`Zeroing`. A block exception leaves the last completed count visible.
The native entry still frees its temporary buffer. Write protection
takes precedence over an invalid block range. `DiskCacheProbe.HC` checks
zero and negative counts, two batches, protection and the adjacent blocks.

`Fmt` selects the drive with output suppressed before the first write.
The formatter holds the drive lock and sets the filesystem type before
zeroing. After the formatter returns, `Fmt` invalidates the drive cache
and selects the drive again. Both ATA formatters validate the partition
chain and mark the matching entry active with FAT32 type `0x0B` before
writing the volume. This includes `FileSysRedSea.HC::RedSeaFmt`. Its boot
record carries RedSea signature `0x88`. On a mounted FAT32 partition, both
formatters use the partition entry's sector count. An I/O failure can
leave the disk partly formatted.

`RedSeaFmt` writes a provisional boot record with root zero, initializes
the volume, reserves the first bit and allocates the root extent. It then
rewrites the boot record and writes the root in a single transfer.
`FAT32Fmt` writes the initial FSInfo and boot sectors, initializes the
volume, then allocates clusters 1 and 2. Each allocation flushes both FAT
copies and the allocation hint. Both formatters reload the final volume.
The initial RAM and image mount builds the drive before publishing it.
Its reads and writes use the permanent slot for cache entries.

`DskPrt` calls the public `Fmt` entry. `Fmt` saves the output setting
before confirmation, calls `Drv` with output suppressed, restores the
setting and calls the selected formatter. A cyclic or overlapping ATA
chain leaves the volume unchanged and prints `Format Failed`. This guard
applies even when the mount found the drive before reaching the bad link.

In the guest, `RedSeaFmt` calls `BlkWriteZero`, `BlkWrite`, `RedSeaInit`
and `ClusAlloc` through their HolyC entries. A heap callback can see both
initializations, the two bitmap writes and the free list built for the
first allocation. The bitmap reserves its own cluster before the volume
has a root. The formatter closes this allocation window before it writes
the new root cluster to disk. A caller can map a private `CDrv` through
`let_to_drv`. For that drive the provisional geometry comes from the
boot sector instead of the mounted drive table.

[FormatFrames.HC](../Linux/Fixtures/FormatFrames.HC) checks 54 allocation
and release events per format, including the requested sizes, matching
buffers and the callers up to `Fmt`. It runs a quick format at sector zero
and a full format at sector eight with a three-block root. Both runs
also check the task's exception chain, stack and drive ownership.

`make test-redsea-format` checks a quick format of a primary FAT32
volume smaller than its partition and a full format of a logical
partition. It checks the raw records and bytes outside each volume,
reboots both disks and converts the primary RedSea volume back to FAT32.
[FormatProgress.HC](../Linux/Fixtures/FormatProgress.HC) checks the same
entry points on a RAM disk and a 4,097-sector image. A second task reads
the progress counters, filesystem type, ownership and file position at
the yields. The test also interrupts a write after 2,048 sectors,
compares the bytes of a protected image and checks both locks on return.

## File streams

`Kernel/BlkDev/DskCFile.UCPP` follows `DskCFile.HC` for `FOpen`,
`FSize`, `FBlkRead`, `FBlkWrite`, and `FClose`. The native `CFile`
record and HolyC class share the reference's 168-byte layout. `FOpen`
sets `FF_CONTIGUOUS` on RedSea streams, including compressed files whose stored
bytes and final block padding are accessed directly. RAM streams support
preallocation, `w` replacement, `w+` updates, and metadata changes on
close, including preservation of the original timestamp. The containing
directory must already exist.

DVD reads, RedSea RAM streams and FAT32 streams on ATA and RAM share this
interface. Ordinary RedSea writes require a preallocated extent. FAT32
noncontiguous streams can allocate and extend their cluster chains on
demand. Preallocated and contiguous streams also support bounded writes.
`FSetClus` tracks the current cluster and flushes a dirty buffer before changing clusters or
closing. Reads from the current dirty cluster use the buffered data.
Close commits size and timestamp changes to the directory entry. An
explicit contiguous FAT32 stream requires the `.C` extension and checks
the chain before accessing its blocks. FAT32 mutations remain subject to
the explicitly writable device policy. For a read-only stream, `FOpen`
derives `max_blk` from the file size. The HolyC block calls check
`max_blk` on each request. Changing `de.size` later affects `FSize`
without moving that limit. Native copy handles also check the stored size.
A read starting in the cached cluster can reuse its bytes across block
boundaries without walking further links. A finite cluster load leaves the rest of the buffer
unchanged. Closing a dirty handle writes the whole cluster, including
those leftover bytes. [FAT32 stream reads](FAT32StreamRuns.md) gives
examples for both behaviors from `DskCFile.HC`.

If a HolyC caller clears `FF_CONTIGUOUS`, RedSea also takes the buffered
path through `FSetClus`. The first write to an empty stream allocates
one cluster. A write to the current cluster stays in `clus_buf`. Changing
clusters flushes that buffer, and `FClose` writes the last one. If the
device becomes read-only, the flush raises `BlkDev` and leaves the
dirty cluster in the handle for a retry. A forward write seek follows
each link separately, preserving the yields in `DrvUnlock`.

Buffered FAT32 reads and writes follow the selected FAT copy in
`DskClus.UCPP::ClusNextFAT`. The HolyC `FBlkWrite` entry follows
`DskCFile.HC` by starting at the buffered cluster for forward seeks.
It allocates a missing first cluster into that buffer, extends a seek at
the end of the chain and requests each further cluster after filling the
previous one. Native copy callers still validate and prepare the whole
chain before writing. See [FAT32 stream cursors](FAT32StreamRuns.md#empty-streams-and-buffered-writes).
For aligned transfers, `FileSysFAT.UHPP::FAT32StreamRun` uses the selected
sector's resident links. `FSetClus` retains the attempted read or pending
write when the drive ends inside a cluster. See the
[retry cases](FAT32StreamRuns.md#retrying-a-failed-transfer).
`DskCache.UCPP::DskCacheClusterRun` splits reads where a single call to
`RCache` would skip a cluster's leading or trailing hit. The
[cache test](FAT32StreamRuns.md#cached-sectors-inside-a-run) covers all
256 cache patterns for four two-sector clusters through both `FBlkRead`
and `FileRead`.

On a persistent ATA fault, the HolyC stream path repeats the failed
run one cluster at a time. This lets `FSetClus` expose the failing
cluster and keeps unread bytes in the caller's buffer intact.
The [stream fault probe](FAT32StreamRuns.md#ata-errors-inside-a-stream)
also checks the final dirty cluster after an idle write error.

For a contiguous file, `Clus2Blk` runs before the locked block request.
If the drive shrinks while the file stays open, the block call raises
`Drv` without advancing `fblk_num`. A disabled drive still permits
a hit in the current buffer. A miss can raise in the cluster walk,
the old buffer's flush or the new buffer's read. The saved callers
identify which step failed. Native copy and image callers receive
a failure result.

[StreamRecovery.HC](../Linux/Fixtures/StreamRecovery.HC) opens the same
file through independent handles on a RedSea RAM drive and on FAT32 with
one and two sectors per cluster. A buffered reader can keep its old bytes
after a writer flushes. Two dirty handles keep separate buffers, so closing
them in reverse order leaves the first writer's data on disk. A reader
that stays open across truncation keeps its original size and block limit.
These tests interleave operations in one task.

`FSetClus` selects the new cluster before reading it. After a failed read,
a retry on that cluster copies the old buffer. Switching clusters forces
a fresh read. A failed flush leaves the buffer dirty. A failed directory
write leaves the handle open with the buffer already clean. The probe
retries both operations and checks the bytes, lock state, file length and
timestamp with `FF_USE_OLD_DATETIME`.

The HolyC `FOpen` entry raises `Drv` for an invalid drive and `File` when
a FAT32 contiguous stream is requested without the contiguous filename
attribute, following `Kernel/BlkDev/DskCFile.HC::FOpen`. An ordinary miss
frees the temporary file and name. A throw skips the remaining frees.
C++ callers retain the null-returning open path, including the
optical-image module. The FAT32
cluster probe checks both read and write rejection, unchanged file
contents and successful ordinary opens.

On a drive with an unsupported filesystem, the read path still calls
`FileFind`. A write first calls `Del`, or `FileFind` for an update.
Without preallocation both write modes return a handle with `FF_WRITE`,
`FF_NEW_FILE` and `FF_NEEDS_WRITE` set. `FClose` then reaches `DirNew`
and reports the unsupported format. A positive block count reaches
`ClusAlloc` first and raises `Drv` during open. The handle cannot transfer
data on an unknown filesystem. `UtilityCallers.HC` checks both paths on
an empty RAM drive. It also checks the different stacks for a plain copy,
a change of compression and a direct call to the `CopySingleZ` export.

For a writable drive, `DskCFile.UCPP::FOpenNew` follows the same
`Del`, `DirContextNew`, `ClusAlloc`, `DirNew` sequence as
`Kernel/BlkDev/DskCFile.HC::FOpen`. A missing parent produces two
diagnostics for `w`, one for `w+` and none for a read. A failed
allocation raises `Drv` in the destination directory. The old file
is already gone. An update of an existing file skips allocation.
`Kernel/BlkDev/DskCopy.HC::CopySingle` reaches the same failure
before printing its copy message. The source survives a failed move.

The translation limits a replacement to a single file. It rejects
deletion masks, directory targets and lengths that cannot fit the size
field. FAT32 creation still requires a representable name of at most
25 bytes. [StreamOpenNative.HC](../Linux/Fixtures/StreamOpenNative.HC)
compares the RAM disk before and after rejected opens. The DVD builder
retains a separate aligned allocation for the boot kernel.

On a write-protected RedSea or FAT32 drive, `DskCFile.HC::FOpen` can
open an existing file with `w+` or prepare an empty file without allocating
space. The first operation that writes to the device raises `BlkDev`.
With `w`, replacing an existing file reaches that write in `DskCopy.HC::Del`.
With a positive block count, creating a file can reach it in `ClusAlloc`.
The caller sees the selected directory after either exception. An empty
stream can fail on `FClose` instead. Its handle survives so the caller can
retry. The raw copy path follows the same destination open rules.
Native image creation still checks writability at open.

The HolyC stream path keeps the pending RedSea bitmap or FAT links in
`CDrv.cur_fat_blk` after a protected allocation fails. RedSea first checks
for a free extent and raises `Drv` if none fits. A buffered FAT32 write
can fill the current cluster before requesting another. Failure to grow
leaves that buffer dirty and preserves the original file size and block
position. [StreamOpenProbe.HC](../Linux/Fixtures/StreamOpenProbe.HC)
checks those states against the disk sector on a RAM drive and a disposable
ATA snapshot in `make test-fat-sector-cache`.

FAT32 chain validation follows each link in order and checks for cycles with
a moving checkpoint. `DskDrv.UCPP::DrvFATLoad` reads through the drive cache,
as `DskDrv.HC::DrvFATBlkSet` does through `BlkRead`. Zero-filling a file
groups consecutive, sector-aligned clusters into writes of up to 128 blocks.
Partial sectors use read-modify-write. A fragmented chain starts a new write
at each gap.

`Kernel/BlkDev/DskCopy.UCPP` follows `CopySingleZ` and `CopySingle` in
`DskCopy.HC`. Equal filename attributes select the raw block-stream path
with a 128-block buffer. Attribute changes select `FileRead` and `FileWrite`
to expand or encode data. Both paths preserve the source timestamp; the
stream path also preserves the logical file size and attributes. `FileAttr`
is in `DskStrA.UCPP`, and native HolyC receives the typed `FileRead`,
`FileWrite`, `FileAttr`, and `CopySingle` signatures. The address-only
`CopySingleZ` export in `DskCopy.asm` enters the whole-file path directly.
It reads the source before opening the destination, including when both
names refer to the same file. `CopySingle` rejects that case first.

The raw copy calls `FSize` on the input and closes the output first.
A throw skips the remaining calls to `FClose` and `Free`, just as in
`DskCopy.HC`. The task keeps the open handles and copy buffer. A failed
`CopySingleZ` write leaves its decoded source in the task heap. The
caller can retry `FClose` on a handle it supplied itself.

On a protected destination, `DskCopy.HC::CopySingle` tries to open the
output before it prints the copy message. Replacing an existing file
raises `BlkDev` during deletion. A new nonempty file reaches the same
exception in preallocation. A new empty file opens successfully, so the
message appears before `FClose` fails to publish its directory entry.
The caller can still inspect the selected destination directory. A
failed `Move` leaves the source intact.

The terminal menu in `Adam/DolDoc/DocTerm.HC` uses the same `Copy`,
`Move`, `Del` and `Type` entries as the command line. In `ADskA.HC`,
`Move` calls `Copy` before deleting the source. Each directory adds a
`CopyTree2` frame. Both copy paths reach the HolyC `CopySingle` entry
and use the stream's current cluster on successive 64 KiB transfers.
The ISO builder calls the same `CopyTree` entry. `DrvDVDBoot` records
the name of a large boot file on the output drive so `FOpen` can align
that file. During image creation `CopySingle` checks both block transfer
results. A short copy drops the tree count below the expected total.
Ordinary copies ignore the status as in `DskCopy.HC`. A thrown error
can still leave a partial destination.

[CopyCalls.HC](../Linux/Fixtures/CopyCalls.HC) checks the saved return
addresses and frame chain on protected RedSea and FAT32 RAM disks.
It includes a compressed destination, an existing file, nested directory
copies, a wildcard and a move. The failed move keeps the source. The
test also checks the destination bytes, active directory and disk locks.

`Kernel/BlkDev/DskBlk.UCPP` exposes the HolyC `BlkRead` and `BlkWrite`
exceptions from `DskBlk.HC`. A request outside the partition raises
`Drv`. A protected write raises `BlkDev`. The adapter raises after the
transfer releases any lock it acquired. A caller that owns the drive
before the call keeps that lock. Native callers receive a Boolean result.

The DVD includes Terry A. Davis's original `Demo/Dsk/DskRaw.HC` and
`Demo/Dsk/FPrintF.HC`. `make test-disk-demos` opens the original export
form, checks the directory macro and file links in the saved tree, and
reads a known sector beyond the demo's temporary partition boundary.
Both builds and pinned TempleOS saved the same 168-byte tree and read
sector 511 in QEMU. The block probe also checks the exception tags,
preservation of the caller's lock, and zero-block operations.

`Del` in `DskCopy.UCPP` resolves a directory context and calls
`RedSeaFilesDel` or `FAT32FilesDel`. Both match the mask and print the
requested deletion message before attempting the directory write. A
protected drive with no match returns zero. On the first matching entry,
the HolyC call raises `BlkDev` after releasing the drive. The delete
routines in `FileSysRedSea.HC` and `FileSysFAT.HC` call `DrvUnlock`
even if the caller already held the lock and even if no file matched.
`FilesDelGuest` does the same for HolyC calls and keeps any outer
`BreakLock`. This affects `FOpen(name,"w")`, which calls `Del` before
creating the file. Opening an existing file with `"w+"` skips that step.
`RedSeaFilesDel` in `FileSysRedSea.UCPP` marks matching directory
entries deleted and releases their contiguous extents in the allocation
bitmap. It excludes dot names, counts files only, and deletes directories
only when requested. As in TempleOS, `Del` with `del_dir` set releases
the directory itself. Use `DelTree` to reclaim the descendants too.

`DirMk` in `Kernel/BlkDev/DskDirB.HC` checks for an existing directory.
A file with that name can still be replaced. As in Terry A. Davis's
`FileSysRedSea.HC::RedSeaMkDir` and `FileSysFAT.HC::FAT32MkDir`, the
guest calls `FileWrite` with `RS_ATTR_DIR` before filling the first
block or cluster. A direct `FileWrite` leaves the supplied bytes intact.
The raw directory constructors use the task's working directory for
the new name and the explicit path for the parent cluster. RedSea
reserves three extra entries. FAT32 adds two and shifts the count by
`FAT32_ENTRIES_BITS`, estimating 16 bytes per entry. The shifts on
both filesystems discard high bits before rounding. For example,
`I64_MAX` entries request one block on the test drives. The native
writer rejects a zero-byte extent before storing the dot entries.

During creation the guest holds `BreakLock` through the final write.
On a protected volume the allocation sector can stay dirty after the
flush throws. The guest unwinds through the original writers and leaves
the task in the parent. For native callers, `ProtectedMkDir` reports the
pending exception to `DirMkChecked` and `CdChecked`.

[MakeDirectories.HC](../Linux/Fixtures/MakeDirectories.HC) checks 36
directory calls per filesystem, including replacement, raw bytes, dot
entries, preallocation, task switches and exception frames. It also
checks short writes on each side of a sector boundary with and without
space for a full final sector. Run
`make test-storage-lifecycle` or the paired VMware document test.

`Adam/ABlkDev/ADskADump.UCPP` follows the opening of `ADskA.HC` for `DBlk`,
`DClus`, and `Dump`. It loads with the compiler module to use `DocD` and
keeps the public HolyC read and write calls, including their exceptions.
The heap hooks see `DBlk`, `DClus` or `Dump` above `DocD`. They also see
`DClus` when it prints the cluster number and `Dump` during the file lookup.
The dump returns the live hex editor buffer, and `View` accepts Esc to
write changes or Shift-Esc to leave the disk unchanged. The disk demos
test exercises block, cluster and file dumps on a scratch RedSea drive,
including a cluster offset, changed bytes and cancellation.

`Adam/ABlkDev/ADskA.UCPP` follows `ADskA.HC` for `Copy`, `Move`, `CopyTree`,
`DelTree`, and `Touch`. It traverses the actual `FilesFind` lists, preserves their
ordering, and builds target paths from the directory context. `CopyTree2`
counts one for each visited directory, including the destination root, as
the reference does despite its files-only API comment.

`CopyTree` compares the two absolute masks before opening a directory.
It rejects `Src` to `Src/Child`. With `no_mask=FALSE`, the source
`Src/*.TXT` passes that comparison. The command collects the source
tree before it creates `Src/Child`, so it visits the original directories
once. [CopyTreeMask.HC](../Linux/Fixtures/CopyTreeMask.HC) runs twelve
copies each on RedSea and FAT32 RAM drives. It checks the count, current
directory and file bytes. It calls `FileFind` before `FileRead` because
`FileRead` alone could return a file in a parent directory.

`ScanFlags` in `Kernel/StrB.UCPP` uses the file utility flag list from `KDefine.UCPP`.
It updates arbitrary-length flag arrays with locked bit operations, as
in `StrB.HC`. Heap callbacks see `ScanFlags` above `MAlloc` and `Free`.
A missing flag list with a named flag raises `ScanFlag` after releasing
the scan buffer. `StrPrintFlags` calls the HolyC `CatPrint` entry with
the bit index and list in the original argument slots.

As in `Adam/ABlkDev/ADskA.HC`, `Touch` calls `TouchFile`
for each match. `TouchFile` releases the name returned by `FileFind` and
scans the attributes on the local entry before calling `DirNew`.
A bad attribute leaves the earlier bits visible to the exception handler.
The directory entry on disk keeps its original flags and timestamp.
On a protected drive, the HolyC `Copy` and `CopyTree` entries propagate
the first file error without restoring the caller's directory. The
native ISO builder requires a writable destination before recursion.
Writable RAM RedSea and
explicitly writable FAT32 ATA destinations have recursive file-tree
coverage. The FAT32 probe checks masked copy, move, nested trees, deletion,
fragmented stream growth, and reclamation across cold boots. Like
`ADskA.HC`, `CopyTree` uses the directory resolved by the destination
context even when a mask remains. `TreeErrorProbe.HC` checks the copy
count and bytes with a wildcard destination, restoration to the nearest
existing parent after deleting the current directory, and retention of a
resident file's cached bytes after its directory is deleted. Both systems
report the missing component when `DirContextDel` tries to restore the
deleted directory.

[DirectoryCallers.HC](../Linux/Fixtures/DirectoryCallers.HC) runs the
same operations on RedSea and FAT32 RAM disks. It checks all four names
and the text of each `PrintErr` message. A failed `FOpen` first reports
the deletion attempt, then the open. If the directory disappears before
`FClose`, the caller can catch `File`, recreate it and close the same
handle. `DocLinkChk` also changes directories, so a bad document path
must identify the link checker.

`Touch` lists the attributes of matching files by default. In edit mode it
applies the requested file flags and writes either the supplied timestamp or
`Now`. It uses `DirNew` with `free_old_chain` set to `FALSE` to retain the
existing file data on RedSea and FAT32.

The FAT32 file read-only bit is metadata in the pinned TempleOS reference.
`FAT32FilesDel` and `FAT32FileWrite` in `Kernel/BlkDev/FileSysFAT.HC` do not
reject an entry with this bit set; `FOpen` and `FClose` in `DskCFile.HC`
likewise allow explicit stream changes. The native write, stream and delete
paths now follow that behavior. The drive's read-only flag, mounted-image
ownership checks and invalid-chain guards still prevent device writes.
The scratch FAT32 probe checks the attribute, data and return values for
whole-file replacement, `Touch`, in-place stream updates, preallocated
stream replacement and explicit deletion. The host checks that the file
operations reclaim their allocation chains and leave the original image
unchanged. With `del_dir` set, both `FAT32FilesDel` and `RedSeaFilesDel`
remove a matching directory even if it has children. They free the
directory's own storage and count only files. Use `DelTree` to reclaim
the children as well.

`Adam/ABlkDev/ADskB.UCPP` follows `ADskB.HC` for the public directory
tree and file utility operations. Serialization writes a marker and
the 64-byte `CDirEntry.start` payload for each entry. It emits a zero
marker at the end of each sibling list. Deserialization rebuilds the
sibling and child links and leaves the fields before `start` zeroed,
including the parent link and absolute name. The original API takes
a pointer to a terminated tree and expects complete input.
`ADskB.asm` exposes twelve HolyC entry points. They load with
`Compiler.BIN` alongside the directory reports in `LineRep.UCPP`.
The boot kernel retains the directory lookup and flag routines.
`DirTreeSerializeSize`
and `DirTreeSerializeFill` include the final zero in their byte counts.
`DirTreeUnserialize2` returns the address just past that zero. It calls
itself first for a directory's children and then for the next sibling.
The adapter releases the C++ stack space before each sibling call.
The HolyC frame stays live so a heap callback sees the source cursor
and destination slot for every level. `DirTreeSerialize` allocates its
buffer through `MAlloc`. Each decoded node goes through `CAlloc`.

[DirTreeFrames.HC](../Linux/Fixtures/DirTreeFrames.HC) checks the two
nested directories, their leaf and the root's next sibling. It traces
both allocation calls and directory releases. `FOFlatten`
consumes the tree, frees each directory after visiting its children
and appends the original file pointers starting at the caller's index.
The caller owns those files and frees each one with `DirEntryDel`.

`Size` counts directory entries returned by the recursive search even
when their children do not match the mask. It uses the compressed
header with `+x` and rounds the stored size when a nonzero rounding
unit is supplied. It uses the stored size if the header block cannot
be read. `FF`, `Zip`, and `Unzip` use the
reference's file utility flags, including recursive descent by default.
[DirCommandFrames.HC](../Linux/Fixtures/DirCommandFrames.HC) checks
that all four commands release search results through `DirTreeDel`.
It also checks that `Zip` and `Unzip` free the temporary names they
pass to `Move` and restore the original file contents after both moves.

`Adam/ABlkDev/ADskA.asm` supplies the HolyC stack entries for `Copy`
through `Touch`. Following the includes in `Adam/MakeAdam.HC`,
the native file commands and `Gr/ScrnCast` now load with Adam in
`Compiler.BIN`. The kernel-side callers in `ACInit` and `DocTerm` reach
`Copy` and `Move` through tail jumps that preserve the HolyC caller.
`WinMgr` uses the same table for the screen capture clock conversion.

The four private routines `CopyTree2`, `DelTreeDirs`,
`DelTreeFiles` and `TouchFile` are callable by name. The DVD builder passes
a separate alignment argument to the native copy routine. The HolyC
`CopyTree2` still takes four arguments and removes 32 bytes on return.
[File command checks](DrivePaths.md#adam-file-commands) cover these calls,
the directory reports and their source links.

`DelTreeDirs` and `DelTreeFiles` enter their HolyC frames at each
level. They save the next pointer before releasing the current entry.
A failed `Del` leaves that entry with its caller, as in
`Adam/ABlkDev/ADskA.HC`. [DeleteCalls.HC](../Linux/Fixtures/DeleteCalls.HC)
checks six protected deletes per filesystem, including three levels
of wildcard traversal. It compares the saved callers, active directory,
drive locks and surviving bytes on RedSea and FAT32 RAM disks.

`Adam/ABlkDev/DskChk.UCPP` follows `DskChk.HC` for disk allocation checks,
free-space queries, the drive allocation map, and the partition chart.
`DskChk.asm` supplies the HolyC stack frames for all 13 functions.
Like `FileMgr`, the checker loads with `Compiler.BIN`. The bitmap tools
in `Adam/Opt/Utils/FileBMP` and the standalone dictionary generator
load there too. Their adapters use inline frames so the BIOS kernel
can stay below the DVD loader at `0x96600`.
The nine private names remain visible to the current task. The compiler
records point to the installed `Adam/ABlkDev/DskChk.HC`. The native index
uses the `Cpp` and `HC` suffixes for the C++ functions and assembly adapters.

`Kernel/StrPrint.HC` prints four caller names for each error or warning.
`CDiagnosticCaller` preserves that order when a native call skips a HolyC
entry. The disk checker now calls each list walker through its own
HolyC entry, including the recursive calls for subdirectories. `DirContextDel` reports a failed drive change through `Drv` before
trying to restore the old directory. The HolyC adapter supplies the rest
of the stack.

[DiskCallers.HC](../Linux/Fixtures/DiskCallers.HC) creates a RAM disk,
checks and repairs unreferenced clusters on RedSea and FAT32, and tries
operations with the wrong filesystem selected. `make test-tree-errors`
and the VMware startup test check the bytes of 35 messages, including
the color commands and newlines. After Home loads the memory reports,
`make test-memory-report` checks all 41 messages, including the six from
`BlkDevsSize`, `MemRepTask` and `MemRep`.

`RedSeaChkDskLst` and `FAT32ChkDskLst` visit children first, update the
caller's maps and free each directory entry. Each FAT pass clears
the visited slot in the caller's map and asks `ClusNumNext` for the link
on the drive. The root walk and the directory walker compare the full
32-bit link with the end marker. The checker leaves room for bit `size`
because the original range test accepts that index.

The original `FAT32ChkDskLst` has no cycle check. UnholyOS saves one
cluster number at successively doubled intervals and stops when the
chain returns to that cluster. This removes a second bitmap and the
return walk that cleared it after every file.

Run `make test-disk-check test-cluster-entry` for the allocation maps,
drive errors and declaration records. Only UnholyOS runs the cycle test.
It restores the cached FAT link before returning.

A read-only scan uses `FilesFind` with `FUF_RECURSE`. A repair shares
the same guest calls but holds the disk locks and carries a completion
flag through the walk. A failed directory change or an invalid name
prevents the checker from treating the missing files as free space.

Terry A. Davis's `FAT32ChkDsk` calls `FAT32FreeClus` for each orphan.
UnholyOS first checks that both copies of every link agree and the file
walk left the chain unclaimed. Only then does it release the chain.
If an orphan links into a file, `FAT32FreeOrphan` checks the original
entry again and clears just that link. It skips reserved and bad clusters.

The distribution also includes Terry A. Davis's unchanged `DskChk.HC`.
`make test-disk-check-source` loads it in the guest and runs the existing
disk-check probe on RedSea and FAT32. The probe checks detection and
repair of unreferenced allocations, preservation of file data, and
restoration of the current directory.

The DVD includes Terry A. Davis's `Demo/Dsk/BlkDevRep.HC` and
`Demo/Dsk/UnusedSpaceRep.HC` byte for byte from the pinned source.
`DrvUnused` reports an unsupported filesystem after the diagnostic
from `Drv`, as in `DskChk.HC::DrvUnused`. The drive report test checks
the block device fields, free-space display, both diagnostics, and
the restored current directory.

The memory reports, drive maps and partition chart now call the HolyC
entries for the routines they share with the shell. Each map reader
sets up a guest exception handler before allocating the whole sectors
it will read. A failure calls `DrvUnlock` and propagates the exception.
The map viewer clears its document through `DocClear`. Its cursor,
deletion and layout calls keep their own return addresses, including
when a long document loses entries from the top.

Terry A. Davis's `Adam/Opt/Utils/MakeUtils.HC` loads the file utilities
after the kernel starts. The native build links `Diff`, `Find`, `LineRep`,
`LinkChk`, `Merge`, `StrUtils` and `DocUtils` into `Compiler.BIN` alongside
`FindWiz`. Their HolyC adapters use inline frames. This leaves room for
the DVD loader at `0x96600`. Install the kernel and compiler together.
The module imports the kernel's file and document operations through
`Compiler/Compiler.bindings`.

`Compiler/AdamSourceLinks.inc` records the implementation lines and help
categories. For example, `MN:FindWiz` opens `Adam/Opt/Utils/Find.HC` at
line 211. The declaration at line 48 of `Adam/AExts.HC` reuses that
definition. The native source index records `FindWizCpp` in
`FindWiz.UCPP` and `FindWizHC` in `FindWiz.asm`. The DVD carries plain
`.HC` files in this directory, so the links use the boot drive alias
and omit the original DVD's `.Z` suffix.

`Adam/Opt/Utils/LineRep.UCPP` follows `LineRep1`, `LineRep2`,
`LineRep`, `SizeRep1`, `SizeRep2` and `SizeRep` in Terry A. Davis's
`LineRep.HC`. The six HolyC stack adapters live in `LineRep.asm`.
The line report uses the last entry's DolDoc row plus two, and
both reports build collapsed directory sections with file links.
`FileUtilityFlags` in `Adam/ABlkDev/ADskA.UCPP` applies the caller's flags
after the default `+r+S`. This lets `-r` clear recursion while keeping
`FUF_JUST_SRC`. As in `Kernel/BlkDev/DskStrA.HC::FilesFindMatch`, the
caller's wildcard and exclusion masks apply before the source filter.
UnholyOS extends `Kernel/KernelA.HH::FILEMASK_SRC` with the four UnholyC++
forms. The kernel and `Compiler/KernelDefines.inc` share the same pattern.
`DocRead` uses `Kernel/BlkDev/DskFile.UCPP::FileRead2` to expand compressed
files before layout. `make test-file-diff` checks each file and both totals
on a temporary RAM drive. See [File Utils](../Doc/FileUtils.DD) for examples.

`SizeRep` accumulates file sizes without adding directory storage.
It shares the compressed-file length lookup with `ADskB.UCPP`.
`Size1` and `SizeRep1` take a pointer to the flags and write each
subtotal to `CDirEntry.user_data`. `SizeRep2` reads those subtotals
when it builds the document. `make test-directory-reports` checks
the saved DolDoc text against the original DVD, exercises a nested
tree on drive B and checks the serialized bytes of 128 siblings.

`Adam/Opt/Utils/LinkChk.UCPP` follows Terry A. Davis's `LinkChk.HC`.
It scans DolDoc files in cluster order by default and reports broken
links and malformed entries as file links to their rows. A key press
stops the scan and returns the number of problems found so far.
`Adam/DolDoc/DocLink.UCPP`
resolves links from the document's directory. As in `DocLinkChk`,
file-line links check whether the file exists, and Bible links check
the book name. The other types use `Ed` with `EDF_BAIL`. For `HI:` and
`DN:`, `Adam/DolDoc/DocEd.HC` builds a page before testing that flag.
A missing term still produces a page. The flag skips `DocEd` and
`DocDel`, leaving the page on the calling task's heap. `EDF_WAS_WRITE`
changes the result to false without skipping the lookup. In raw mode,
`EdLite` opens the file editor even when `EDF_BAIL` is set.
If an address link throws, `LinkChkDoc` leaves both documents locked and
`Fs->put_doc` points to the document being scanned. The task stays in that
document's directory and `progress2_max` stays at one. The exception skips
the releases in `LinkChkFile` and `LinkChk`.

`LinkChkProbe.HC` runs in the storage-services suite. The pinned
TempleOS image and the GCC and Clang builds returned the same check
mask and counts under QEMU 8.2.2 with one `qemu64` CPU and 512 MiB of
RAM. The fixture checks parent-directory and `.Z` lookup, find and line
links, Bible book names, malformed entries, diagnostics, recursion,
cancellation and read-only scanning. The native boot run records the
state after a throw and releases the locks itself. The storage test runs before
`HomeSys.HC`. [LinkUserStart.HC](../Linux/Fixtures/LinkUserStart.HC)
provides the terminal setup that `Kernel/KTask.HC::UserCmdLine` expects
when `Who` opens a user task for a help index.

`Kernel/Compress.UCPP` exposes `CompressBuf` and `ExpandBuf` with the
17-byte `CArcCompress` record from `Kernel/KernelA.HH`. The record's
zero-width `body` marks the first payload byte. Both APIs allocate
their result on the requested task heap, and expansion appends a
zero byte. The existing bounded decoder rejects invalid streams.
`ArcDetermineCompressionType` in `Kernel/Compress.HC` selects eight bits
as soon as it sees a byte with the high bit set. The HolyC entry and
`ArcCompressBuf` share that scan, including the seven-bit result for
empty input.

The guest `CompressBuf` calls `ArcCtrlNew`, `ArcCompressBuf`,
`ArcFinishCompression` and `ArcCtrlDel` through their HolyC entries.
The zeroed work area holds the input size plus the 17-byte header.
If the last code crosses the end at a width change, the encoder
supplies the final zero byte without reading beyond that area.
The result allocation uses the caller's heap.

The piece-by-piece API uses the 98,456-byte `CArcCtrl` record and
16-byte `CArcEntry` from `Kernel/KernelA.HH`. HolyC looks up the
8-bit `CArcEntry.pad` at offset 11 despite the duplicate name in the
reference declaration. `Kernel/Compress.asm` implements
`_ARC_ENTRY_GET`, including the 12-bit dictionary's circular search
for a leaf entry. The C++ code keeps the partial code and pending
expansion stack across calls. Compression takes byte input and bit
output, while expansion takes bit input and byte output. The
screen-cast file split uses the actual control record size.

The disk images include Terry A. Davis's unchanged `Demo/Dsk/SerializeTree.HC`.
The demo calls `LineRep1`, which opens each DolDoc file under `/Demo`.
The images store `Demo/DolDoc/DemoDoc.DD` once, as `DemoDoc.DD.Z`, so
the recursive search sees the same entry as on the original DVD.

Three files in TempleOS `c26482bb6ad3f80106d28504ec5db3c6a360732c`
have incomplete DolDoc attachments. The original paths keep those Git
files. The image builders use the adjacent unmodified archives from
Terry A. Davis's TempleOS 5.03 DVD, SHA-256
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
The markup before each terminating NUL matches the corresponding Git file.

| DVD path | Expanded bytes | Attachments |
| --- | ---: | ---: |
| `Demo/AcctExample/PersonalMenu.DD.Z` | 66,437 | 28 |
| `Demo/AcctExample/TOS/TOSTheme.HC.Z` | 30,687 | 4 |
| `Doc/Hash.DD.Z` | 2,091 | 1 |

In the example menu, the fifth binary record in the Git file claims
16,777,394 bytes. Only 53,347 bytes remain including its header.
`DocBinsValidate` reports each missing attachment with a three-second
delay. Loading the DVD archive resolves all 28 references. The separate
default menu at the root has its own artwork.

## HolyC function pointers

`Compiler/PrsVar.UCPP` follows `PrsType` in `Compiler/PrsVar.HC` for
parenthesized function-pointer declarations. Local variables, globals,
record members, and parameters carry their signatures in the existing
`CHashFun` records. An indirect call uses the same argument conversions
and defaults as a direct call. `Compiler/BackCNative.UCPP` saves the target
before evaluating arguments and applies the signature's stack cleanup
rule. The original backend also uses `IC_CALL_INDIRECT` for this path.

The probe covers fixed signatures, pointer-to-pointer and array access,
floating-point arguments and results, and caller-pop and callee-pop
calls. It also rebinds a pointer while evaluating an argument.
Pointer arithmetic loses the callable signature, as in the pinned
compiler.

[InitPointers.HC](../Linux/Fixtures/InitPointers.HC) runs one source file
through `ExeFile2` and then through `Cmp` and `Load`. The JIT stores callable
addresses in a global, a static local and two array slots. In the loaded
module those same initializers retain offsets from the start of the code.
The first function's offset is zero. The probe compares the offsets
without calling them. The pointer to a data object resolves to its address
in both runs. This distinction follows the constant and load-time cases in
[`PrsVarInit`](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/PrsVar.HC#L1-L121).

`Compiler/PrsExpNative.UCPP` follows `PrsUnaryModifier` in `Compiler/PrsExp.HC` for
postfix function-pointer casts. The cast parses an unnamed signature through
`PrsType` and keeps it alive until code emission finishes. A call through
a declared pointer uses the declaration for argument conversion, default
arguments, and stack cleanup. Calling a cast expression directly with arguments
reports a missing closing parenthesis as in the pinned compiler.
The pinned `PrsUnaryModifier` puts the offset signature record in the
compiler's miscellaneous list. `COCDel` hands that record to `HashDel`.
The native compiler releases the base record. Stock execution stalled
on the cast-and-bind probe.

`PrsDotDotDot` in `Compiler/PrsVar.UCPP` follows the corresponding HolyC
routine for native variadic functions and pointer signatures. The hidden
`argc` and inline `argv` members follow the fixed parameters at positive RBP
offsets. Neither contributes to `arg_cnt` or `member_cnt`. Both occupy
eight bytes in the function record. The zeroed dimension fields of
`argc` make `sizeof(argc)` zero. The optimizer can still assign it a
register. The array bound of 127 makes `sizeof(argv)` 1,016 regardless
of the actual number of trailing words.

The caller normally drops the fixed arguments, count and trailing words.
With `argpop`, the function must arrange to drop the trailing words too.
The automatic `RET1` in `Compiler/OptPass789A.HC` knows only the fixed
count. Terry A. Davis's `Kernel/KTask.HC::CallStkGrow` handles the
variable part in assembly. After an indirect call the caller always
removes its saved target. `noargpop` takes precedence over `argpop`.

`Compiler/PrsVar.UCPP::PrsFunArgs` follows the function-argument branch
of `PrsVarLst` in `Compiler/PrsVar.HC`. Semicolons can separate formal
parameters in definitions, prototypes, and function pointer types.
The parser skips empty semicolon groups and accepts a trailing comma.
The mixed separators in `KernelC.HH::StrPrintHex` still produce three
parameter slots. Calls use the same comma syntax and stack layout.
Unnamed parameters retain the reference name `_anon_` and the
`MLF_NO_UNUSED_WARN` flag in their member records.
The `PRS1B_FUN_ARG` branch reserves eight bytes for each argument, including
`U0` and `I0`. `PrsFunArgs` keeps those zero-sized types in the signature,
and `PrsFunCall` passes their arguments as integer words. Defaults and
indirect calls use the same convention. The distribution includes Terry A.
Davis's original `Apps/ToTheFront` tree, expanded unchanged from the pinned
TempleOS DVD. Its `BulletPlot` in `TTFFire.HC` and `UnitMovePlot` in
`TTFMove.HC` use an unnamed `U0` parameter. `make test-void-args` checks
argument slots, defaults, side effects, JIT and AOT code, the original
application's load project, and its two callbacks through `Line`. The
`--void-args-reference` driver mode uses the original DVD.
`make test-to-the-front` and `--to-the-front-reference` follow the setup
sequence in `Misc/OSTestSuite.HC::DoToTheFront` with a fixed seed and two
human players. They execute the original `Run.HC`, verify the 64 initial
units and the complete 640-by-464 map (FNV-1a `88dabe733466f129`), queue an
artillery order with the mouse, advance phases with keyboard and mouse
input, move infantry to an unoccupied adjacent hex, and switch player
views. They check hex cursor tracking, window updates, restoration of the
task's settings and callbacks, and subsequent terminal execution. The
game does not persist a match on exit.
Function prototypes can end with their closing parenthesis, as in the
`B` declaration in `Kernel/KernelC.HH`. The compiler registers the
declaration before reading the next statement.

## Class member metadata

`Compiler/PrsStmtNative.UCPP` tracks the class offset used by
`Compiler/PrsVar.HC::PrsVarLst`. In a declaration, `$$` gives the current
byte offset. An inherited class starts at the size of its base. Members of
an anonymous union share the union's origin. `Adam/WallPaper.HC` uses
`STR_LEN-$$` to size its caller-stack buffer. A `$$=expression;`
directive changes the next member's offset. Inside a union it changes
the origin for subsequent members of that union. The class records its
largest negative displacement in `neg_offset` and adds that prefix to
its final size, preserving the signed member offsets used by
`Demo/Lectures/NegDisp.HC`. The parser bounds locations and final sizes
to signed 32-bit displacements.

`U0` and `I0` members have entries in the member list and occupy zero
bytes. Their names, offsets, metadata, initializer positions, and
addresses are available to HolyC. The pinned `Kernel/KernelA.HH`
uses them in `CMass` and `CKernel`, and uses the location directive to
align `CKernel.sys_gdt`.

`MemberAdd` permits repeated `pad`, `reserved`, and `_anon_` names in
source declarations, as in `Compiler/LexLib.HC`. Each declaration is
retained in the member list. Lookup finds the first declaration in the
nearest class, while repeated padding fields still contribute to the
layout of `CPCIDev` and other reference records.

`PrsClassNew` gives an ordinary class the signed 64-bit raw type
`RT_PTR`, as in `Compiler/PrsLib.HC`. Reading a class value uses
that raw type, while member selection and array indexing use the class
layout. In `Compiler/OptPass789A.HC`, `reg_offsets[i]>0` therefore
compares the first eight bytes of the record as a signed integer.
Direct assignment to an ordinary class still raises the invalid lvalue
error.

`PrsFun` and `PrsFunCall` keep the declared return class in the function
record and use its raw type for code generation. `PrsType` keeps that
class on function pointers as well. This follows `Compiler/PrsStmt.HC`,
`Compiler/PrsExp.HC`, and `Compiler/OptPass789A.HC`. In
`Adam/Opt/Utils/Merge.HC`, `MGFind` declares a bare `CDirEntry` return and
passes the entry address back in `RAX`. Returning a class expression
reads the same machine word as a class expression in other contexts.
A direct call to an `I16i`-backed class function can still observe the
full integer returned in `RAX`.

`PrsMemberMeta` in `Compiler/PrsVar.UCPP` follows the class-member branch
of `PrsVarLst` in `Compiler/PrsVar.HC`. A declaration can attach named
strings and evaluated expressions to each member, including `format`
strings. Each `CMemberLstMeta` is prepended to the member's list, so
repeated names resolve to the last declaration. `MemberMetaData` and
`MemberMetaFind` in `Compiler/LexLib.UCPP` return the value and record,
respectively; the latter distinguishes a missing value from zero.
`ClassMemberLstDel` frees the metadata and owned strings.

`PrsFunArgs` and `PrsFunCall` handle `lastclass` defaults. The default
comes from the last explicitly supplied argument's class, before
parameter conversion. Scalar aliases forward to their internal class,
and pointer levels are stripped. JIT code uses the live class name;
AOT code copies it into the module's string data. Explicit arguments
override the default. Like `PrsExp.HC::PrsFunCall` after
`OptLib.HC::OptFixSizeOf`, right-hand pointer arithmetic supplies the
pointer's class for `lastclass`. The parser retains the left-hand
class for dereference width. A later addition of a scalar on the right
can still produce an integer class. String defaults are evaluated and
copied before the temporary expression code is freed, following
`PrsVar.HC::PrsVarLst`.
The public `Cmp` command uses the linked parser for the default argument
expressions in `Compiler/PrsVar.HC::PrsVarLst`. Like
`Compiler/PrsExp.HC::LexExpression2Bin`, it evaluates the expression
before the surrounding module is complete. The indexed parser in
`PrsExpNative.UCPP` also accepts arithmetic, comparisons, conversions,
bit scans and math intrinsics on literals. It checks each operand before
executing the expression. A read or write of an unfinished global or
a call that needs a module address still fails that check.

`BootAOTConstants` in `Linux/BootProbe.cpp` checks 16 values with the
indexed parser in AOT mode. Three cases return pointers into literal
strings. The probe checks their contents and the flag that tells
`PrsFunArgs` to copy the string. Four expressions involving a module
variable must fail before execution.

`KernelRecords.UCPP` exposes the compiler's member and class records for HolyC
reflection, including `Fs->hash_table`, `HashFind`, and `MemberFind`.
The records retain their ABI sizes; debugger and external-usage pointers
are exposed as opaque addresses. The original `Demo/ClassMeta.HC` runs
unchanged.

`Adam/MakeAdam.HC` includes `ADbg` after the window manager and loads
`Ctrls/MakeCtrls` and `InFile` after DolDoc. The host build puts the
debugger reports, button controls and input helpers in `Compiler.BIN`.
Their calls to `DocDump` and `DocBottom` resolve within that module.
The BIOS kernel retains the low-level debugger and exports the register,
pointer and document helpers the reports use. This leaves space below
the DVD loader at `0x96600` for both kernel linkers and the extra words
in a debug image.

`Adam/ADbg.UCPP` follows `Adam/ADbg.HC` for `ClassRep2`, `ClassRep`,
and `ClassRepD`, using the compiler's actual class and member records.
It reports base classes, nested records, bounded arrays, scalar values,
and strings. The dynamic report uses bound DolDoc data entries; scalar
entries refresh from and write back to the reported memory. `Kernel/KDbg.UCPP`
provides pointer validation, including the native fixed boot records for
the CPU and Adam task. `Gs` and the native `CCPU` member declarations
allow the original `Demo/LastClass.HC` to run unchanged. `CTask` reflection
still covers only the implemented member declarations; native reports
therefore need not have the reference's number of nested records.

`FunRep` reports argument and local locations from the compiler's function
record. With a frame and a task, it copies the frame and overlays the task's
saved registers before calling `ClassRep`. `Uf` uses the debug map's final
entry to find the code length, then calls `Un` and prints the length. It calls
`U` for a symbol without a debug map.

In `Adam/ADbg.HC`, a compiled function carries its own line table.
For a built-in HolyC declaration the table can instead belong to its
native export. `ADbg.UCPP::UfCpp` uses the same address lookup as
`Kernel/FunSeg.UCPP::SrcEdLink`. The export must point to the function's
entry address. Named help links still use the declaration.

`Compiler/LexLib.UCPP::MemberAdd` starts a member with `REG_UNDEF`,
as `PrsVarLst` does in `Compiler/PrsVar.HC`. This also covers native
headers and records built without the parser. A zero here tells
`FunRep` that the argument lives in RAX. For `CAlloc` the argument
locations are the stack offsets 0x10 and 0x18.

`test-tour-debugging` runs Terry A. Davis's `Misc/Tour/TourA.IN`.
After `Uf("CAlloc")`, eight Up presses and Space open the allocation
routine. TempleOS shows `Kernel/Mem/MAllocFree.HC`. UnholyOS shows the
wrapper in `Kernel/Mem/MAllocFree.asm` for that instruction. The test
then runs `U(&CAlloc)` and follows the tour's search for MOV in
`Compiler/OpCodes.DD`. `test-tour-type` runs `TourB.IN` and checks the
macro and link attributes that `Type` copies from the personal menu to
the terminal. `test-tour-suite` selects Part 12 in `Tour.IN`, accepts
the command from `TourC.IN` and looks for BlackDiamond in a new task's
own hash table. It checks that task's drawing callback while the suite
reports stage zero.

`Adam/DolDoc/DocForm.UCPP` follows `DocForm.HC` for metadata-driven form
construction, navigation, bound data formatting and scanning, list fields,
checkboxes, and reallocated string fields. `DocEd.UCPP` handles modal editing
and restores the caller's document and window state. `DocPlain`, `DocPutKey`,
and `DocRecalc` connect the entries to parsing, input, and rendering.
Form navigation uses the entry type's default tag flag, hex fields, and links
to find valid cursor positions. It honors `DOCEF_SKIP_IN_FORM` and retains
the original cursor-column reset when it reaches the document head.
Up and Down use the editor's line movement, including its handling of
collapsed tree entries in the file picker.

In `Adam/DolDoc/DocForm.HC::DocForm`, the last command in each member's
format receives the member address and its `data` metadata. Only data
fields, lists and checkboxes infer default lengths and raw types.
`DocFormBindProbe.HC` opens a form, checks a button and hex editor
alongside a byte array and a U16 field, then cancels the edit.

`Compiler/RuntimeForms.inc` exposes the nine routines from Terry A. Davis's
`Adam/DolDoc/DocForm.HC` and six from `Adam/DolDoc/DocPlain.HC`.
`DocForm.asm` contains the HolyC form and menu entry points. The kernel
provides `PrsDollarCmd` and `Doc2PlainText` through `DocPlain.asm`.
`DocPlainFlags.asm` supplies the compiler module's flag parsers and
editor commands. The source links point to the original HolyC files.

`PrsDollarCmd` calls `PrsDollarCmdLinked` in `DocPlainFlags.UCPP` through
the compiler import at byte offset 64. The first word of `CPlainParse`
starts at zero. After `Lex` consumes the command name, the parser
allocates the entry on the document heap and stores its address there.
An unknown name also produces an allocated error entry. The record
keeps the caller and the HolyC frame available to `LexExpression` and
`LexExpressionI64`. The kernel checks for the private export
`__unholyos_sysv.PrsDollarCmdResult` before using this layout.
Rebuild the kernel and compiler together. The module tests put the
previous private names back one at a time and check that binding fails
before either parser runs. HolyC calls supply a terminated string.
Native callers can pass a slice that ends at the closing dollar sign.
The parser copies short slices to the stack and longer ones to the task heap.
A single cursor between the two signs produces a cursor and a literal
dollar sign. Two or more cursors with no command text leave an empty
string for the parser, which emits a `DOCT_ERROR` entry.
An attempt to parse before compiler binding or `DocInit` returns a
`DOCT_ERROR` entry. `MakeDoc` installs the output hooks after both steps.

`PrsDollarCmdBodyCpp`, `PrsDocFlags` and `PrsDocFlagSingle` share a
`CCmpCtrl`. Command and flag names use `doldoc.hash`. Argument values
can use the calling task's definitions. The lexer joins adjacent strings.
The parser evaluates each expression before reading the next argument.
The parser calls `DocDataScan` and `DocDataFmt` for inline lists
before `CmpCtrlDel` and `SysUntry`, as in `Adam/DolDoc/DocPlain.HC`.
Checkbox, list and tree labels pass through `MStrPrint` when they
need a prefix. `StrNew` copies the result to the document heap.
The native parser initializes the first byte of a new data tag so
a scan before the first edit sees an empty string. A thrown expression
produces an error entry. The evaluator skips the `Free` after `Call`,
just as it does for an expression in a menu.

For a final integer token, `Compiler/PrsExp.HC` emits `IC_IMM_I64`
with the bits in `cc->cur_i64`, then calls `Lex`. When that token has a
saved end of input and both tracing and heap logging are off,
`DocExpression` takes the same bits and advances the lexer without
allocating a temporary function. Heap callbacks see the full compiler
path, even for a single integer. Operators, casts, decimal points and
subsequent arguments also take that path.
`DocLiteralProbe.HC` checks both paths, including the
upper bits of `259(U8)`, a cast to `F64` and the order of calls with
side effects.

As in `Adam/DolDoc/DocPlain.HC::PrsDollarCmd`, the parser calls
`DocBinPtrRst` as soon as it reads `BP`. The kernel supplies the function
and the current read context in the per-call `CPlainParse` record.
The kernel and compiler must agree on this internal calling convention.
The HolyC arguments to `PrsDollarCmd` remain unchanged.

Later expressions can inspect the copy. A later `BI` can change the
entry's number without renumbering that copy. A failed lookup sets
`DOCT_ERROR` and keeps the flags and strings. The parser still uses the
original command to format subsequent fields. A syntax error clears the
flags. `DocBinOrderProbe.HC` exercises both errors and both field orders.

`DocPlainCallProbe.HC` checks token consumption, lookup counts and both
editor commands. `DocPlainExpressionProbe.HC` checks the low bits of
decimal literals, conversions, calls, duplicate flags and recovery after
a throw against TempleOS.

`Doc2PlainText` reads the current task's `ST_DOC_CMDS`, `ST_DOC_FLAGS`,
`ST_COLORS` and `ST_RAW_TYPES` definitions when it writes an entry.
`PrsDollarCmd` uses `DefineMatch` for the raw type, so an alias or an
unambiguous prefix can select the type. The saved entry uses its canonical
name. `DocPlainNamesProbe.HC` temporarily loads replacement lists and
checks the text before and after it removes the replacements.
For `SX` and `SY`, `Adam/DolDoc/DocPlain.HC::Doc2PlainText` extends
bit 4 through bit 31 of the five-bit shift. A shift of minus one saves
as `4294967295`. The HolyC call uses `MStrPrint` for each flag and
argument and copies the final string into the document owner's heap.

`PrsDollarCmd` encloses list labels in brackets. For inline data it scans
the label and formats the resulting index, so an alias displays its
canonical name. `Doc2PlainText` omits redundant macro labels and empty
labels supplied by a define. `DocDataFmt` leaves the cursor in place
and updates the checkbox flag. `DocRecalc` updates the visible check
mark. `DocFormTagProbe.HC` checks these steps separately.

The original `Demo/Dsk/DataBase.HC` and `Demo/DolDoc/Form.HC` run unchanged.
`DocDataScan` uses the shared `Kernel/StrScan.UCPP` scanner for bound
fields. `DocEd` saves the caller's documents through `DocPut`,
`DocDisplay` and `DocBorder`, which validate the document signatures.
As in `Adam/DolDoc/DocEd.HC`, showing the editor sets the show bit
without switching raw mode. A tag callback can change raw mode and
that change survives the editor's return. List selection opens the
picker in a popup task.

`Linux/Fixtures/EditorFrames.HC` checks the title, undo count, line
and column bindings and all six status tags. It exercises both exits,
a menu choice, a restart without an action, and a tag that throws.
On a normal return the editor restores the previous documents, title
and attributes. A throw from `View` skips that cleanup. The caller then
sees the selected document and border, including any lock still held
by `DocRecalc`. The fixture restores its own task before continuing.

`Kernel/BlkDev/DskDirB.UCPP` exposes `HomeSet`, and the compiler headers expose
the existing RAM-drive creation and lookup APIs so the database can write
to a writable home directory. The same unchanged database also writes to
FAT32 ATA storage through the buffered file-stream APIs, with record
creation, editing, cancellation, and cold-reboot retrieval tested against
the pinned guest. `Compiler/PrsExpNative.UCPP` accepts address-of on
array expressions used by the original form's `StrCpy(&fds.name, ...)`.
`Kernel/KLoad.UCPP` exposes the existing `_STRCPY` adapter under its HolyC
name; the `ToUpper` adapter in `Kernel/StrA.UCPP` supplies the reference
character conversion without the reference compiler's intrinsic lowering.

The kernel header table stores numeric and string defaults in a tagged
union. This saves space in the boot image while preserving the same
runtime argument records and the pinned DVD loader address.

## Date and numeric prompts

`Adam/DolDoc/DocGet.UCPP` follows `GetI64`, `GetF64`, and `GetDate` in
`DocGet.HC`. Numeric expressions run through the native compiler and
retry on failure or an out-of-range result. Blank input returns the
default even if it lies outside the range. Date input uses the reference
calendar expression syntax in `Kernel/StrScan.UCPP`.

`Kernel/KDate.UCPP` shares the reference month tables between
`Struct2Date`, `Date2Struct`, and the calendar boundary functions.
`local_time_offset` starts at zero and is exposed as a native `CDate`.
`Now` converts the RTC's local time to UTC; date expressions calculate
local calendar boundaries before subtracting the offset. Date/time
formatting and directory listings add it back before displaying the
date. `NowDateTimeStruct` reads the CMOS registers in reference order,
under `SEMA_SYS_DATE`, and returns the local calendar record. As in
`Kernel/KDate.HC`, it selects register A once before polling port
`0x71`. If an update starts during the seven reads, the final check
leaves A selected and the reader repeats the sample. The host test
[checks the port sequence](../Linux/TestCMOS.cpp), including a tick
at midnight and both binary and BCD dates. `Bcd2Bin`
accumulates all sixteen nibbles of its input. Both routines have typed
HolyC declarations in `Compiler/RuntimeHeaders.UCPP`.

The date scanner splits fields before converting numeric prefixes and
narrows them to the reference record widths. `Struct2Date` reproduces
the pinned month-zero result for common and leap years without reading
outside the month tables, including direct calls and parsed dates.
`LastDayOfMon` advances December to month zero as in `KDate.HC`.
Month indices above twelve still return zero. CPU fault recovery, full compiler diagnostics, and unordered
floating-point comparisons remain outside this prompt implementation.

## Queue primitives and source paths

`Compiler/BackCNative.UCPP` emits the queue operations from `BackC.HC` and
the string-length operation from `Templates.HC`. The compiler keeps the
reference opcodes for `QueInit`, `QueIns`, `QueInsRev`, `QueRem`, and
`StrLen`. `CQue` exposes its two actual pointers. `StrCpy` uses the
existing native `_STRCPY` entry point and HolyC calling convention.

`StreamDir` in `Compiler/CMisc.UCPP` obtains the active source directory
and writes its quoted name to the compile-time stream, as in `CMisc.HC`.
It skips define-expansion frames to reach the source file. The `__DIR__`
define invokes it through `#exe`. This is needed by the unchanged
application loaders rather than a fixed path for any particular app.

`Compiler/KernelRecords.UCPP` describes the implemented block-device globals
using the actual `CBlkDevGlbls` fields and array offsets, including
`home_dir`. Cache pointers remain outside the exposed record members
until the cache subsystem is implemented. The original `Apps/TimeClock`
sources use the native queue, date, prompt, and file APIs directly.
The probes set a temporary RAM home directory and restore it afterward.

The distribution includes Terry A. Davis's unchanged `Apps/Budget`
sources and account list from the pinned revision. The DVD stores
them at the original compressed paths. `Compiler/KernelRecords.UCPP`
exposes `CDocEntryBase.user_data` on the base and derived records.
`BgtStrs.HC::StrFileRead` uses the field for string indexes, and
`BgtMain.HC::BgtRegen` uses it to associate rows with ledger entries.
`Adam/DolDoc/DocChar.UCPP` follows `Adam/DolDoc/DocChar.HC` for
`EdCursorLeft` and `EdCursorRight`. Plain arrows split editable text into
entries. Shift updates the selection on traversed entries, including soft
wraps and indents. Ctrl moves to the edge of the displayed row. Form navigation
runs when the cursor changes entries.

`Adam/DolDoc/DocNew.UCPP::DocEntryNewTag` calls `DocEntryNewBase` for an
88-byte record even when the source entry has action or resource flags.
It copies the flags, position and settings, then owns a separate tag.
`EdCharIns` replaces the flags when it inserts plain text. The size and
deletion paths check for a full record before following extra pointers.
`DocNew.asm` pushes the six arguments in the original order and keeps
the allocation calls inside the two entries for heap callbacks.

`Compiler/RuntimeDocEdit.inc` declares the HolyC interfaces for editing,
terminal input and tree operations. `EdCharIns(ch,sc,doc)`, `EdCharDel(doc)`,
`ChkDollarBufSize(doc)` and `EdLineDel(doc)` use the stack adapters in
`Adam/DolDoc/DocChar.asm`. The cursor and line adapters live in the
same file. `Adam/DolDoc/DocPutKey.asm` supplies the two keyboard entries.
With undo enabled, `DocPutKey` calls `DocCaptureUndo` before dispatch
and again on ordinary Backspace. Alt+Backspace calls `DocUndoRestore`.
The two character operations acquire the document lock when called
directly and leave a caller's lock intact. Line deletion keeps entries
marked `DOCEF_FILTER_SKIP`.
The first dollar opens a command. At two bytes short of capacity,
`ChkDollarBufSize` doubles the recorded size before allocation. Both
heap callbacks see the old buffer. The pointer changes after `Free`.
HolyC sees the original `U0` results for
`ChkDollarBufSize` and `DocInit`.

`MN:EdCharIns` opens Terry A. Davis's declaration in `DocChar.HC`.
`FF:::/Adam/DolDoc/DocChar.UCPP,void EdCharIns(` opens the implementation
and `FF:::/Adam/DolDoc/DocChar.asm,EdCharInsHC:2` opens the stack adapter.
`Linux/Fixtures/DocCharProbe.HC` exercises the editor directly, including
the printable carriage return inside a dollar command, a cursor between
two dollar signs, and hexadecimal input with modifier bits set.

`Adam/DolDoc/DocChar.UCPP::EdCharIns` follows `Adam/DolDoc/DocChar.HC`
for printable keys in editable text. Insertion keeps the current entry
and moves the cursor past the new byte. Overstrike replaces the byte in
place and advances to the next entry if the cursor has reached the end
of the tag. Inserting before a noneditable entry copies its layout and
places the new text at the reference X coordinate.

In `Adam/DolDoc/DocChar.HC::EdCharIns`, the second consecutive dollar
enters a literal byte through the insert or overstrike path. A longer
dollar command runs through the DolDoc parser when its closing dollar
arrives. Tab inserts a `DOCT_TAB` entry in insert mode and is consumed
in overstrike outside forms. On a form field, Tab and Shift+Tab both
advance through `DocFormFwd`. Overstrike also advances when the cursor
starts on non-field text. Hex entries process character input before
the Tab branch, as in `DocChar.HC`.

In a form, `DocPutKey.HC` sends printable keys to `EdCharIns` at the
current entry. Space runs the checkbox action. Shift+Space inserts a
space, Shift+Enter inserts a newline and Ctrl+Enter inserts a page break.
The direct key handler leaves a pending dollar command intact on Escape.
`DocOutputFrames.HC` checks 18 form cases and the tag and entry sizes
for six kinds of flags on a button.

Data fields use the same `EdCharIns` path inside and outside forms. The
data entry keeps its recorded width on overstrike when an underscore
terminator moves to the right. Insertion updates the width, and growth of
a `DOCEF_REMALLOC_DATA` field allocates both its tag and backing data using
the `DocChar.HC` sizes. After copying the tag and freeing the old one,
`EdDataIns` updates the length and releases the old data before allocating
its replacement. `DOCEF_UPDATE_DATA` controls scanning the edited tag back
into the field value.

`Adam/DolDoc/DocForm.UCPP::DocDataFmt` follows the empty-buffer and tag
growth rules in `Adam/DolDoc/DocForm.HC`. A new dynamic data buffer sets the
field length to `MSize(data)-2`. When the formatted text reaches the
available width, the tag allocates the text length plus eight bytes and
sets the field length from the new allocation. The C++ path publishes
the new data and tag after their allocations succeed. A fixed field with
enough space formats directly into its tag and reserves room for the
optional underscore. As in `OutStr`, a string argument pointing inside
the tag sees earlier writes. Only an overlapping format string or a
missing or unusable tag needs a separate starting buffer. The private
`StrPrintHC.field` and `StrPrintJoinHC.field` entries pass the available
capacity after the original arguments. The public argument offsets stay
the same. A missing argument leaves the partial text in the tag and the
two print frames in the exception trace.

Form navigation uses the shared `DocPutKey` paths from
`Adam/DolDoc/DocPutKey.HC`. Home, End, and the paging keys use the same
selection traversal in forms. Enter on an editable data field runs
`EdCharIns`, which inserts a newline in insert mode and moves past the
current displayed row in overstrike mode.

`Adam/DolDoc/DocRun.UCPP::DocEntryRun` uses the list action from
`DocRun.HC` for both forms and standalone list widgets. It looks up the
define list in the document window task's table and calls the bound HolyC
entry for `DocPopUpGet.UCPP::PopUpPickLstCpp`. Selecting an alias writes its
canonical index and displays the canonical label. CANCEL leaves the field
in place.
`make test-doc-list` exercises a standalone widget and the unchanged
`Demo/DolDoc/Form.HC`.

The DVD includes Terry A. Davis's `Demo/DolDoc/ClickCallBack.HC` at its
Demo Index path (pinned blob `10a51dc947eef65ae293599bdc52cd64b4b5f729`).
`make test-click-callback` clicks the three Jiffies buttons and verifies
their returned tick counts. It then clicks Click Me and checks the
twenty pitches and final rest recorded by the PC speaker routine.

The DVD also includes Terry A. Davis's `Demo/DolDoc/CursorMove.HC` and
`Demo/DolDoc/CallBack.HC` at their Demo Index paths. Their pinned TempleOS
blobs are `b5727e3e1d71e914560b091e9773cf4f299c0680` and
`d580917cf7f6b0145791fe5b0ba4098b8c2a794f`, respectively.
`make test-doc-display` checks all 100 numbers in the cursor-movement
grid, both live clocks, and removal of the border clock by `UndoIt`.

`Adam/DolDoc/DocForm.HC::DocDataFmt` supplies zero for
`RT_I0` and `RT_U0` fields. `DocDataScan` still applies the data tag's
terminator and length rules for these types. The field value occupies zero
bytes and scanning skips the write. A null address on a dereferenced field
causes both operations to return. For the six codes from `RT_I64`
through `RT_UF64`, both routines use all eight bytes. This follows
the switch and range check in `DocForm.HC`, even for codes that name
unused floating-point types in `Kernel/KernelA.HH`.

Terry A. Davis's `Apps/Psalmody` files retain the pinned Git blobs at
their original paths. The DVD packages eight compressed files directly
from the stock TempleOS 5.03 DVD (ISO SHA-256
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`).
The DVD's `PsalmodyDraw.HC.Z` contains the complete inline sprite table
used by `psm_duration_imgs`. Its expanded file is 11,932 bytes, 12 bytes
longer than the pinned Git blob. `JukeBox.HC.Z`, `Psalmody.HC.Z`,
`PsalmodyFile.HC.Z`, `PsalmodyMain.HC.Z`, and the three `Examples/*.HC.Z`
files preserve the DVD's `0x1F` shift spaces. The other six assets expand
to the same bytes on both DVDs.

`Compiler/AsmInit.UCPP` exposes `TTS_LOCKED_CONST`, `GR_WIDTH`,
`ARf_PSALMODY_JUKEBOX`, and `TK_F64` from `Kernel/KernelA.HH`.
The original HolyC uses them for jukebox task titles, graphics
coordinates, popup registration, and recognition of floating-point
tokens in song tempo and staccato settings.

`DocPutKey.HC::DocPutKey` sends newlines from `PutChars` directly to
`EdCharIns`. `DocPutKey.UCPP` keeps the cursor at the insertion point for
that output, including when `DOCF_FORM` is set. `PsmMenu` relies on this
to insert blank rows after its piano sprite.

`DocPutKey.HC::DocPutKey` handles Backspace separately from Left. At an
entry boundary it skips a soft newline and stops at the terminal prompt.
`DocChar.HC::EdCharDel` edits the tag of an editable text or data entry,
keeps a form terminator, and clears soft newlines from the cursor through
the current hard line. Deletion changes the displayed form text without
scanning its bound value. The deletion probe checks the entry links,
cursor columns, soft wraps, and form data in both guests.

## HolyC exception statements

`Compiler/PrsStmtNative.UCPP` follows `PrsTryBlk` in `Compiler/PrsStmt.HC`.
The generated code installs the catch and cleanup labels with
`SysTry` from `Kernel/KExcept.HC`. A handler can accept by setting
`Fs->catch_except`. Declining leaves the original exception for the next
handler. Cleanup removes the installed handler on the normal path and
before evaluating a return from the try body.

The backend emits RIP-relative label addresses and uses the existing
external symbol machinery for the runtime calls in `.BIN.Z`. The
`SysTryHC` entry saves the unpadded guest stack for resumption before
aligning the call that links the record. `Demo/Exceptions.HC` warns against
returning from a catch body. The UnholyOS storage probes rely on this
extension. `PrsTryBlk` marks the function's leave label while parsing
the handler. A return there sets a private flag on `IC_LEAVE`.
`OptPass789A.UCPP` locates any saved registers below the locals using
RBP, then emits `LEAVE` even for a function without locals. A plain
`POP RBP` would read the thrower's stack. Functions without a return
in a handler keep the reference epilogue. `ClusterLockProbe.HC` checks
drive lock ownership. `CatchReturnProbe.HC` checks argument cleanup,
nested catches, R12, RSP and the exception queue in JIT and loaded code.

When the exception queue is exhausted, `throw` follows
`Kernel/KExcept.HC` by selecting raw output, printing `PutExcept(FALSE)`,
and entering `Panic("Unhandled Exception")`. After `G`, the NASM `ThrowHC`
adapter restores the HolyC call frame and returns to the caller. The
core 0 divide handler keeps its original interrupt frame on the stack
for an `IRETQ` if its throw returns. That hardware path resumes at the
faulting instruction.

The freestanding C++ callers of `RaiseHolyC` and `RethrowHolyC` use the
same handler queue and debugger. Those callers require a nonreturning
function. If they exhaust the queue and the debugger resumes, their
task exits. Before the compiler is ready, the unhandled path writes
the serial diagnostic and halts. Once `RLF_COMPILER` is set, a child
task with an empty exception queue can enter the debugger even while
Adam is executing `StartOS.HC`. The child has its own queue, so Adam's
startup handler cannot catch its exception.

`Kernel/KExcept.UCPP` follows `Break`, `BreakLock`, and
`BreakUnlock` in `KExcept.HC`. `KeyDev.UCPP` records the
Ctrl-Alt-C request and `Sched.asm` handles it after saving the
task context, following `BREAK_FOCUS_USER` in `Sched.HC`.
The scheduler clears the break lock and sets the pending bit if the
task held the lock. `BreakUnlock` tests and clears each bit separately.
It calls `Break` for the current task. For another task it changes only
the saved instruction pointer, leaving the wake time and message wait
intact. An unlocked Ctrl-Alt-C also redirects the saved instruction
pointer, but clears both waits unless the task requested Shift-Esc.
In that case `Break` sends the key in the target task and returns to
the caller of `Yield`. [RemoteBreakProbe.HC](../Linux/Fixtures/RemoteBreakProbe.HC)
parks a child task and checks both the scheduler and `BreakUnlock`
with Shift-Esc enabled and disabled.
The ordinary break path calls `DrvsRelease` and `BlkDevsRelease`.
The child test does not cover storage recovery.

`Kernel/Sched.asm` tests the 32-bit shortcut flags in the order used by
`HANDLE_SYSF_KEY_EVENT` and uses 64-bit bit operations in `BREAK_FOCUS_USER`.
It retains a call to `TaskValidateCpp` before accessing the focus task.
The `LBtr` and `LBts` calls in `KExcept.UCPP` use the 32-bit form for low
constant bit numbers, following `Compiler/BackB.HC::ICBitOps`.

`Kernel/KExcept.asm` holds the HolyC entries for these calls and the
four slots of `CTryStk` from `Kernel/KExcept.HC`. NASM checks the argument
offsets and frame size used to save the stack pointer for `SysTry`.
The HolyC name `throw` opens `ThrowCpp` because C++ reserves that name.

`Kernel/Sched.UCPP` and `Kernel/Sched.asm` follow `TaskFocusNext` and `END_FOCUS_USER` in
`Kernel/Sched.HC`. The core 0 scheduler handles focus, kill, and break in
that order. Ctrl-Alt-N and Ctrl-Alt-Tab validate the starting task before
walking the queue. A direct HolyC call to `TaskFocusNext` starts at
`sys_focus_task` or Adam if focus is clear. Both paths skip tasks marked
for self-focus. `CallExtNum` passes the selected task and `TRUE` to
`EXT_WIN_TO_TOP` when installed. Ctrl-Alt-X keeps the old focus in RSI
across that call. [The scheduler](TaskCleanup.md#ctrl-alt-x)
handles its exit before delivering a pending break to the new focus.

`Kernel/KMain.UCPP` implements `Reboot` from `Kernel/KMain.HC`. It
disables interrupts, clears the BIOS reset flag and the CMOS shutdown
code, and requests a hardware reset through port `0x92`. Shift-Delete
with Ctrl and Alt held follows the regular keyboard path. Ctrl-Alt-Delete
sets the scheduler flag, which core 0 consumes before focus, kill, or
break. Both reboot paths call `MPHalt` before asserting the hardware reset
when other cores are active. `MPHalt` sets `mp_cnt` to one and sends an NMI
to the other cores, where the existing NMI handler enters `SysHlt`.
`CtrlAltT` calls `User` for Ctrl-Alt-T and Ctrl-Alt-Escape once
document startup is ready. Its wait can yield from the window manager.
`Adam/Training.UCPP` lists the Delete, Escape, and Tab aliases before
the letter callbacks, following `KeyMapCtrlAltFamily` in
`Adam/Training.HC`.
`Adam/Win.UCPP` translates `ExtendedASCII` and `CtrlAltA` from
`Adam/Win.HC`. The callback saves the focused task, starts the chooser
task with `Spawn`, and builds each label with `DocPrint`. After
`PopUpMenu` returns, the chooser deletes the document and posts the
chosen byte to the saved task through the regular
`PostMsg` input-filter path. The paired message uses `MSG_KEY_DOWN_UP`.

## Kernel memory dumps

`Kernel/KDbg.UCPP` translates `D`, `Dm`, and `Da` from `Kernel/KDbg.HC`.
The dump retains 16 bytes per row, short-row padding, offset and address
formats, and the character output through `PutChars`. `Da` uses the
symbolic formatter for the address stored in each pointer slot. The
HolyC exports use the defaults and argument order from `KernelC.HH`.

## Kernel math helpers

`Kernel/KMathB.UCPP` follows the function order and branches in
`Kernel/KMathB.HC` for `Clamp`, `Min`, `Max`, `Pow10I64`, `FloorU64`,
`CeilU64`, `RoundI64`, `FloorI64`, and `CeilI64`. Unsigned intermediate
addition and subtraction preserve 64-bit wraparound; signed remainders
retain the reference's negative-divisor behavior. `RoundI64` removes the
signed remainder. `CeilI64` keeps its separate negative-input branch,
including the result of -10 for `CeilI64(-1,10)`.

Each zero-argument random function in `Kernel/KMathB.HC` has a separate
entry in `Kernel/KMathB.asm`. HolyC and C++ share that entry. The integer
functions return the low bits with the requested sign or zero extension.
`Rand` masks the low 62 bits and multiplies by the exact power of two
2^-62. It returns the resulting F64 bits in RAX. All seven entries sample
the timestamp counter once per call when timer randomness is enabled.
`TaskInit` calls `Seed(0, task)` to clear the fixed-seed flag and mix in
the timestamp, as it does in `Kernel/KTask.HC`.

`Kernel/Sched.HC` leaves window updates to callers of `TaskQueIns` and
`TaskQueRem`. The translations in `Kernel/Sched.UCPP` only relink the
queue. `TaskQueInsChild` inserts a child before the parent's last child
with interrupts masked. As in `Kernel/KTask.HC`, `Spawn` sets the CPU and
parent hash table before linking the task. `TaskDerivedValsUpdate` requests
a new Z buffer when the caller asks for it and the window is visible.

The HolyC entries for the first nine functions in Terry A. Davis's
`Kernel/KMathB.HC` read the argument slots directly in `Kernel/KMathB.asm`.
The native sound, ODE, formatting and directory routines still call
`ClampCpp`, `Pow10I64Cpp` and `CeilU64Cpp` with register arguments.
`ClampCpp` puts those bits on the stack and calls `ClampHC` so both
entry points use the same comparisons.
The x87 comparisons use `FCOMIP` as in `Compiler/BackFB.HC`. For unordered
inputs, `Min` selects the second operand and `Max` selects the first.
`Clamp` selects the upper bound when the upper comparison is unordered.
Each function returns the original slot bits, including signed zero and
NaN payloads. `FloorI64` and `CeilI64` use the sign before adjustment to
decide whether to subtract the step after removing the remainder.

To measure those nine calls, run
`make -j4 run RUN_ISO=build/math-time.iso VMWARE_DIR=VMs/math-time`.
[MathLeafTime.HC](../Linux/Fixtures/MathLeafTime.HC) prints seven TSC
deltas to the VM's serial log, each for 200,000 iterations. Compare the
three result fields before comparing times. On VMware Workstation with
one CPU and 1 GiB, two GCC boots of `9ea6c254` gave medians of 27,289,454
and 25,343,653 ticks. Two alternating boots with direct entries gave
13,379,770 and 12,293,514 ticks. All runs returned
`7393FFFFFFF3CAF8 C000000000000000 3FF0000000000000`. The timings
cover this loop on UnholyOS only.

`Compiler/RuntimeHeaders.UCPP` supplies the signatures from `Kernel/KernelC.HH`.
`Kernel/KLoad.UCPP` and the explicit `KUtils.asm` adapters expose the same
HolyC names, argument order, return register, and callee stack cleanup.
The focused fixture runs through both source execution and a guest-built
TOSB module; the host driver compares them with the pinned runtime trace.
Unmasked floating-point exceptions remain outside this comparison.

## CPU divide errors

`IntDivZero` in `Kernel/KInts.asm` builds the interrupt handler frame
and calls the existing HolyC throw entry with `'DivZero'` on core 0.
This follows `IntDivZero` in `Kernel/KInts.HC`. The throw retains the
faulting instruction in the caller chain and unwinds to the first
HolyC handler that accepts the exception. On a secondary core,
`IntDivZeroAP` passes the saved instruction pointer and `Div Zero`
to `MPCrash`. The processor sends `I_MP_CRASH` to core 0 and halts.
`IntMPCrashCpp` prints the saved CPU, task and address before
calling `Panic`.

## Interactive debugger

`Compiler/OptLib.UCPP::OptClassFwd` follows the class-forwarding chain
used by the original `Adam/ADbg.HC` class and register reports. Its
HolyC entry returns the final class record. The guest compiler also
publishes the register-count and no-register constants used by those reports.

`Kernel/EdLite.UCPP` follows `EdLite.HC` for the debugger's raw text editor.
It draws the line queue through `RawPutChar`, reads keys through `GetKey`,
and writes LF-separated lines while preserving the opaque data after the
first NUL. Escape saves and Shift-Escape discards edits. The editor
restores the entry task's raw, debugger, single-user and interrupt state.
It changes line allocation to return safely if memory runs out.

`Kernel/EdLite.asm` passes the list head, current line, character index
and left column to `EdLiteUpdate`. The cursor stays at the computed
column because `char_bmp_displayable` excludes the final byte `0x7F`.
`Kernel/KDbg.asm` exposes `SysGetStr2` and `DbgHelp` with one and zero
stack arguments respectively. `DebugInputProbe.HC` calls all three
entries and checks tab expansion, horizontal scrolling, backspace,
an empty input line, the height of the help text and stack cleanup.

Raw `Ed` calls use `EdLite`. `Fix` opens the saved file-and-line string.
`EdLite.HC` sets raw, debug and single-user mode before `FileRead` and
restores them after `FileWrite`. A file exception therefore leaves all
three modes on. A failed save also leaves `RWF_SHOW_DOLLAR` on and
`RWF_SCROLL` off. The read and write tests in `DocFileErrors.HC` record
those flags and restore the caller's settings before continuing.
Before Adam starts serving requests, `Kernel/BlkDev/DskFile.UCPP` reads
absolute paths without changing the loader's directory. A checked read
on an absent drive reports `Drv` at this stage too. Otherwise `EdLite`
opens an empty buffer and waits for the first key.

`FixSet`, `Fix` and the Compile Check action in `Adam/DolDoc/DocCodeTools.HC`
yield while waiting for `SEMA_FIX`. They release the semaphore before
opening an editor or moving the cursor. A task waiting on the same CPU
must give the owner a chance to finish updating `dbg.fix_file_line`.

In `Kernel/EdLite.HC`, `FixSet` formats the link before it takes the lock.
It frees the old link under the lock and calls `AStrNew` for a separate
copy on Adam's heap. The formatted string remains on the caller's heap,
even when Adam is the caller. `Fix` copies the saved link with `StrNew`
while holding the lock.

Native diagnostics have their own cleanup rules. The indexed parser
and Adam's loader before DolDoc starts release the temporary string so
a failed source load retains only the debugger's copy. The kernel image writer compiles
generated input with no file to reopen. It leaves the previous editor
location alone.

`Kernel/FunSeg.UCPP` follows `FunSeg.HC` for `E` and `Man`, which use
`EdLiteFileLine` in raw mode and the DolDoc editor otherwise. The native
adapters preserve the reference arguments and defaults.

`EdLiteProbe.HC` feeds both guests the same key sequence. GCC, Clang,
and pinned TempleOS returned `EdLite checks 3F` under QEMU 8.2.2 with
one `qemu64` CPU and 512 MiB of RAM. The checks cover line joining,
cancel and save, the compressed document's binary tail, `Ed`, `Fix`,
`Man`, `E`, and restoration of the editor's mode and interrupt state.

`Kernel/KMain.UCPP::SysGlblsInit` calls `IntFaultHndlrsNew` after
allocating the function segment cache, following Terry A. Davis's
`Kernel/KMain.HC`. The 256 seven-byte handlers belong to the calling
task's code heap. `IntInit1` allocates the IDT on the boot processor.
`IntInit2` masks interrupts while installing gates from the existing
handler table, then restores the incoming flags. Native startup installs
its extra APIC spurious vector at 255 separately so a later `IntInit2`
preserves that gate. `IntsInit` programs the two interrupt controllers.

`Kernel/KMisc.asm` adapts the one task argument of `IntCore0TimerHndlr`.
`IRQ_TIMER` passes the interrupted task in RDI on its direct C++ call.
The handler ignores the argument as it does in `Kernel/KMisc.HC`.

As in `Kernel/KInts.HC`, `INT_FAULT` in `Kernel/KInts.asm` replaces
only the low byte of `CTask.fault_num`. It uses that byte to select
one of 256 bits in `INT_FAULT_ERR_CODE_BITMAP`. The original reads a
32-bit index here. Limiting the index to the vector keeps the lookup
inside the table even if a program changed the rest of the field.

The handler restores the interrupted stack and frame pointer and passes
the full fault number and error code in RDI and RSI to `Fault2`. The
HolyC adapters for `Fault2` and `Fault3` in `Kernel/KDbg.asm` read
the same values from the stack. After a debugger callback returns,
`RESTORE_FS_TASK` reads the current task and checks it can resume.
`Fault2` prints the numeric instruction pointer before resolving its
symbol. `Fault3` saves the flags and disables interrupts before `Dbg2`
starts the terminal on the faulting task.
`Dbg2` installs the raw `SysGetStr2` reader until that terminal exits.
In `Kernel/KDbg.asm`, `PanicHC` saves the flags, disables interrupts,
stores the message, number and panic byte, then issues `INT I_DBG`.
The saved instruction pointer addresses `POPFQ` in `Panic`, so the
debugger can identify the function before Adam loads the source maps.
`DbgHC` calls it with a zero panic byte. The System V entries pass
the same three arguments on the HolyC stack.
The debugger restores the console state before returning through
`TASK_CONTEXT_RESTORE`.

`Kernel/KDbg.HC::Dbg2` calls `Ui` in raw mode and `U` in a terminal document.
The document retains the highlight commands around the instruction.
`RawDr` asks for the instruction alone. The debugger test enters `Dbg2`
directly after the first resume. It queues the resume command as key
messages before entering the debugger with interrupts disabled, then
saves the terminal document and checks both highlight commands and the
one-byte return instruction.

The NASM entry leaves the hardware frame beneath the interrupted stack
pointer for the C++ call and restores the saved pointer with `IRETQ`.
The native path polls the keyboard and enters the debugger terminal
immediately after setting focus. The raw cursor uses the block glyph
from Message.HC so blinking preserves the prompt.

`BptFind`, `BptS`, `BptR`, `B`, and `B2` use the task's `CBpt` list.
`TASK_CONTEXT_SAVE` restores the original bytes and
`TASK_CONTEXT_RESTORE` installs the selected task's breakpoints unless
the task is single-stepping. `G` checks the saved instruction pointer,
`S` sets its trap flag, and `G2` clears the breakpoints before resuming.
When `G` or `S` selects another task, it uses the debugger-aware `Exit`
path from `Kernel/KTask.HC`. `Fault2` restores the raw display and mode
flags on the way out. A nested debugger processes the pending task exit
again after restoring the outer debugger's mode.
The register definitions from `KernelA.HH` expand to the saved task
fields, so commands can read and write registers in the interrupted
context. Early boot faults and secondary cores still use the boot fault
report. `DebugExtensionProbe.HC` installs a HolyC resume handler, hits a
breakpoint, checks the saved instruction pointer and callback arguments,
and advances the pointer so execution returns to the caller.

`Kernel/StrB.UCPP` passes `Help` to the debugger's command list or opens
the help index as in `Kernel/StrB.HC`. `DocTop` in
`Adam/DolDoc/DocRecalcLib.UCPP` moves the popup cursor to the beginning of
that document. The keyboard test covers the debugger help path.
External debugger callbacks and nested faults remain outside the
tested behavior.

## Kernel bit-field helpers

`Kernel/KUtils.asm` follows `_BIT_FIELD_EXT_U32` and `_BIT_FIELD_OR_U32`
in `Kernel/KUtils.HC`. Both routines address the byte containing the bit
offset and access a quadword there. Extraction uses the x86 shift-count
mask, so widths 0 and 64 both produce zero. Both routines pop 24 bytes
of arguments. `Kernel/KLoad.UCPP` exports the assembly labels and
`Compiler/RuntimeHeaders.UCPP` supplies the HolyC declarations from `KernelB.HH`.
The same tables expose `BEqu` for the existing `_BEQU` entry point.

## String scanning and transformations

`StrScan` in `Kernel/StrScan.UCPP` follows `Kernel/StrScan.HC`'s format
loop and conversion order. The variadic adapter in `Kernel/KUtils.asm`
passes the two fixed arguments, argument count, and inline argument
vector to C++. The caller retains responsibility for the variadic stack.
`Kernel/KLoad.UCPP` and `Compiler/RuntimeHeaders.UCPP` expose the original name
and typed signature.

Literal format characters advance the source without testing equality.
An unspecified width ends at the following format character; a fixed
width consumes its full byte count, including embedded NUL bytes.
Justification and precision values do not change conversion, but runtime
widths and precision still consume their arguments. The zero-width
precision branch retains its separate reference control flow. `%s`
takes a pointer to a destination pointer, `%c` and `%C` write one byte,
and numeric, date, list, and define conversions write eight bytes.
For `%s`, `StrCpy` in `Kernel/StrA.HC` skips a null destination.
The scanner still consumes the field and reads the next argument.
It copies from a temporary field buffer, so a write into the source
can change the bytes read by the next directive. `FileExtRem` and
`CFileNameTo` in `Kernel/BlkDev/DskStrA.HC` and `DskStrB.HC` also
call `StrCpy`. The first clears the dot after copying the extension.
The second clears the directory name before checking the input.
Missing arguments and a null format raise `Scan`. Argument checks that
follow allocation retain that ordering on the exception path.

The `%Z` conversion calls `DefineMatch` with the field buffer. If the
list is missing, the saved callers start with `UndefinedDefine`,
`Define`, `DefineMatch` and `StrScan`. A bad flag passed to `Size`, `FF`,
`Zip` or `Unzip` reaches `ScanFlags` from that command. Each command
looks up `ST_FILE_UTIL_FLAGS` separately for the default and the user
flags, as in `Adam/ABlkDev/ADskB.HC`.

`Str2F64` follows the byte reads and branches in `Kernel/StrScan.HC`,
including its lookahead for the CP437 infinity byte and its returned end
pointer. Unsigned accumulators preserve the reference's signed 64-bit
wraparound in the significand, fractional digit count, and exponent.
The decimal scaling step loads the signed integer directly into x87,
multiplies by `Pow10I64`, and stores the final binary64 result. Converting
the integer to binary64 before multiplication loses a bit for inputs
such as `9007199254740993e-1`. The existing null-input guard remains.

`Str2Date` uses `MStrUtil`, `StrNew`, and `StrFirstRem` in the reference
allocation and parsing order. Relative day offsets are parsed before
reading the clock. Calendar boundaries retain the fractional day and
32-bit day wraparound. Each local-time adjustment reads the exposed
`local_time_offset`. The documented calendar table guards still apply.
`GetDate` and the `%D` arm of `StrScan` enter the HolyC frame for
`Str2Date`. Heap callbacks can identify the two copies made by
`MStrUtil`, the working copy and the three matching releases.

`DocDataScan` in `Adam/DolDoc/DocForm.UCPP` uses an eight-byte temporary
for small scalar fields and passes larger destinations directly to
`StrScan`. The assembly call site passes both words in the original
`DocDataScan` frame. A numeric edit shorter than `min_col` still reaches
the scanner. A missing format raises `Scan` after the underscore is
removed. A resizable string copies the text without reading the format.
The editor probe checks these cases, the heap callback, overlapping
strings and the exception callers. It times 4,096 scans separately from
512 format and scan pairs.

The routine retains tag truncation, terminator restoration, and
reallocated string ownership from `DocForm.HC`. Neither field routine
takes a second document lock. Like `DocForm.HC`, `DocFormFwd` and `DocFormBwd`
move the cursor without changing `DOCf_BREAK_UNLOCKED` or the caller's
lock. The editor probe sets the flag with breaks disabled, then moves
from either end of a form. An extra call to `DocLock` would clear it.

The probe also reads and writes unaligned signed and unsigned fields,
checks the adjacent bytes and tests the largest unsigned and smallest
signed decimal values. The scanner uses the digit range alone for
radices 2 through 10. The cases for `0b`, `0d` and `0x` follow
`Kernel/StrScan.HC::Str2I64`, including the end pointer after each parse.

For a valid list value, `DocDataFmt`
formats the label with `MStrPrint`, frees the old tag and copies the new
one to the document heap. The paired editor probe checks the three
allocation sites and the caller of each scan. A list with no tag stores
zero, and a checkbox with no tag still stores its checked state.
The compiler exposes the existing `CDocEntry.define_str` and `my_fmt_data`
members with offset assertions. Native pointer and metadata validation
still restrict invalid document entries.

The compiler exposes `MSize` and `MSize2` through the `_MSIZE` and
`_MSIZE2` adapters. It declares `CTask.code_heap`, `CTask.data_heap` and
all 14 fields of `CHeapCtrl` from `Kernel/KernelA.HH`. The declarations
in `Compiler/KernelRecords.UCPP` include the block lists, the unused
allocation list and the 128 pointers in `heap_hash`. The VMware symbol
comparison checks their names, types, offsets and array dimensions
against the live TempleOS records.

`Kernel/KernelC.HH` declares the 17 character bitmaps in Terry A. Davis's
`Kernel/StrA.HC` as public arrays of 16 unsigned 32-bit words. Each
`char_bmp_*` name points to the same 64 bytes that the kernel and lexer
use. The compiler records the array dimension and the `Char/BitMaps`
help index. The source links open the corresponding definitions in
`StrA.HC`. `Linux/Fixtures/CharMapProbe.HC` checks the declarations,
word indexing, array sizes and the two lexer choices for `@`.

`Kernel/StrA.UCPP` implements `Spaces2Tabs`, `StrUtil`, the first and last
marker operations, and `StrFind` in reference order. `Kernel/StrA.asm`
retains the `_STRMATCH` instruction sequence, local label order, and
`RET 16`, with a separate C++ argument adapter. `Kernel/StrB.UCPP`
implements `Tabs2Spaces`, `ScaleIndent`, and `MStrUtil`. The public
`SUF_*` and `SFF_*` flags come from `Kernel/KernelA.HH`.

Whitespace transformations precede case and safe-dollar conversion.
Trailing-only trimming preserves the first whitespace byte, and tab
columns continue across newline bytes. `StrFind` applies its leading
and trailing label checks in sequence. Allocated transformations keep
the reference allocation and freeing order; indentation uses the x87
rounding helper. Invalid pointers, malformed widths, allocation
exhaustion, and extreme indentation factors require further comparison.

`Kernel/StrA.UCPP::WildMatch` follows Terry A. Davis's `Kernel/StrA.HC`.
A star scans for the next byte literally, including a following question
mark or star. An empty input succeeds if the remaining pattern starts
with a star. `Kernel/BlkDev/DskStrA.UCPP::FilesFindMatch` shares the
matcher and ends each mask at a semicolon. The file-mask list stops
at its first empty component. The standalone call treats semicolons
as ordinary bytes.
On a failed suffix match, the retry resumes after the byte matched by
the star. A retry before that byte would match it again and repeat the
same suffix comparison.

The HolyC entry for `FilesFindMatch` allocates two mask buffers and,
when the name contains a slash, two full-length name buffers. It runs
the requested file-type filters on each positive match. For example,
`*;!*.GR` with `FUF_JUST_GR` can raise `OutMem` while testing the GR
filter before reaching the exclusion. The scanner advances through
the mask copy without shifting the remaining bytes. Internal filesystem
walks reuse the scanner with borrowed strings so they can run while a
drive is locked.

[FileMaskHeapProbe.HC](../Linux/Fixtures/FileMaskHeapProbe.HC) gives
the heap zero through eight free slots. It checks each failed allocation,
the bytes still in use on an exception, and the normal cleanup paths.
The test also covers exclusions, empty components and masks with a path.

The DVD includes Terry A. Davis's original `Demo/Templates/Util1.HC`
and `Util2.HC`. The file template test follows their recursive file
listing and DolDoc read/write paths on a RedSea RAM drive.

## String comparison entries

`Kernel/StrA.asm` retains the instruction and label order of `_STRCPY`,
`_STRCMP`, `TO_UPPER`, `_STRICMP`, `_STRNCMP`, `_STRNICMP`, `_STRMATCH`,
and `_STRIMATCH` in `Kernel/StrA.HC`. The counted
comparisons test the count before reading either string, so a zero count
returns zero even for null pointers. Negative counts continue until a
mismatch or NUL. Results are exactly -1, 0, or 1, with unsigned byte
ordering and ASCII-only case folding.

The raw `TO_UPPER` entry reads and writes `AL` while preserving the other
bits of `RAX`. The comparison entries retain their HolyC stack arguments
and `RET 16` or `RET 24` cleanup. The explicit C++ adapters for routines
that use `BL` as scratch preserve `RBX` and translate the SysV argument
registers into that stack layout. `_STRCPY` retains its null destination
and null source behavior. Its C++ adapter `StrCpyCpp` uses the SysV
argument registers directly. Like the HolyC entry it reads and writes
one byte at a time, in order, through the terminating zero. The host
string test compares both entries on overlapping and unaligned buffers.

`_STRIMATCH` retains its null and empty needle
checks, preserves `RSI` and `RDI` and leaves the last folded byte in `BL`
when it compares a nonempty needle. The private `StrIMatchCpp` entry
uses SysV scratch registers. It masks bit 5 during the first-byte scan
only when the needle starts with an ASCII letter. In the suffix, a
different pair matches only if the bytes differ by that bit and fold to
a letter. `Linux/TestStrCompare.cpp` compares the returned pointers with
`_STRIMATCH` for all 65,536 byte pairs in both positions.
`KLoadExports.UCPP` exports the original raw symbols and public names.
`RuntimeHeaders.UCPP` supplies the
signatures from `Kernel/KernelC.HH`, including required count arguments.

`Str2F64` now calls `StrNCmp` for its infinity prefix, and `Str2Date`
uses it for the four calendar prefixes. The date scanner calls the
existing `StrOcc` for its slash test. Its public declaration retains
the reference header's `U8` character argument, while the internal C++
entry accepts the existing integer-width argument.

## Kernel string definitions

`Kernel/KDefine.UCPP` implements `DefineLoad`, `Define`, `DefineCnt`, and
`DefinePrint` alongside the existing list functions from Terry A. Davis's
`Kernel/KDefine.HC`. `DefineLoad` allocates the record in the current
task's data heap, copies its name and string, sets `cnt` to -1, and leaves
`sub_idx` null. A null source string becomes an allocated empty string.
Adding another definition with the same name prepends a new record;
removing it reveals the older definition.

`Define` returns the record's copied data for either a string or a list.
`DefineCnt` returns its signed count. A null lookup name returns null or
-1, respectively. A missing name reaches `UndefinedDefine`, which prints
the diagnostic and throws `UndefDef`. When `%S` or `%Z` fails, the guest
leaves the bytes already written to the destination in place. It does
not append a NUL. The native buffer helper can release its own allocation.
`DefinePrint` formats first, calls `DefineLoad`, then frees the temporary
string. A formatting exception therefore occurs before publication.

The adapters in `Kernel/KDefine.asm` have exports in `Kernel/KLoadExports.inc`.
`Compiler/RuntimeHeaders.UCPP` registers the public declarations from
`Kernel/KernelC.HH`. `Define` and `DefineCnt` pop one stack argument.
`DefineLoad` pops two and passes its real HolyC frame. `DefinePrint` has
two fixed arguments followed by `argc` and inline `argv`, with caller
cleanup. Its return type is `U0`.

Direct calls to `DefineLoad` and `DefineLstLoad` record their HolyC
caller's address. Both use `MStrPrint` for the address string, so heap
callbacks see its temporary buffer, the copy and the release. Each
`DefinePrint` call has a separate buffer for the value. The return
address that `DefineLoad` puts in the source link belongs to `DefinePrint`.

In the installed source index, `Define`, `DefineSub`, `DefineCnt` and
`DefineMatch` lead to the HolyC entries in `Kernel/KDefine.asm`. Names
ending in `Cpp` lead to the C++ functions in `Kernel/KDefine.UCPP`.

Direct C++ callers can release an unpublished definition and return
null. The startup list initializers call the same HolyC entries as
guest programs. `DefineLoad`, `DefineLstLoad` and `DefinePrint` raise
`OutMem` at the failed allocation.
Earlier allocations stay on the caller's heap. In `Kernel/KDefine.HC`,
Terry A. Davis copies a list's name and creates its source link before
allocating the list data and then its index. The native loader now
follows that order.

`StrPrintJoin` raises at the read of a missing argument, before formatting
a replacement value or appending the completion NUL. Earlier bytes remain
intact. With a null destination, `Kernel/StrPrint.HC` allocates `STR_LEN`
bytes before reading the format. `Kernel/StrPrint.asm` keeps the entry
for `StrPrintJoin` next to `StrPrint` and the other variadic formatters.
`StrPrintJoinHC` allocates the buffer through `_MALLOC` and passes it
to `CPrintOut`. Direct C++ callers
allocate the same buffer in `CPrintOut`. The first
missing argument leaves that allocation in place. Bulk copies and padding
stop at each `MSize` boundary so the next allocation matches `SPutChar`,
even when only the terminator needs more room.

For a caller-owned buffer, `StrPrintJoinGuest` writes literal text and
bare `%s` fields in order. Like `OutStr` in Terry A. Davis's
`Kernel/StrPrint.HC`, it measures the field before copying forward.
When the destination starts one byte into `abcd`, the four stores
write `aaaa`. The next directive sees the remaining arguments. A throw
leaves the bytes written so far and skips the final NUL.

`StrPrintJoin` accumulates widths, precision and auxiliary digits in
64-bit words. It starts a new auxiliary number at each percent sign.
Within a directive, `%h1h2c` repeats the character twelve times and
`%h*h2c` appends the digit 2 to the argument supplied by the star.
`make test-format-missing-args` checks these cases, overlapping strings
and buffer contents on error using `PrintPaths.HC`.

For a single `%s` with a null destination, `StrPrintJoinGuest` copies
a short string through its terminator in one pass. A null string
argument yields the empty string.
At 144 bytes the ordinary formatter handles growth. `Print` keeps
the buffer on the stack across `PutS` and releases it through `_FREE`.
This lets the allocation and free callbacks in `Adam/Opt/Utils/HeapLog.HC`
find the same call sites as in `Kernel/StrPrint.HC`.

The guest entries in `Kernel/KUtils.asm`, `Compiler/CMain.asm` and
`Compiler/CMisc.asm` call `StrPrintJoin` with the original argument
vector. `Kernel/KExcept.HC::throw` records the return addresses before
running a handler. On a missing argument the native formatter starts
the walk in `StrPrintJoin` as well. Its return address falls in the
HolyC adapter. The next address identifies the public print function
and the one after that identifies its caller. A direct call to
`StrPrintJoin` has no intervening print function.

Following `Compiler/CMisc.HC`, `StreamPrint` frees the buffer returned
by `StrPrintJoin`. Both `StreamDir` and `Adam/DolDoc/DocFile.HC::StreamDoc`
call the HolyC entry with the format and arguments. Outside an `#exe`
block, `StreamPrint` calls `PrintErr` while its arguments are still on
the stack. A key device can inspect the original format string, count
and values, including the zero counts for tabs and newlines.

Existing list index arrays
still point to the original list strings, and `HashDel` still leaves
their `sub_idx` allocation alone, following the pinned implementation.
The common fixture and runtime evidence are recorded in
[Boot.md](Boot.md#kernel-string-definitions). Full Adam definition
initialization requires further translation.

## Kernel system definitions

`Kernel/KDefine.UCPP::SysDefinesLoad` preserves the ten lists in pinned
`Kernel/KDefine.HC::SysDefinesLoad`, in their original order. Their 170
entries occupy 980 literal bytes, including the final empty strings.
This replaces the separate native color and file-flag initialization
helpers. The record, name, copied data, index, and source link for each
list belong to Adam's data heap; the index pointers retain the original
strings in the kernel image.

`Kernel/KDefine.asm` exposes `SysDefinesLoad` as a zero-argument HolyC
procedure. Native startup catches a failed call with `CallHolyC0Checked`.
`UndefinedDefine` takes one name, prints the diagnostic and throws
`UndefDef`. `DefineEntryProbe.HC` loads two sets of lists into
a temporary task hash table, checks lookup order and source addresses,
then restores the original table before exercising the exception.

| List | Entries |
| --- | ---: |
| `ST_OFF_ON` | 2 |
| `ST_HTT_TYPES` | 32 |
| `ST_DAYS_OF_WEEK` | 7 |
| `ST_MONTHS` | 12 |
| `ST_FILE_ATTRS` | 13 |
| `ST_FILE_UTIL_FLAGS` | 25 |
| `ST_BLKDEV_TYPES` | 6 |
| `ST_DRV_TYPES` | 6 |
| `ST_COLORS` | 16 |
| `ST_INT_NAMES` | 51 |

The intervening space entries remain intact. `ST_INT_NAMES` places
`MP Crash`, `Wake`, and `Dbg` at indices 48, 49, and 50. The reference's
HolyC `$$` spelling in the file-utility list becomes one literal `$` byte
in C++.

`Kernel/KMain.UCPP` follows the reference's relative sequence through
`UncachedAliasAlloc`, `LoadKernel`, `SysGrInit`, `SysDefinesLoad`, and
`IntInit1`. Adam's task record, hash table, and heaps already exist when
the kernel symbols and definitions are registered. The new boolean
initialization gate returns before interrupt setup on failure and leaves
earlier successful registrations in place. Pinned HolyC does not perform
those allocation checks. `Core0Init` sets up the CPU array, idle task
and bootstrap processor's APIC between `SysDefinesLoad` and `IntInit1`.

The system lists therefore precede compiler loading, while
`Compiler/CInit.UCPP::CmpLoadDefines` supplies its fourteen lists when the
module entry starts. Adam runs the original `ST_RAINBOW_10` definition with
the palette source. `LoadDocDefines` in `Adam/ADefine.UCPP` publishes the
document values in the caller's hash table. Startup checks the C++ success
flag. The private HolyC function returns `U0` as in `Adam/ADefine.HC`.
Each of the sixteen values has its own `DefinePrint` call, as do the
five boot addresses from `BootDVD.HC`, `BootHD.HC`, `BootMHD.HC` and
`BootMHD2.HC` in `Adam/Opt/Boot/MakeBoot.UCPP`. The hash entries keep
their shared `AD:` address in `DefinePrint`. For Adam's original entry,
`DocManualSource` opens the line that names the value. A new definition
in a user task keeps its own live source link. `DocIndexProbe.HC`
checks this for both a direct definition and a formatted one.

The kernel retains 50 allocations totaling 4,376 bytes for its ten
lists. Each source link occupies a 32-byte heap block. The
`DefineLinks.HC` heap callbacks see 70 events, including a temporary
allocation and a release for each link. The same fixture checks 98
events for the compiler and 28 for `GrInit1`, `GrInit3` and `GrInit4`.
It compares the copies, pointers into the original lists and caller
addresses with the definitions made at boot. See
[Boot.md](Boot.md#kernel-system-definitions) for the failure checks.

## Color conversion

`Kernel/KDefine.UCPP` follows the remaining declarations in Terry A. Davis's
pinned `Kernel/KDefine.HC`: `Color2Str`, `str2color_lst`, `Str2ColorU16`, and
`Str2ColorU32`. The color records retain their two-byte and four-byte layouts.
The native bridges pass packed integers, matching the reference's
`public U16 class` and `public U32 class` declarations. Explicit HolyC
adapters and typed compiler metadata preserve the argument and result types.
The mutable `str2color_lst` pointer also has a raw data export, matching the
reference's ordinary AOT global export. It has no added typed header
declaration; both parsers read its current pointer value.

| Function | HolyC arguments | Result | Stack cleanup |
| --- | --- | --- | ---: |
| `Color2Str` | Buffer, packed `CColorROPU32` | Original buffer pointer | 16 bytes |
| `Str2ColorU16` | String pointer | Packed `CColorROPU16` | 8 bytes |
| `Str2ColorU32` | Mutable string pointer | Packed `CColorROPU32` | 8 bytes |

`Color2Str` clears the destination, writes `TWO|` before `HALF|`, then writes
the palette name, `TRANSPARENT`, or `INVALID`. It writes the second color
only when `ROPF_DITHER` is set; probability-dither alone does not select that
path. Other raster-operation bits are omitted. Palette names are passed
to `CatPrint` as format strings, as in the reference. A shadowed `ST_COLORS`
definition can therefore expand percent escapes or raise a formatting
exception.

`Str2ColorU16` does not change its input. It stops at NUL or any character
in `str2color_lst`, initially `/,)}>`. Alphabetic tokens accumulate `TWO`
and `HALF` flags or replace the current color. Matching uses the existing
case-insensitive definition lookup, including unique abbreviations and
ambiguous-prefix rejection. Numeric parsing delegates to `Str2I64` with
radix 10, retaining its explicit radix-prefix behavior. Values from 0
through 255 fit the color byte; 16 is the invalid sentinel. An invalid
token or out-of-range number returns that sentinel and discards flags.
The parser allocates and frees alphabetic tokens in the reference order.

`Str2ColorU32` allocates a segment buffer for each non-null call and uses
`StrFirstRem` to remove the first segment and delimiter from the caller's
string. A single color leaves an empty string. Remaining text supplies
the second color and enables dither; the second parser stops at its next
delimiter. The reference never frees the segment buffer, including on
failure, and the translation retains that allocation. A null input returns
the invalid sentinel without allocating. The split buffer stays on the
task's heap. The allocation calls use the original HolyC frames.

`ColorFrames.HC` records the five heap callbacks for `BLUE/RED`. The
first allocation belongs to `Str2ColorU32`. Both token allocations and
their frees pass through `Str2ColorU16` and then `Str2ColorU32`.
The test frees the retained buffer after checking its address and contents.
It also shadows `ST_COLORS` with a format that needs an argument. The
throw passes through `StrPrintJoin`, `CatPrint` and `Color2Str`, leaving
the literal prefix in the output. Allocation exhaustion needs a separate
check.

The original definition test reads the heap owner 16 bytes before each
pointer. The original color test expects 24 bytes for a four-byte string
and its allocation header. With `HEAP_DEBUG=1` the owner is 48 bytes
before the pointer and that allocation takes 56 bytes. The boot driver
checks the exact output in each mode. `DefineHeap.HC` also verifies
the record, name, data and source link with `MHeapCtrl`, `MSize`,
`MSize2` and `sizeof(CMemUsed)`. It requires the definition total
to return to baseline and the color conversion to retain one allocation.

The reference Sprite code uses these routines when formatting and parsing
color elements and building its bitmap menu. Those callers still require
translation; the common public-API fixture does not establish Sprite
subsystem parity. Exact comparisons and their limits are recorded in
[Boot.md](Boot.md#kernel-color-conversions). The color-name formatting
error case also exposed the shared formatter's deferred missing-argument
error. `CPrintArgs::Take` now raises immediately; a separate supplied-buffer
fixture checks partial output, dynamic arguments, and exception restoration.
`Compiler/RuntimeHeaders.UCPP` also registers the existing `CatPrint` export with
the reference's two `U8 *` fixed arguments, variadic caller cleanup, and
`U8 *` result.

## Music playback

`Adam/Snd/SndMusic.UCPP` contains the clock, notation parser, and playback
routines at the path of the split `Adam/Snd/SndMusic.HC`. For `Play` ties,
native startup follows `Adam/ASnd.HC`, which stock startup loads through
`Adam/MakeAdam.HC`. That version keeps the speaker sounding through the
staccato gap of a tied note. Its note converters also follow `Adam/ASnd.HC`.
`Adam/ASnd.UHPP` retains the packed `CMusicGlbls` layout, including its
seven-entry note map.
Native Adam startup uses the translated sound entries and resets music
after loading the graphics sources. The compiler registers the HolyC
signatures, defaults, and packed records, including one shared `music`
record for native callers and guest code. Its help links open Terry A.
Davis's original `ASnd.HC`, which also remains available to the separate
original startup image. `Play` uses the speaker and scheduler routines
and calls `Kernel/StrA.HC::LstSub` through a HolyC adapter for lyrics.

`MusicSetNoteLen` retains the pinned HolyC literal's binary64 value for
`0.25`, `0x3FD0000000000001`. C++ parses the same decimal spelling as
`0x3FD0000000000000`, so the translated sixteenth-note case uses the
observed bits explicitly. Triplet and dotted modifiers operate on that
value. The default tempo, staccato factor, and other note lengths use
matching C++ constants.
The native and guest-compiled beat routines disable interrupts while
updating the clock fields. `Beat` and `MusicSettingsRst` wait on
`SEMA_TMBEAT` only when more than one CPU is online, then clear the bit
and restore the saved interrupt flags.
The x87 code in `Adam/Snd/SndMusic.asm` preserves the reference's binary64 stores
for the accumulated beat, tempo numerator, note duration, and two note
intervals. It keeps the final deadline and fractional correction
arithmetic at x87 precision through their result stores. The
precision probe resolves the ordinary HolyC functions. On UnholyOS it
checks that their addresses match the native exports.
The `tM` sum of jiffies and correction remains on the x87 stack through
the division by `JIFFY_FREQ`. The HolyC and C++ entries share the same
assembly body. Both take no arguments and return the binary64 bits in
RAX. The probe compares inputs with corrections near half a binary64
step to catch a premature store of the sum.
`Play` reads unsigned score bytes. After modifiers, `Adam/ASnd.HC`
tests only the upper bound of the note index. For example, `@` selects
the high byte of `music.note_len`, and a following sharp still belongs
to that note. The rewrite reads those bytes through the packed music
record. The JIT allocates `music` on Adam's code heap in
`Compiler/PrsStmt.HC`. For bytes 17 through 32 the native entry models
the preceding `CMemUsed` fields from `Kernel/Mem/MAllocFree.HC`. For
bytes 1 through 16 it uses zero, matching the stock DVD without reading
unrelated storage. `MusicSetNoteLen` keeps twice the note duration on
the x87 stack through division by three, so a finite triplet can still
fit even when its numerator exceeds the binary64 range.
`Note2Ona` declares an `I8` result but leaves the full integer in RAX.
For example, `Note2Ona(137)` returns 185. Passing that result to
`Snd` converts it to the signed byte -71.

Terry A. Davis's original song stays in `Demo/Snd/OhGreat.HC`.

`DocRecalc` in `Adam/DolDoc/DocRecalc.UCPP` follows the `DOCT_SONG`
case in `Adam/DolDoc/DocRecalc.HC`. A full screen refresh clears
the document's song flag. A visited song entry sets the document and
task flags, while a drawable entry in the focused window can select
a score. `Adam/WinMgr.UCPP` follows `WinMgrSleep` in `Adam/WinMgr.HC`
and reconciles the `Song` task after the screen refresh.

`CurSongTask` in `Adam/Snd/SndMusic.UCPP` passes `music.cur_song` to
`Play` on each pass, as in `Adam/ASnd.HC`. Heap callbacks see the guest
calls through `Print`, `Snd` and `SndRst`. Both waits use `SleepUntil`.
The song task has no private score allocation.

`DocRecalc` frees the old score, resets the music settings and calls
`AStrNew` for Adam. The native renderer clears the pointer between the
free and the new allocation. If the address changed while the song task
slept, `Play` ends that pass before reading another byte. An empty score
yields for one millisecond so the renderer can supply the next one.

## HolyC control arguments

The click callbacks in `Adam/Ctrls/CtrlsA.HC` and `CtrlsBttn.HC` read
`Bool` from the low byte of a HolyC stack slot. The adapters pass the
whole slot into C++ so both GCC and Clang narrow the value before
testing it. The same rule applies to form navigation, document flags
and the link type prompt. `Linux/Fixtures/ControlBytes.HC` exercises
nonzero bytes, 256, 257 and the two adjacent output bytes of `GetLink`.

## Changing the host disc

`Adam/Host.UCPP` ports `HostChgDsk` from Terry A. Davis's `Adam/Host.HC`.
The implementation and its two HolyC adapters in `Adam/Host.asm` load
with the compiler module. The kernel supplies `ins_reg` and the existing
native device and console functions through explicit imports.
The dialog uses the selected VM from `ins_reg.host_vm` and keeps the
case-sensitive compressed-image check for VMware. Shift-Esc returns
false. Other keys run `DskChg('T')`. The checked call reports guest
exceptions and restores the saved window settings before returning.

The shared QEMU test checks the two VMware instructions, the QEMU
instructions, and the physical-disc instructions. It checks both key
paths and confirms the window dimensions and settings stack return to
their previous values. The confirmation case refreshes the mounted DVD.

## Music waveform functions

`Saw`, `FullSaw`, `Caw`, `FullCaw`, `Tri`, and `FullTri` in
`Adam/ASnd.UCPP` follow Terry A. Davis's `Adam/ASnd.HC`. The first
four compare the sign of the input's raw binary64 word, as the pinned
compiler does for `t>=0.0`. All six test the period word as an
integer, so positive and negative zero follow different paths.
The compiler now follows `Compiler/OptLib.HC::OptFixupBinaryOp1` for a
loaded `F64` compared to positive zero with `<` or `>=`. It generates a
signed comparison of the loaded bits outside the reference's
comparison-chain and logical-AND exceptions. The waveform probe checks
the resulting signed-zero and NaN cases against stock TempleOS.

`F64RemBits` in `Kernel/KMathA.asm` uses the modulo loop from
`Compiler/Templates.HC` and stores the remainder as binary64.
`Adam/ASnd.asm` keeps the subsequent division, scale, and offset
operations on the x87 stack through the reference's next binary64
store. The triangle routines store the scaled phase before comparing
it to their bounds. The public functions use the HolyC stack
convention and return the binary64 word in RAX.

`Adam/Snd/SndMath.UCPP` follows Terry A. Davis's `Adam/Snd/SndMath.HC`
for `SndWaveCtrlNew`, `SndWaveCtrlDel`, `SinPhaseCont`, and
`SndWaveAddBuf`. The compiler exposes the 72-byte `CSndWaveCtrl` record
from `Adam/Snd/MakeSnd.HC`, the waveform constants, and the three public
functions. The mixer adds to existing sample values and keeps phase
between calls. Like the reference, 24-bit samples occupy 32-bit slots
and the added value has its low byte cleared. `SndWaveMixFrames` in
`Adam/Snd/SndMath.asm` adds directly to unaligned 16-bit and 32-bit
slots. It converts the integer sample for each channel separately and
advances the phase once per frame. The C++ helpers `SndWaveTurn` and
`SndWaveNoise` update the controller at triangle turns and noise samples.

`make build/snd-mix-time.iso` runs `SndMixTime.HC` on the test kernel.
Each timed run mixes 256 blocks of 512 frames at 48 kHz. The stereo
block size follows `Sup1HDAudio/HDAudio.HC::HDFillBuf`. The fixture
starts one byte into a nonzero buffer and includes both guard bytes
in the hash. `make test-snd-wave` checks the final phase and hash for
all seven repetitions of each mix. The timing varies with the VM.

`SndMath.asm` keeps the phase-step division and multiplication together
on the x87 stack. The half-cycle comparison in `SndWaveAddBuf` uses
the x87 value of pi. The nearest binary64 value, `400921FB54442D18`,
is slightly smaller. At that value the square wave still has its high
level and the triangle keeps its current slope. The next binary64
value crosses the boundary. The full-cycle test uses the folded
binary64 constant for twice pi.

In Terry A. Davis's `Compiler/BackFA.HC`, `ICFCvt` can use `FISTTP`
on a result still on the x87 stack. The mixer converts the waveform to
the integer `j` before applying channel gain. It then truncates the
product to `k` directly. For example, multiplying 2147483647 by the
gain with bits `3E00000000200000` gives a value just below one.
Storing that product in binary64 first would change the sample from
zero to one. `SndRoundingProbe.HC` checks both signs, the half-cycle
boundary, phase wrapping and the x87 stack depth and control word.
It compares both channels for 1,024 starting levels per waveform
across sine, triangle, sawtooth and noise. In the triangle expression
the compiler stores the first product in binary64 while it computes
the second one. Keeping both products on the x87 stack changes the
triangle checksum from `3811054B11DAFE32` to `0AD8BEB4265FC146`.

`SndWaveSineY` keeps the result of `FSIN` on the x87 stack until after
the amplitude multiply. Storing the sine first changed the final phase
in the [VMware comparison](VMware.md#compare-the-pcm-mixer) even when
every byte in the output buffer matched. The QEMU comparison on the
same host missed that difference. Compare both systems on the same
virtual CPU because the low bits of trigonometric results can vary.

`SinPhaseCont` uses the same `ASin` instructions as the desktop. On a
falling slope, `SndWaveDescendingPhase` subtracts the binary64 angle from
x87 pi before storing the phase. Using binary64 pi here changes the next
sample and slope for some inputs.
The noise mixer also retains x87 precision across the multiplication and
division in `a*RandI16/U16_MAX` before storing `next_y`. In
`Kernel/KMisc.UCPP`, `Freq2Ona` retains the precision of the final
`12*Log2(...)` product until conversion to an integer; rounding that
product to binary64 first can select the next note at a boundary.

The reference leaves the sample unassigned for `WF_NULL` and unknown
waveform numbers. The translation adds zero in those cases.
`SndWaveCtrlNew` raises `OutMem` when its heap runs out of blocks.
The native file writer calls `SndWaveCtrlTryNew` so it can restore the
recording queue if allocation fails.

The DVD loads `Adam/ASnd.HC` at startup. UnholyOS also registers the
separate `Adam/Snd` library. The compiler keeps `CSndWaveCtrl`,
`CFileSND` and `SinPhaseCont` private. The phase helper accepts four
`F64` arguments through `SinPhaseContHC`. The compiler and writer share
the packed record in `Adam/Snd/SndFile.UHPP`. Its six `U32` fields take
24 bytes and the single `I16` in `body` brings the class size to 26.
`SndSourceProbe.HC` checks the visibility and help index of 16 sound
symbols and reads the declaration at each DolDoc link in the archive.

`Adam/Snd/SndFile.UCPP::SndFileCreateCpp` follows Terry A. Davis's
`Adam/Snd/SndFile.HC::SndFileCreate`. It drains the recording queue and
writes numbered `.SND` files with a 24-byte header, big-endian 16-bit
mono samples at 8 kHz, and the terminating zero sample. It uses the
reference order for shifting the first event, mixing notes, averaging,
applying reverb, and removing the DC component.
The pinned compiler feeds the converted integer bits back into the
floating-point averaging accumulator in the chained assignment. The
writer preserves this behavior. Reverb subtracts the fractional delay
before converting the sample index to an integer.

The archived writer refers to `snd.record_head` and each event's `time`.
The DVD's recording API exposes these through `scrncast.snd_head` and
`tS`. The native writer takes the queue under the sound semaphore and
restores it if allocation fails. It returns zero for a recording shorter
than one sample and limits rendering to the declared sample count when a
positive shift extends the first interval.

The split wave routines load with Adam in `Compiler.BIN`. The HolyC
adapters live in `Adam/Snd/SndMath.asm` and `Adam/Snd/SndFile.asm`.
The writer takes the kernel's sound semaphore through `SYS_SEMAS`.
It drains the queue before the first `FileWrite`. If the write throws,
the C++ caller frees its buffers and raises the same exception.
The selected directory stays as `FileWrite` left it.
`SndFileErrors.HC` checks a missing drive and a read-only RAM disk, then
writes 250 silent samples and the two-byte terminator to a 526-byte file.

`make test-snd-wave` also runs `SndFileProbe.HC` in source and loaded
form. The probe checks empty recordings, queue drainage, file names,
sizes, and complete-file hashes for plain, dry sine, averaged, echoed,
combined, and shifted recordings. The reference harness maps the three
queue identifiers in `SndFileRef.HC` and includes the pinned `SndFile.HC`
and `SndMath.HC` from byte-verified RAM files.
`SndPhaseProbe.HC` calls the private helper through a typed pointer and
compares six phase results bit for bit. It checks stack cleanup, both
file constants and the in-memory header, then tries an empty block pool
and checks the exception and both allocator locks.

The pinned `SndFile.HC` also ran in UnholyOS as source and as a loaded
module. The test wrapper maps the queue identifiers and renames the
entry point so the probe calls the archived writer. Both modes produced
the six reference file hashes.

`make test-snd-wave` compares HolyC source and guest-compiled module output
with the pinned TempleOS results. The probe mixes square, sine, triangle,
sawtooth, and seeded noise into 16-bit mono, 24-bit stereo, and 32-bit
stereo buffers at 8 and 44.1 kHz. It checks the mixed buffer hashes, final
phase bits, noise continuation state, control defaults and reset behavior.
It checks a hash of all 256 signed note frequencies and selected
frequency-to-note boundaries. The reference test loads the original
`Adam/Snd/SndMath.HC` bytes into the stock DVD's RAM drive before running
the shared probe.

## God input

`Adam/God/GodExt.UHPP` keeps the `CGodGlbls` record from
`GodExt.HC`. `GodExt.UCPP` allocates the doodle and input FIFOs on
Adam's heap before the user terminal starts. The compiler module registers
the record and the shared `god` global for HolyC.

In `Adam/MakeAdam.HC`, `GodExt.HC` precedes DolDoc and `God/MakeGod.HC`
follows AutoComplete. The kernel keeps the FIFOs.
The F6 and F7 handlers in `DocPutKey.UCPP` call the HolyC entries in
`Adam/God/MakeGod.asm` directly. Both load with `Compiler.BIN`, outside
the low memory reserved for boot.
`MakeGod.UCPP` registers the book lists and Ctrl-Alt-B, loads the
vocabulary and installs the rhythm list in that order.

`DocPutKey` calls those entries with its own HolyC frame. `GodSong` takes
no arguments. `CExeFrame::Invoke0` tells `HC_COMMAND_EXECUTE` to skip the
first push too. A one-argument call such as `GodDoodle(NULL)` still puts
one word on the stack.

`Adam/God/HolySpirit.UCPP` follows `GodBitsIns`, `GodHexIns`, and
`GodBits`. Integers enter the queue least significant bit first, and
hex digits enter most significant bit first. The timer dialog uses
DolDoc tag callbacks for the live timer and the last input timestamp.
An empty queue prompts for input and refills from `KbdMsEvtTime`.
Terry A. Davis's original `Adam/God/HSNotes.DD` is packaged at the
same path on the DVD. `GodInit` loads the pinned `Vocab.DD` at startup
and retains TempleOS's two scans, character bitmap, and cluster order.
`GodWordStr` picks an entry with `GodBits`. `GodWord` prints the word and
a space. F7 in `Adam/DolDoc/DocPutKey.UCPP` seeds the FIFO with
`KbdMsEvtTime` before inserting a word. The corresponding caller is
`DocPutKey` in `Adam/DolDoc/DocPutKey.HC`.

UnholyOS keeps the vocabulary in Adam's heap so it survives the task
that reloads it. The old strings stay valid after replacing the pointer
table, as in the reference. A failed second scan leaves the previous
vocabulary available.

In `Adam/God/HolySpirit.HC`, `GodInit` validates the flags before it
changes the mask. An invalid flag combination raises `'FUF'` and leaves
the vocabulary settings alone. A bad drive raises `'Drv'` after the new
mask and flags take effect. The previous word table and count remain
available until a new search succeeds.

`Adam/God/GodSong.UCPP` follows `InsNote`, `GodSongStr`, and `GodSong`
from `GodSong.HC`. The settings dialog uses the native metadata for
`CMakeSongSettings` and the original rhythm list. The generator keeps the
rhythm tables, octave changes, meter prefix, and progress counter.
F6 in `Adam/DolDoc/DocPutKey.UCPP` calls `GodSong`, which writes
both phrases twice in a DolDoc song entry.

The private `InsNote` function accepts a pointer to the 26-byte settings
record, an output buffer, a note value and a pointer to the write index.
HolyC can change the five simple, five normal and nine complex rhythm
entries that `GodSongStr` reads. The three arrays carry `GVF_ARRAY`.
Their dimensions, initial values and the seven `DUR_` definitions follow
Terry A. Davis's `Adam/God/GodSong.HC`.

[SongTables.HC](../Linux/Fixtures/SongTables.HC) switches the first normal
entry from one quarter note to two eighth notes. With a stream of zero
bits, the original generator writes sixteen G notes. The test restores
the entry and checks the score, note cursor, octave changes and rests.

`Adam/God/GodDoodle.UCPP` follows Terry A. Davis's `GodDoodle.HC`.
It keeps the separate drawing FIFO, the original order of bit reads
for shapes, palette colors, and the neighborhood filter's preference
for the lower color index on a tie. `GodDoodleSmooth` updates the histogram
as it moves across the snapshot, subtracting the departing column and
adding the arriving one. `GodDoodleSprite` returns a native
bitmap sprite, and `GodDoodle` inserts it into the current DolDoc.
Shift-F6 runs it with the document unlocked so the desktop can draw
the canvas. The drawing callback and exception handler use HolyC
stack adapters. Task settings are restored before the canvas is freed.

The drawing callback, smoothing pass and three bit helpers are also
callable from HolyC. The smoothing pass clamps a radius larger than
both dimensions once the window covers the entire bitmap. Negative
radii leave the histogram empty and select black. The three-pixel
case in `SongTables.HC` checks the tie at each edge, the center pixel
and restoration of the drawing color.

`Adam/God/GodBible.UCPP` follows Terry A. Davis's `GodBible.HC`. It
registers the book names, one-based line offsets, and final passage line.
`BibleLine2Verse` keeps the forward scan on empty lines and the backward
scan on continuation lines. `BookLines` and `BibleVerse` copy text and
line breaks into a DolDoc. `BibleDoc` builds book and chapter trees,
and Ctrl-Alt-B opens them through the in-memory DolDoc editor.
Shift-F7 seeds the FIFO from the input timestamp and calls
`GodBiblePassage` in `HolySpirit.UCPP`. Heading lookup and line copying
share one decoded document. The separate `BibleLine2Verse` and `BookLines`
entry points still read the file when called. The standard DVD packages the
pinned `Misc/Bible.TXT` as `Misc/Bible.TXT.Z`.

In `Adam/God/GodBible.HC`, `BibleInit` reloads the definitions. The
file registers `CtrlAltB` separately at line 348. `MakeGod.UCPP` calls
`MakeGodBible` once to do both jobs. A later HolyC call to `BibleInit`
leaves the user's Ctrl-Alt-B binding in place. `BibleInit` returns
`U0`. `MakeGodBible` catches a startup failure. Separate calls to
`DefineLstLoad` in `BibleInitHC` give the two lists distinct return
addresses. `ST_BIBLE_LINES` uses `DefinePrint` like the document values.
`Linux/Fixtures/DefineLinks.HC` checks the links and all 22 heap events
during a reload, plus 134 events from `LoadDocDefines`.

The HolyC bindings keep `BibleInit`, `CtrlAltB`, `TimeStampCB`,
`KbdMsTimeCB`, `PopUpTimerOk` and `GodPick` private. The source links
for all 18 functions in `GodBible.HC` and `HolySpirit.HC` point to their
original definitions. `Linux/Fixtures/TimerCallbacks.HC` checks the clock
and input timestamps, reloads the book lists with a temporary shortcut
installed, restores the shortcut and opens both timer dialogs.

## Speaker sound effects

`Noise` and `Sweep` use the task creation routines in
`Adam/Snd/SndEffects.UCPP`, following the matching routines in `SndEffects.HC`
and `ASnd.HC`. Both start a child
task named `Noise`, keep their input in the packed 14-byte
`CSoundEffectFrame`, and install the reference task-end callback
after adding the frame. Playback makes the reference `Sleep(t)`
call after clipping its interval against the seconds-based deadline.
`SndEffects.asm` interpolates the sweep's note on the x87 stack, then
truncates it to an integer.

`CMusicGlbls.mute` keeps HolyC's one-byte `Bool` field. The
C++ representation uses a byte so overlapping effects can increment
and decrement the stored count. The task-end callback stops the
speaker after freeing the frame, including when a started task is
killed. As in `Adam/ASnd.HC`, the parent allocates the frame on its
own heap and increments the counter before calling `Spawn`. A throw
from `Spawn` leaves both changes in place.

`SoundTaskFrames.HC` checks which task allocates and frees the frame.
It reads the call stacks during `FramePtrAdd` and the two `Snd` calls
that start and stop a recorded effect. The final event sees the mute
count after the decrement. Run `make test-sound-effects` for the
effect probes or `make run-vmware-doc` to include the exit checks on
both systems.

## Task frame pointers

`FramePtr`, `FramePtrAdd`, `FramePtrSet`, `FramePtrDel`, and
`HashGenericAdd` in `Kernel/KHashB.UCPP` follow Terry A. Davis's
`Kernel/KHashB.HC`. A frame entry owns a copy of its name and lives in
the target task's hash table. A lookup follows the table chain.
`FramePtrSet` exchanges `user_data0` and returns its previous value.
`FramePtrDel` returns the found value and attempts removal only in the
requested task's table, so deleting an inherited entry leaves it
available from the parent.

The HolyC entries in `Kernel/KUtils.asm` keep the calls in
`Kernel/KHashB.HC` on the guest stack. `FramePtrAdd` pushes the six
arguments to `HashGenericAdd` directly. `FramePtrDel` saves the first
table and the value across `HashRemDel`. Both calls appear in heap logs.
`HashTablePurge` passes the older entry to `HashRemDel`, which only
removes the matching instance. `HashPublic` uses `HashSrcFileSet` to
replace the source link and help index. The formatting call leaves its
arguments on the caller's stack, so the adapter restores the stack after
`MStrPrint` and saves the registers that a heap hook can change.

For a function or class, `HashDel` calls the compiler's
`ClassMemberLstDel` entry in `Compiler/LexLib.HC`. The native bodies in
`LexLib.UCPP` release each member's dimensions, default string, function
type and metadata before freeing the member. A function pointer can
refer to a record partway through its allocation. Both member and global
cleanup subtract `ptr_stars_cnt` before calling `HashDel` again.

## Linked lists and queues

`Kernel/KDataTypes.UCPP` follows the order of Terry A. Davis's
`Kernel/KDataTypes.HC` list and queue routines. `LinkedLstCopy` copies the
entire allocated payload of each node with `MAllocIdent` and replaces
its first pointer with the next copied node. `LinkedLstCnt` counts nodes
through that pointer. `QueCopy` copies the allocated head and each entry,
initializes the new head, and inserts entries in the original order.
`QueCnt` and `QueSize` exclude the sentinel head; both size routines
include the allocator overhead through `MSize2`.

The 26 list, queue, queue vector and FIFO functions have resolved
declarations in `Compiler/RuntimeDataTypes.inc` and use the help indexes
from `Kernel/KernelC.HH`. Their `MN:` links open the definitions in
`Kernel/KDataTypes.HC.Z`. Use `FF:` to open the corresponding
`Cpp` functions in `Kernel/KDataTypes.UCPP` or the HolyC entry points
in `Kernel/KUtils.asm`.

The native list implementation reads and writes link fields with
`MemCpy` so packed records do not require C++ pointer alignment.
The copy routines use the existing allocator's task or heap selection.
If allocation fails, they free the partially copied list or queue and
return null. The reference assumes allocation succeeds. The public
HolyC adapters follow the existing `KUtils.asm` convention with one
or two stack arguments and the original names exported by `KLoad.UCPP`.
`Compiler/RuntimeHeaders.UCPP` registers all eight list and queue functions
with the declarations and defaults in `Kernel/KernelC.HH`.
The matching guest test covers empty lists, allocated payloads, link
order, ownership and cleanup. See [Boot.md](Boot.md#linked-lists-and-queues).

## Drive, filename and directory services

`Kernel/BlkDev/DskDrv.UCPP` and `DskBlkDev.UCPP` hold the drive and device
slot lookup, signature checks, drive letter aliases, writable queries,
drive selection, remapping and identity reporting from the corresponding
reference files. `DskAddDev.UCPP` retains mounting and initialization.
The ATA mount keeps its identify record on Adam's heap for the model and
serial routines. ATAPI devices leave this record unset, as the reference
does. The drive color tables retain the reference names and contents and
are exposed as data exports. The compiler registers their array metadata,
the drive and device members, and the typed HolyC declarations.

`Kernel/BlkDev/DskATAId.UCPP` follows `DskATAId.HC::ATARep` and
`ATARepFind` for IDE and PCI discovery. The optional report list uses
the 56-byte `CATARep` layout, reverse discovery order, and one-based
device numbers. The report keeps locks already held by the caller.
For PCI IDE, `ATARep` keeps the 32-bit BARs if both mark I/O space.
Otherwise it reports the legacy channel. `BootDVDProbeAll` skips zero
command ports after masking the low three bits. The interactive `Mount`
command uses the report numbers. `ATAIDDrvs` prefers the boot device for its type
and the original installer DVD when booted from ATA. `MountIDEAuto`
mounts the preferred ATA and ATAPI devices first, then the remaining
legacy IDE candidates, and records the successful device count in
`blkdev.mount_ide_auto_cnt`. HolyC can call these routines directly.
The host bootstrap's `KCFG_MOUNT_IDE_AUTO` option runs before the explicit
DVD registration, following `DskAddDev.HC::BlkDevsInitAll`.
`BootDVDProbeAll` leaves the control port at zero, and kernel startup
saves the boot DVD's port and unit to the installer fields for `ATAIDDrvs`.
For a supplied DVD port, startup uses `Mount.HC::Mount2`'s allocation rule
and opens the configured boot letter after both mount steps.

`ATAMount` returns null for a letter outside A through Z, an invalid
unit or a non-IDE type. A mismatched letter group or a full device
table throws `BlkDev`. When every letter in the group is taken,
`BlkDevAdd` leaves the signed device in the table and throws `Drv`
after releasing the mount lock. EFI and AHCI boot paths still report
a failed mount to the caller. ATAPI registration sets the drive offset,
ISO9660 type and zero length. `BlkDevInit` chooses the transfer limits
when it opens the disc. [ATAMountSlots.HC](../Linux/Fixtures/ATAMountSlots.HC)
checks these fields before any I/O, including zero and high port values.

In Terry A. Davis's `Kernel/BlkDev/DskBlkDev.HC`, `BlkDevInit` looks up
the first drive before testing `BDF_INITIALIZED`. An unmapped letter
throws `Drv` even if the bit was set. An unknown device type returns false
once and leaves the bit set. The next call succeeds without I/O.
`DrvChk`, `Let2Drv`, `BlkDevChk`, `Let2BlkDev` and `DrvIsWritable` keep
their own HolyC frames on errors. The block adapters raise `Drv` or
`BlkDev` after releasing any locks they acquired.

For an IDE DVD, `ATAInit` sets the raw extent. `BlkDevInit` calls
`DskCacheInvalidate` only when the read cache is enabled. An explicit
invalidation reads the descriptors even on an uncached drive, unless
`BDF_READ_ONLY_OVERRIDE` is set. Raw reads can therefore reach block 64
before a RedSea mount moves the first readable block to 88.
`DskATA.UCPP` limits raw read-ahead to the inserted disc when the IDE
controller reports a larger extent. The guest keeps the controller's
`max_blk` and drive size. Early boot, EFI, AHCI and trays held by an
open image use the existing capacity and descriptor path.

[OpticalSetup.HC](../Linux/Fixtures/OpticalSetup.HC) checks all four
cache and override combinations, repeated initialization, lock release
and the callers in the unsupported filesystem diagnostic.
[OpticalBlocks.HC](../Linux/Fixtures/OpticalBlocks.HC) tries `BlkRead`
and explicit invalidation as the first operation on a fresh drive.
Each successful raw read checks the descriptor against a direct
`ATAPIReadBlks` call. Both transfers read 264 blocks at a 128-block
limit. The fixture also checks the caller sequence on seven lookup
errors and two failed block transfers.

`Kernel/KernelC.HH` declares nine ATA command, report and mount functions.
`Compiler/RuntimeDisk.inc` preserves their visibility and argument defaults.
Their DolDoc links open the corresponding lines in Terry A. Davis's
`DskATA.HC` and `DskATAId.HC`. The kernel exports `BootDVDProbe`,
`BootDVDProbeAll`, `ATARepEntry` and `ATARepExitAllApplications` by
address. It does the same for `BlkDevLockFwdingSet`, `SysGetI64` and
`GetBaseUnit` from `DskAddDev.HC`. HolyC can call them through typed
function pointers. A name link such as `MN:BootDVDProbe` follows the
exported address to its assembly adapter. A file search such as
`FF:::/Kernel/BlkDev/DskATAId.UCPP,BootDVDProbe` opens the C++ definition.

`ATARepEntry` clears the low three bits of the command port and the low
two bits of the control port. The report and its linked list keep the
remaining bits of both 64-bit arguments. The x86 I/O instructions and
the IDE channel lock use the low 16 bits. `Linux/Fixtures/ATAIdentifyProbe.HC`
checks the distinction with command port `0x101F7`, which selects the
primary channel and appears as `0x101F0` in the list.

`Kernel/BlkDev/DskStrA.UCPP` supplies extension handling, filename checks,
temporary names and the directory-entry lookup. As in Terry A. Davis's
`Kernel/BlkDev/DskStrA.HC`, `ExtDft` and `ExtChg` allocate the length of
the original name plus the length of the new extension plus two bytes.
`ExtDft` reserves that space even if the name already has an extension.
`ExtChg` copies the whole name first. A shorter replacement leaves the
rest of the original bytes after the new terminator.

[FileExtensionProbe.HC](../Linux/Fixtures/FileExtensionProbe.HC) checks
the strings, allocation sizes and retained bytes. It also exhausts the
task heap while calling the filename, GR, movie and audio routines.
The TempleOS V5.03 DVD and UnholyOS printed `File extension FFFF DONE`.

`DskStrB.UCPP` translates
`CFileNameTo`, `Name2DirClus` and `Name2ParentDirClus`; the filesystem's
bounded internal traversal shares that implementation. `DskDirA.UCPP`
provides extension-first sorting, cluster sorting, recursive flattening
and entry/tree disposal. The flattening return value is the final link
slot, which aliases the last entry because `next` is its first field.
As in TempleOS, a flattened files-only result can retain parent pointer
values belonging to freed directory entries. Callers must leave them
alone. `Kernel/BlkDev/DskFind.HC` defines `FilesFind2` without a
`KernelC.HH` declaration. The native kernel publishes the export alone,
so HolyC can take its address and `PrintErr` shows `FilesFind2` without an
ampersand. `DskDirB.UCPP` emits the directory-creation diagnostic before
dispatch.

The mount path checks drive letters, device types and partition geometry.
`DrvLock` and `BlkDevLock` track the owning task. A nested call by that
task leaves the outer lock in place. `DskChg` refreshes removable media
before selecting the root. See the [rewrite audit](RewriteAudit.md) for
the write protection and device teardown checks.

`DskStrB.UCPP` holds the drive and device locks from root-cluster selection
through the last path component, following `Name2DirClus` and
`Name2ParentDirClus` in `Kernel/BlkDev/DskStrB.HC`. The storage lifecycle
probe checks that a second task waits for either root lookup and that a
lookup preserves locks already held by its caller.

The HolyC entries in `DskFind.UCPP` follow the calls in Terry A. Davis's
`Kernel/BlkDev/DskFind.HC::FileFind`. A parent search visits each
directory through `Cd("..")` and repeats `Name2DirClus`. On RedSea,
`RedSeaFileFind` reads the size from the first sector and issues a second
`BlkRead` for the full directory, including that sector. On FAT32,
`FAT32FileFind` calls `ClusRead` for each cluster and carries unfinished
long names across the boundary. A matching entry retains all 32 bits
of the cluster number.

[DirectoryLookup.HC](../Linux/Fixtures/DirectoryLookup.HC) checks 44
calls per filesystem, including the return values, task switches,
lock ownership and saved stack frames on errors. It also checks
second-cluster searches and retries after a failed read. Run
`make test-storage-services` or the paired VMware document test.

[LookupFrames.HC](../Linux/Fixtures/LookupFrames.HC) records each allocation
and free during eighteen calls on each filesystem. It checks the rounded
size, the allocation that each free releases and the HolyC callers up to
the test function. The two RedSea reads keep separate buffers until the
second read returns. The FAT32 path passes through `ClusRead`,
`ClusBlkRead` and `ClusNumNext`. Each `try` in the disk routines makes
its own `CExcept` record. The assembly adapter in `Kernel/KernelA.inc`
calls `SysTry` and `SysUntry` from the public function so the heap logger
can identify it.

When heap logging is active, `ClusBlkRead`, `FBlkRead` and `FBlkWrite`
follow the per-cluster calls in `Kernel/BlkDev/DskClus.HC` and
`DskCFile.HC`. The eight-block test checks the callers, the position
and the bytes saved by the final flush. With logging off the reader
can still combine adjacent clusters on a RAM disk. The `Del` check
follows `DskCopy.HC` through `DirContextDel`, including the `Drv` and
`Cd` calls and the release of the original directory and mask.

`DskBlk.UCPP` copies aligned, disjoint RAM disk reads eight bytes at a
time. Overlapping or unaligned ranges use the forward byte copy from
`DskBlk.HC::BlkRead`. The fixture checks both paths against the same
sectors, including destinations one and eight bytes into the source.

[WriteFrames.HC](../Linux/Fixtures/WriteFrames.HC) follows ten calls to
`DskClus.HC::ClusAlloc` on two disposable RAM volumes. It checks the
selected sector, the owners of the drive and device, the break lock,
the caller of each heap operation and the bytes written to disk.
`FileSysRedSea.HC::RedSeaAllocClus` unlocks before leaving the try block.
Both FAT32 allocators unlock afterward. A 4,097-cluster RedSea allocation
crosses the bitmap boundary. The native range check reads ahead without
evicting the sector that `DrvFATBlkSet` still needs.

On FAT32, linking cluster 127 to 128 takes the reader back to sector
zero to write the link. `FileSysFAT.HC::FAT32AllocClus` flushes both
copies and writes the file system information sector.
`FAT32AllocContiguousClus` updates the copies separately and leaves that
sector alone. The fixture reads the two tables directly from the RAM disk.

The same fixture follows nine directory operations per filesystem.
It records the pointer passed to each `Free`, including the two null
arguments in a short `DskStrA.HC::FilesFindMatch` call. A text filter
recurses with `FILEMASK_TXT`. The two copies of that mask round up to
40 bytes on the 5.03 DVD and 72 here because the native source mask
also covers compressed and plain `.UCPP` and `.UHPP` files.

`FileSysRedSea.HC::RedSeaFilesDel` reads the first block to obtain
the directory size, reads the whole directory and frees the first
buffer. The FAT32 routines keep the current and preceding clusters.
On a single-cluster directory, the overlap checks and the writer use
the same buffer. A longer chain needs a separate validation pass so
a bad link or a shared tail cannot leave half a replacement on disk.
That pass reads the links without replacing the mounted FAT sector.
The guest then visits the clusters in order through `ClusRead` and
`ClusNumNext`. Deletion frees the current buffer first. Insertion
frees it last.

The kernel shares the argument setup in `KernelA.inc::HC_INVOKE_TABLE`.
The setup code removes its own return address before pushing the HolyC
arguments. The command still calls its target, `SysTry` and `SysUntry`
at its own instruction addresses. Heap callbacks can therefore use
`Caller` to distinguish the two filesystems and their nested calls.

`Kernel/BlkDev/DskDirContext.UCPP` follows Terry A. Davis's
`DskDirContext.HC`. `DirContextDel` checks the saved drive with `Drv2Let`,
selects the current mapping with `Drv` and visits the saved path with
`Cd`. If a directory disappeared, the task keeps the deepest surviving
parent and reports the missing component. A null saved path skips the
drive change. If restoration throws, the caller still owns the
context and can release it with `DirContextDel(dirc,FALSE)`. During
device initialization the task goes straight to the root of the saved drive.

`DirContextNew` reserves the original input length plus two bytes for
the writable mask, even when the caller requests an empty mask. Only
the first pattern supplies a directory. As in `DskDirB.HC`, `IsDir`
appends `/*` before splitting the patterns. For example,
`IsDir("B:/Missing.DD;!Other.DD")` checks the root of B even if
`Missing.DD` is absent. The [directory context test](../Linux/Fixtures/DirRestoreProbe.HC)
exercises these cases, stale drive records, disabled drives and the two
`Drv` exceptions in `make test-storage-lifecycle`.

In `Kernel/BlkDev/DskCFile.HC`, `FOpen` looks up the drive letter in the
absolute filename. The task can still hold an older drive record with
the same letter. Stream opens and whole-file disk reads use the
current mapping. Private image streams and early `FileReadBoot` calls walk
the absolute path directly and use `DirContextRemap` to restore the saved
directory on the new drive. Guest `FOpen` and `FileRead` use `DirContextDel`.
This also happens
when the file is missing. A resident hit in `DskFile.HC::FileRead`
returns before the drive lookup and leaves the task alone.
[MappedFileProbe](../Linux/Fixtures/MappedFileProbe.HC) checks these
cases on a RAM drive, including a block write and a missing drive letter.

On a FAT32 subdirectory the restore also matters when the drive mapping
stays the same. In Terry A. Davis's `Kernel/BlkDev/DskDirContext.HC`,
`DirContextDel` calls `Drv` and `Cd`. Looking up the saved directory can
change the selected FAT sector and the order of cached blocks.
Private stream creation and early reads repeat that lookup in `DirContextRemap`.
See the [FAT32 cache checks](FAT32StreamRuns.md).

`DskFile.UCPP` holds the drive and backing-device locks across directory
lookup and the byte read, as `RedSeaFileRead` and `FAT32FileRead` do in
`Kernel/BlkDev/FileSysRedSea.HC` and `Kernel/BlkDev/FileSysFAT.HC`.
The scope leaves the caller's interrupt state alone between I/O operations.
It releases its ownership before decompression and before the public
`FileRead` diagnostic from `Kernel/BlkDev/DskFile.HC`. A directory entry
with an unreadable extent still follows the filesystem's failure path.
The HolyC file-read entry raises `Compress` for a complete archive header
with an unsupported compression type or an expanded size beyond mapped
memory, as in `Kernel/Compress.HC::ExpandBuf`. It frees the read buffer
and path allocations before raising and leaves the caller's output
arguments untouched. Native reads retain their null-returning failure
path and the decoder's bounds checks. The whole-file extent probe checks
both errors and compressed document save, reopen, replacement and deletion
on FAT32 and RAM RedSea.

For a nonempty FAT32 file whose first cluster is nonpositive or already
an end marker, `Kernel/BlkDev/FileSysFAT.HC::FAT32FileRead` skips the data
transfer. `DskFile.UCPP` clears the unread bytes so the result cannot
expose a previous allocation. Both native whole-file readers reject
sizes larger than the drive before allocating the buffer.

Terry A. Davis's `Kernel/BlkDev/DskFile.HC` calls `AMAllocIdent` for
resident files. Adam owns a copy of the whole heap allocation. The
`HTT_FILE` entry records the logical byte count in `user_data1`.
`FileRead` copies that many bytes on a cache hit and terminates the
result. `FileWrite` uses `CompressBuf` for a compressed name, so Adam
receives the finished archive. Replacing the payload preserves the
hash entry and its use count. New entries use the same `HashGenericAdd`
as other kernel callers.

With a valid directory context, an invalid leaf name prints the filename
error and returns zero. The cache update still runs. A failed directory
change or a write-protection exception skips it.

In `DskFile.HC::FileWrite`, the cache update follows the filesystem call.
Both `RedSeaFileWrite` and `FAT32FileWrite` delete the old name before
allocating space. When the allocation raises `Drv`, the old resident
bytes remain in Adam's table and a disk lookup misses. A successful
nonresident write removes the cached copy. The direct filesystem calls
leave the caller's directory alone. Through `FileWrite`, the exception
leaves the task in the destination directory.

A short last sector still passes through `BlkWrite`. The private file
entries in `KUtils.asm` and `DskClus.asm` save the readable byte length
and put the sector count in the HolyC frame. If the allocation covers
the final sector, the writer copies its padding. Otherwise it stages
only that sector and fills the unreadable bytes with zero. The drive
lock and exception frame span both transfers. `ISOCopyFrames.HC`
checks the buffers and counts on both filesystems for 1, 511, 512,
513 and 2,051 bytes, including two starting addresses for the last size.

The C++ callers that report HolyC exceptions use `FileWriteChecked`.
They release paths and temporary archives before raising. Private
image restoration keeps its own allocation and rollback path.

The resident lock covers Adam's table links and the copy of the payload.
Heap hooks can read another file or throw. `ReadResidentFile` drops the
lock to call `MAlloc`, then checks the name and size again before copying
the bytes. It reuses the hash and leaves the use count alone on that
second check. A change in size requires a fresh allocation.

`FileWrite` follows the lock boundaries of `FilesDel`, `ClusAlloc`, the
data transfer and `DirNew`. After the filesystem call returns, the writer
unlinks an existing entry before freeing its payload. During replacement
a reader can fall back to disk. The writer publishes the original entry
with its new payload and retires any intervening copy. Removing a drive
cancels pending publications for that letter. Direct HolyC edits to the
table still bypass the resident lock.

This split keeps guest calls out of the lock. The private entry next to
`HashGenericAddHC` prepares the record and its name before publication.
The private entry in `Kernel/KHashA.asm` rejoins `_HASH_REM_DEL` after
unlinking so the three frees see `HashDel`, `HashRemDel` and `FileWrite`.
The [VMware tests](VMware.md#resident-file-callbacks) cover both paths.

[WholeCalls.HC](../Linux/Fixtures/WholeCalls.HC) runs 31 cases on each
filesystem. It checks the exception, directory, lock owners and saved
return addresses against the live stack. `CopySingle` calls the stream
entries for matching attributes. A change in compression or contiguity
goes through `CopySingleZ`, `FileRead` and `FileWrite`. A throw in `Kernel/BlkDev/DskFile.HC` can
skip the final frees. [DrivePathExceptionProbe.HC](../Linux/Fixtures/DrivePathExceptionProbe.HC)
checks the heap change on nine invalid paths. Reading `?:/Missing`
leaves 168 bytes in the task heap. Writing it leaves 136. The read
retains five allocations, including both names passed to the hash
lookup. The write retains four. With debug headers the same allocations
account for 328 and 264 bytes.

The private cleanup record in `DskCFile.asm::FileCleanup` lives on the
native stack. It joins the task's exception queue while the owner is live.
`KExcept.UCPP::SysUntryCpp` unlinks it without sending a stack address to
`Free`. Only the original try blocks allocate exception records on the
guest heap. [CopyFailureProbe.HC](../Linux/Fixtures/CopyFailureProbe.HC)
removes the destination directory while copying an empty file and
write-protects a compressed destination. The probe measures 67,520
bytes left in the task heap in the first case and 728 in the second
on both systems with the original heap layout. Each case retains six
blocks. With `HEAP_DEBUG=1` each block has 32 extra header bytes, so
the expected totals are 67,712 and 920. The probe also checks the
exception, working directory, lock owners and a subsequent copy.
Both guests report `1FF`.

`FileFind` and `FileRead` report invalid RedSea and FAT32 names for the
exact and alternate candidates they try. Parent searches keep the
reference's candidate order. Each failed directory change or rejected
leaf reports its own diagnostic before the final missing-file message.

`DskFind.UCPP` passes the file and directory flags into one filesystem scan.
`RedSeaFileFind` and `FAT32FileFind` hold the drive lock for that scan, as
their TempleOS counterparts do. If a disk has two entries with the same
name, the scan returns the first one allowed by the flags.

The HolyC `FilesFind` entry reaches `FilesFind2` through the task's
directory context. As in Terry A. Davis's `Kernel/BlkDev/DskFind.HC`,
`FilesFind2` checks the drive before selecting the reader. In
`FileSysRedSea.HC::RedSeaFilesFind` and `FileSysFAT.HC::FAT32FilesFind`,
each scan calls `DrvLock` before resolving the path and `DrvUnlock` on
exit, even if the caller held the lock. `CDirScan` follows those calls,
unlocks before `Cd` and locks again after returning from the child.
If a read throws inside the child, the task stays there. The ISO
builder uses `FilesFindReadDir`. Disk repair uses `FilesFindForRepair`
to keep the locks held even while visiting subdirectories.

RedSea allocates each directory entry with `CAlloc` and copies the
64-byte on-disk record. FAT32 calls `MAlloc` before checking the short
name checksum, then copies the long name record or clears the entry.
A failed name conversion passes the entry to `DirEntryDel`.

The HolyC exports `RedSeaFilesFind` and `FAT32FilesFind` return the
unsorted list in reverse disk order. They attach the caller's parent
to the top level and preserve the tree even with `FUF_JUST_FILES`.
`FilesFind2` handles sorting and flattening. `FAT32FilesFind` also
returns the bytes scanned through its optional fourth argument. It
follows the selected FAT sector as each cluster is read. An early end
there hides a name that continues in the next cluster and shortens
the reported size.

[DirectoryWalk.HC](../Linux/Fixtures/DirectoryWalk.HC) checks 51 calls
on each filesystem, including list order, parent links, task switches,
exceptions and saved caller frames. Run `make test-storage-lifecycle`
or the paired VMware document test. The native reader also rejects a
damaged child that leads back to an open ancestor. It tracks the live
scans separately because a HolyC caller can supply an opaque parent.
[DirectoryCycles.HC](../Linux/Fixtures/DirectoryCycles.HC) checks this
guard on two RAM volumes and repeats each search after repairing the
directory.

## Cluster and directory-entry services

`Kernel/BlkDev/DskClus.UCPP` translates `ClusNumNext`, `Clus2Blk`,
`ClusBlkRead`, `ClusRead`, `ClusBlkWrite`, `ClusWrite` and `ClusAlloc`
in reference order. The APIs retain the reference's RedSea arithmetic,
FAT32 next-link traversal, cluster-to-block conversion, partial-block
counts and return conventions. `DskDirA.UCPP` dispatches `DirNew` to
the filesystem implementations. Native exports and HolyC declarations
include the public cluster calls, directory publication and private
filesystem allocation and free routines.

The direct HolyC entries for `FAT32AllocClus`, `FAT32AllocContiguousClus`
and `FAT32FreeClus` follow `Kernel/BlkDev/FileSysFAT.HC`. They hold the
drive and break locks across the operation. Ordinary allocations flush
both copies before publishing FSInfo. Contiguous allocation and release
visit each copy in turn. On a protected write the caller receives
`BlkDev` and can retry the pending sector with `DrvFATBlkClean`.
Only locks acquired by that operation are released. The rewrite still
checks the chain before freeing it and keeps the separate rollback
path for file and directory updates.

The FAT32 stream reader and writer check consecutive links one sector
at a time under the drive lock. Each walk discards its copy of the FAT
sector before releasing the lock. A fragmented link ends the transfer
and the final cluster stays in the `CFile` buffer, as in
`Kernel/BlkDev/DskCFile.HC`.

`DskCFile.UCPP` calls the guest drive lookup, deletion, cluster allocation
and directory writers from `FOpen` and `FClose`. If the directory write
throws, `FClose` leaves the handle open. The catches in
`FileSysRedSea.HC` and `FileSysFAT.HC` release the drive and break locks.
The directory buffers, directory context and any unfinished open remain
on the calling task's heap when the throw skips their frees.
`DskCopy.HC::Del` also skips `DirContextDel` on this path. The selected
directory stays current. Private mounted images retain their separate
cleanup for handles allocated on Adam's heap.

`StreamRecovery.HC` silences the exception log before comparing heap
usage. With the normal heap, the failed entry update retained 640 bytes
on RedSea and 1,168 or 3,136 bytes on FAT32 with one or two sectors per
cluster. A failed data flush retained no extra bytes. The test uses
`MSize2` to include the active heap header and allocation sizes.

[OpenCalls.HC](../Linux/Fixtures/OpenCalls.HC) runs 24 cases
on each filesystem. It checks the 42 exception tags and caller chains,
walks the saved frame pointers and reads the 16 rejected sectors from
the arguments to `BlkWrite`. It retries the failed closes after restoring
the drive flags and filename.

`FileSysFAT.UCPP` checks sibling chain tails during the directory search.
It reuses the parent chain length while holding the drive lock. Replacing
and freeing a different chain requires a second scan to check its tail.
`DrvFATInspect` reads these links without displacing the sector selected
by the directory lookup. If the drive uses the read cache, it consults
`RCache` for FAT1 after checking the selected sector. A miss reads the
device without populating the cache. This keeps the lookup consistent
with `DskBlk.HC::BlkRead` while leaving the cache order alone.
`OpenSectors` in the same fixture allocates files
across three FAT sectors. On both guests the root directory keeps sector
zero selected through creation, replacement, update, close and readback.

`OpenModes` uses the gaps left by those replacements. In
`Kernel/BlkDev/DskCFile.HC::FOpen`, the count of `c` characters comes
before `FileNameAbs`. The tests for `w` and `+` come after the cluster
buffer allocation. A heap callback changes the mode between those reads.
The callback also checks when the handle acquires its flags and full name.
On close the fields still contain the original pointers when the allocator
receives the handle. The test compares the addresses without reading the
released storage.

With 256 copies of `c`, TempleOS sets `FF_CONTIGUOUS` on the handle.
`ClusAlloc` reads the low byte of the count, which is zero. On this disk
the ordinary allocator returns cluster 303. With 257 copies it takes the
contiguous path and returns 135. The extra directory check in the rewrite
uses `DrvFATInspect` so it leaves the sector selected by `Del` alone.
That lets the contiguous search issue the same two reads through
`DrvFATBlkSet` when it starts over at the root.

`ClusNumNext`, `ClusBlkRead`, and `ClusBlkWrite` hold the drive lock
across the whole chain walk, as in `Kernel/BlkDev/DskClus.HC`.
The try frames in `Kernel/BlkDev/DskClus.asm` release only locks
acquired during that request. [StreamCalls.HC](../Linux/Fixtures/StreamCalls.HC)
checks 20 failures on each of RedSea and FAT32. It compares the saved
callers, exception tags, task switches, lock owners and file state.
The RedSea guest probes check failed reads and writes with newly acquired
or caller-owned locks. `ClusBlkWrite` and `ClusWrite` propagate the
`BlkDev` write-protection exception from `DskBlk.HC`, including its
precedence over a block-range error. `ClusterProtectProbe.HC` also
checks zero-block writes, the read-only override, and unchanged data
after a rejected write. `Fat32ClusterProtectProbe.HC` checks the same
exception tags and lock ownership on a fragmented FAT32 chain, checks
the invalid-chain exception, and verifies that a partial write across
the cluster boundary preserves the untouched block. It also retries
protected allocations, frees a chain twice, and checks both FAT copies
and caller-owned drive and break locks after each failure. The probe restores
the original bytes and the host verifies the snapshot backing image
remains unchanged.

The RedSea RAM implementation copies the supplied 64-byte disk record,
sets the contiguous attribute, preserves or releases the prior extent
according to `free_old_chain`, and updates the parent entry or boot root
when a directory grows. FAT32 publishes the supplied cluster chain and
metadata and reclaims the old chain when requested. Both `DirNew`
implementations return false even after successful publication, as in
the reference.

Terry A. Davis's `FileSysFAT.HC::FAT32DirNew` can encounter deleted
slots before finding the name it will replace. The directory scan
records the first run of one, two and three slots within a sector.
If a run fits, the writer moves the name there and marks the old
records deleted. Otherwise `DirNew` updates just the short record.
The guest writes a new entry before its end marker, even when both
fit in the same sector. When the directory has to grow, it writes the
last sector before it calls `ClusAlloc`. At a cluster boundary
`FileSysFAT.HC::FAT32DirNew` calls `ClusAlloc` even when the directory
already has a preallocated successor. The new link replaces the old
one and leaves the unused tail allocated. The directory test checks
both link changes on a temporary RAM disk. The private image builder
keeps its rollback path and uses the existing chain.

The last six cases per drive in `WholeCalls.HC` fill a one-sector
directory and exhaust the disk. In `FAT32DirNew`, a two-slot name
occupies the last two slots before the request for a new end marker
throws `Drv`. A three-slot name leaves two deleted slots instead.
`RedSeaDirNew` releases the old directory extent before it asks for
two consecutive sectors. On failure the bit for the old extent stays
clear. Both guests skip the resident cache update on that exception.

`FileSysFAT.HC::FAT32FileWrite` and `DskCFile.HC::FOpen` in `w` mode
delete the old name and free its chain before allocating a replacement.
UnholyOS checks the old chain against the parent and root first. The
allocator can then reuse the same clusters, and the directory writer
can use the old slots together with adjacent deleted slots. As in
TempleOS, a failed allocation at this point can leave the old file gone.

Preallocating with `FOpen` publishes the length without writing the
data sectors. An immediate read can return the previous contents.
Opening an existing file with `w+` keeps its chain and length. The
native image formatter uses a separate path in `FOpenImageWrite`. It
clears the new backing store and keeps the old chain until publication
so a failed format can restore the original file.

[Fat32ReplaceProbe.HC](../Linux/Fixtures/Fat32ReplaceProbe.HC) compares
directory bytes and both FAT copies after a move between nonadjacent
directory clusters. `FAT32 replacement FFFFFFF 1F DONE` also checks the
cluster number, block limits and contents before and after `wc`, `w+c`
and a seven-byte whole-file replacement. In a subdirectory the test
frees two nonadjacent clusters while leaving an intervening allocation
live. It then replaces a 150-cluster file with one sector and checks all
150 original links and the replacement in both FAT copies.

The native implementation rejects malformed geometry and invalid cluster
links, protects the root and overlapping or shared chains, and refuses
nonterminal append, freeing an overlapping extent, or replacing a
nonempty directory with a different chain. Same-chain metadata changes
preserve the chain. Allocation uses the per-drive FAT sector cache
and RedSea free-extent queue described below.
Low-level freeing still relies on caller ownership outside the checked
root, parent and directory entries. Rollback is best effort on hardware
write failures. RedSea and FAT32 support writes to RAM drives, writable
file-backed images and writable ATA partitions. The backing device and
each intermediate file must pass the same extent and ownership checks.

## Block cache and drive ownership

`Kernel/BlkDev/DskCache.UCPP` restores the 560-byte `CCacheBlk` record,
LRU queue, compact hash sentinels, initialization, insertion and
invalidation, and `RCache`. The cache key is the drive pointer and
absolute 512-byte block number. Cache hits do not promote entries;
`RCache` consumes cached prefixes and suffixes. The blank cache answer
in `Misc/DoDistro.HC` selects `Scale2Mem(0x80000,0x8000000)` bytes in
`Kernel/KCfg.HC::KCfgNew`. The native `SysGlblsInit` uses that request
for the call emitted by `Kernel/KMain.HC::SysGlblsInit`.

As in `Kernel/BlkDev/DskCache.HC`, a disabled cache bypasses
`SEMA_DSK_CACHE`. A busy cache makes the caller yield. The caller
checks the hash table after acquiring the semaphore in case another
task disabled the cache or failed to finish initialization. The native
`MemRep` holds the same semaphore while measuring the allocations.

Terry A. Davis's `DskCacheInit` allocates the controller first, builds
the LRU queue in the block array and then allocates the hash table.
If an allocation fails, HolyC catches `OutMem` with the semaphore still
held. The handler can inspect the completed allocations and release
the semaphore before calling `DskCacheInit` again. The heap callbacks see
the old pointers until each assignment, including all three calls to
`Free` when the cache was off. On a throw the rewrite clears any freed
pointers that still await replacement so a retry cannot free them twice.
Early native boot has no HolyC handler and frees a partial cache itself.

[`DiskCacheKeys.HC`](../Linux/Fixtures/DiskCacheKeys.HC) requests 1 GiB
in a 512 MiB VM, first with the cache off and again with a live cache.
It checks the handler state and rebuilds a small cache after each error.
It also checks that the cache accepts a null drive key and advances
from `I64_MAX` to `I64_MIN` on both insertion and lookup. These calls
use memory only. Drive I/O still checks the device bounds.

`Kernel/BlkDev/DskATA.HC::ATAPIReadBlks` can submit 264 blocks to a
30-block cache. After one full pass through the queue, each entry holds
a distinct block from that pass. All later lookups in the same run miss.
`DskCacheAdd` can skip whole turns at that point because each turn uses
the same slots in the same order. It always writes the last full turn
and any remainder. Input that overlaps cache storage takes the original
block-by-block path. [CacheFrames.HC](../Linux/Fixtures/CacheFrames.HC)
checks each slot, both queues and the stored bytes against single-block
insertion, including a run that crosses `I64_MAX`.

HolyC callers of `DskCacheHash`, `DskCacheFind`, `DskCacheQueRem` and
`DskCacheQueIns` manage the semaphore themselves. `DskCacheHash` returns
the address of the bucket sentinel as an `I64`. Only its two hash links
have storage. `Linux/Fixtures/DiskCacheWait.HC` checks collisions,
removal and reinsertion in both queues, the disabled path, and task
switches while waiting for the cache and compiler error location.

`DskCacheInit` places unused blocks at the front of the LRU. Every
insertion goes to the back. During drive replacement the reverse walk
can therefore stop at the last untouched block until that block leaves
the queue. Removing a device discards its drives in one walk. The
HolyC entry `DskCacheInvalidate2` still visits the whole queue, including
manually filled records and null drive keys. `DiskCacheKeys.HC` checks
the order before and after filling the cache and invalidating a null key.

`Kernel/BlkDev/DskAddDev.UCPP::BlkDevsInitAll` mounts drive B before the
explicit boot device, following the device list in `DskAddDev.HC`.
`Adam/ABlkDev/Mount.HC::Mount2` sets the RedSea offset to sector 88
and requests `Scale2Mem(2048,0x40000)` blocks for the DVD configuration.
`BlkDevAddCpp` and `BlkDevEnsureInitialized` share the RAM branch of
`Kernel/BlkDev/DskBlkDev.HC::BlkDevInit` in `BlkDevRAMInit`. When the
buffer is null, Adam allocates it and derives the last block from
`MSize`. A supplied buffer keeps its own last block. The driver tests
the two RedSea signatures at the drive offset. It opens an existing
volume or quick-formats the RAM disk if the signatures are absent.
A reset therefore replaces a FAT32 volume on a RAM device. This rule
does not apply to a physical disk. If the signatures match but the
geometry extends beyond the buffer, the native check refuses the
volume and leaves its bytes intact.

A HolyC caller can map a drive that has no slot in `blkdev.drvs`.
`BlkDevInitGuestCpp` follows the first letter even on an initialized
device. For a private RAM disk it calls `RedSeaValidate`, then
`RedSeaInit` or `RedSeaFmt`, through the guest entries. The first
`BlkRead` or `BlkWrite` can take this path before the caller selects
the drive. `BlkWriteZero` retains its own frame across each write.
The drive lock and the temporary zero buffer unwind on a nested error.

[`DriveCommands.HC`](../Linux/Fixtures/DriveCommands.HC) checks
the boot sector, root entries, allocation map and lock ownership
through eight entry points. A buffer from `AMAlloc` can already hold
a valid volume. The drive takes its size from the boot record in that
case, even if the device has another sector available.

[`RamDiskReset.HC`](../Linux/Fixtures/RamDiskReset.HC) swaps buffers,
restores the first one, formats it as FAT32 and finally requests a new
allocation. It tests offsets 0 and 8 and checks both ends of the region
outside the quick format. [`RamDiskResetNative.HC`](../Linux/Fixtures/RamDiskResetNative.HC)
checks failed mounts, resident names, read-only buffers and retries.
[RamDiskReboot.HC](../Linux/Fixtures/RamDiskReboot.HC) checks the warm
restart described in `Doc/Tips.DD`. It reuses drive A for two buffers,
one with an eight-sector offset. The [VMware test](VMware.md#check-ram-disks-across-a-reboot)
checks that both volume IDs and the contents of `Warm.DD` survive a
guest `Reboot` when the buffers return at the same address.

The native byte-range write path also keeps other drive views of the
same device coherent. `DskCacheWriteThrough` checks the affected hash
buckets for small writes and leaves the LRU order intact. It walks the
queue backwards for large transfers, input that overlaps cached records
and failed writes. A failed write invalidates the affected entries.

`Kernel/Mem/BlkPool.asm` and `Kernel/Mem/MemPhysical.asm` adapt the
pool and device calls to C++. `BlkPoolsInit` takes the task
from FS when it attaches the first data pool. `Mem32DevInit` and
`Mem32DevIns` allocate range records from Adam's data heap. The
insertion test compares the two end addresses as in Terry A. Davis's
`Kernel/Mem/MemPhysical.HC`. The native boot path also distinguishes a
rejected firmware range from an allocation failure so it can stop on
the latter. The HolyC entry returns a Bool for insertion.

`Kernel/Mem/MemPhysical.asm` implements `BIOSTotalMem` and `Scale2Mem`
from `Kernel/Mem/MemPhysical.HC` directly. Both calling conventions use
the same zero-argument BIOS routine. It reads at most 48 E820 records
and takes the signed maximum of the two estimates. The System V entry
for `Scale2Mem` pushes its three arguments for the HolyC entry to pop.
This keeps the normal HolyC frame and skips the general C++ adapter.
Disk-cache and RAM-drive sizing use the allocated size of the data pool
or fall back to the code pool. The interpolation uses signed division
after the 64-bit product wraps.

The `Mem32DevAlloc` and `Mem32DevFree` entries share the boot device
range list. Free marks the range unused without coalescing it. If a
native metadata allocation fails, the allocator releases the device
semaphore and returns nil. `Mem64DevAlloc` updates the page entries
under the same semaphore. `Mem64DevFree` rewinds only the current
allocation and leaves the page entries in place. The public page-entry
lookup in `Kernel/Mem/PageTables.UCPP` uses the level selected by the
page size. Both boot paths build 2 MiB mappings. The pinned reference
leaves its 1 GiB capability selection disabled.

[DskDrv.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Kernel/BlkDev/DskDrv.HC)
and [DskBlkDev.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Kernel/BlkDev/DskBlkDev.HC)
let a task call the lock routines again without transferring ownership.
The public entries in `DskDrv.UCPP` and `DskBlkDev.UCPP` follow
`lock_fwding` on private devices as well as mounted drives. During
`DrvUnlock`, another task can acquire the controller while the caller
still holds the drive. The [ownership tests](ATA.md#drive-and-controller-ownership)
cover this interval and a waiter on a second CPU. Native I/O scopes
that mask interrupts restore the caller's flags on exit. `TaskEnd`
releases a dying task's locks without yielding on the scheduler stack.

`DskBlk.UCPP` routes filesystem reads of published drives through the
cache, including partial-sector reads. Temporary drive records stay
out of the cache. A guest `BlkWrite` or `BlkWriteZero` adds the changed
blocks when the read cache is enabled. With caching off, an older entry
can become visible again when the caller enables caching. This includes
entries for directories changed with `Del`. Native byte writes update
overlapping entries in enabled caches. A failed ATA write invalidates
affected blocks. RedSea mutations
use bounded device I/O and update or invalidate cached blocks.
After reset the first transfer that reaches the device invalidates
its cache. A hit in a mounted image can stop the read before that point.
Reinitialization covers RAM, ATA, ATAPI and supported file-backed devices.
[Disc changes](ATA.md#changing-an-optical-disc) include locked trays,
cache reloads, removal, invalid descriptors and reinsertion.

## Per-drive FAT and bitmap cache

`DskDrv.UCPP` also maintains the Adam-owned 512-byte `cur_fat_blk`
buffer for mounted FAT32 and RedSea drives. `DrvFATBlkAlloc`,
`DrvFATBlkClean` and `DrvFATBlkSet` use the reference sector indices
and selector defaults. A same-sector set does not reload the other
FAT copy; for two copies, selector 0 writes the first and leaves the
dirty bit set, selector 1 writes the second and clears it, and
selector 3 writes both. Single-copy flushes clear the dirty bit.

A failed read can leave the sector number set in `DskDrv.HC::DrvFATBlkSet`.
For a mounted drive, UnholyOS keeps that number visible but excludes the
failed read from cache hits. A retry reads the requested copy from the drive.
If a primary-only flush has left a mirror write
pending, a failed read preserves that sector and its dirty bit.
[FatReadRecoveryProbe.HC](../Linux/Fixtures/FatReadRecoveryProbe.HC)
removes and restores the backing of a scratch RAM disk to verify direct
selection, cluster-walk retries and a pending mirror write. Cluster walks check the resident
sector once and follow all consecutive links in it under the drive lock.
Caller-supplied drive records have no private cache state and keep the
original failed-read behavior.

In [DskDrv.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Kernel/BlkDev/DskDrv.HC#L89-L140),
`DrvFATBlkSet` checks the cluster and filesystem before comparing the
sector number. A hit needs no device. On a miss, the old sector stays
selected until `DrvFATBlkClean` finishes. The new number is visible if
the subsequent `BlkRead` throws. `DrvFATBlkAlloc` also publishes the new
buffer and clears the dirty flags before its read.

[DskDrv.UCPP](../Kernel/BlkDev/DskDrv.UCPP) and
[DskDrv.asm](../Kernel/BlkDev/DskDrv.asm) call the public block routines
on the HolyC stack for both mounted drives and a caller's own `CDrv`.
Each `BlkWrite` checks the drive size under its own lock. If the mirror
lies outside a shortened drive, the first copy can reach disk and the
sector stays dirty. A caller that already owns the drive keeps it.
The driver also checks that the sector lies inside the allocation table.

`BlkWrite` returns the HolyC result in RAX. RDX tells `DrvFATBlkClean`
whether the controller reported an error on the final wait for idle.
The guest sees the original result. A native reader can refresh the
sector without replaying the write.

[FatDriveCalls.HC](../Linux/Fixtures/FatDriveCalls.HC) checks the exception
tag, saved callers, sector number, dirty bits, locks and task switches
after 24 RedSea and 32 FAT32 failures. [FatPrivate.HC](../Linux/Fixtures/FatPrivate.HC)
checks 18 requests and eight results on a 32 KiB memory disk. Both run in
`make test-storage-services` and the [Workstation comparison](VMware.md#compare-storage-document-configuration-and-graphics-behavior).

Native allocation and free operations retain immediate persistence,
independent FAT mirror updates and best-effort rollback. Normal FAT
link reads and RedSea bitmap reads consume the persistent buffer.
In `FileSysRedSea.HC`, `RedSeaInit` sets `data_area` to the drive offset
plus the number of bitmap sectors. `DskDrv.HC::DrvFATBlkSet` numbers
bits from that point. The native mount check counts only those clusters.
[DriveInitProbe.HC](../Linux/Fixtures/DriveInitProbe.HC) mounts 8,194
sectors at offset 88 and reads bit 4,095 of the second bitmap sector.
The native loader still rejects a volume whose last cluster has no bit.

As in Terry A. Davis's `DskBlk.HC`, `BlkWrite` leaves the calling drive's
working sector alone, even while a dirty copy is pending. A later
`DrvFATBlkClean` can overwrite those disk bytes. `DrvFATBlkAlloc` reloads
the sector. Writes through a different mounted drive still check for
conflicting dirty data.
In Terry A. Davis's `Kernel/BlkDev/FileSysFAT.HC`, `FAT32AllocClus`
links each previous cluster when it finds the next free slot. The HolyC
entry does this in the selected sector, including any pending edits.
Changing sectors can flush those links before the chain is complete.
The last flush precedes the FSInfo update. This path needs no temporary
array of cluster numbers. `FAT32AllocContiguousClus` flushes after it
finds a run and before writing the two copies separately.
`FAT32FreeClus` flushes before it starts the walk.

On a write-protected disk, starting at cluster 126 and requesting three
clusters leaves 126 pointing to 127. The switch to the next sector
fails before the allocator can link 127 to 128.
[`Fat32AllocOrderProbe.HC`](../Linux/Fixtures/Fat32AllocOrderProbe.HC)
checks the pending sector, both disk copies, the exception, lock ownership
and FSInfo for that case, a new chain, a contiguous allocation and an
append. It also allocates 258 clusters around two occupied slots, appends
two more and checks four sectors of each copy before and after release.

`FAT32FreeClus` starts at the same cluster for each copy. It saves the
full 32-bit link before clearing the slot. Zero and values at or above
`0x0FFFFFF8` stop that walk. If both passes start in the selected sector,
`DrvFATBlkSet` keeps its current bytes even when the copy number changes.
[`Fat32FreeOrderProbe.HC`](../Linux/Fixtures/Fat32FreeOrderProbe.HC)
checks different middle links in the two copies, two links with high
bits set, and a mirror sector selected before release.

UnholyOS checks both chains before clearing any slots. The checks use a
detached drive record so they leave the caller's selected sector in place.
[`Fat32FreeGuardProbe.HC`](../Linux/Fixtures/Fat32FreeGuardProbe.HC)
checks that a cyclic mirror chain, a link to the root or a bad cluster
raises `Drv` with both copies unchanged. These checks extend the original
routine. The shared geometry and chain checks live in
[`FileSysFAT.UHPP`](../Kernel/BlkDev/FileSysFAT.UHPP).

`FatPendingProbe.HC` checks the two copies across sector boundaries and
checks the FSInfo hint after each allocation mode. Whole-file writers
still reject pending edits. A private copy selector preserves the public
`CDrv` layout. Native reads of another sector bypass pending guest
data, and clean native primary reads may reload FAT1. Explicit cache
allocation reuses the existing buffer if possible; failed flushes
retain pending data. These are deliberate differences from the
reference's less guarded behavior.

Mounting publishes a stable buffer only after successful geometry and
initial sector reads. Temporary drives are not retained in the cache.
Normal replacement refuses dirty state. `BlkDevUnlock` with reset set
preserves the selected sector and its dirty bit. RAM initialization
and formatting replace it. A guest `BlkWrite` leaves the FSInfo copy in `CDrv.fis`
unchanged until `FAT32Init` rereads the sector. Native byte writes update
overlapping bytes in that copy. After an overlapping write failure or device
reset, fragmented allocation refreshes the sector before using its
hint. Full media-change and error handling parity remains open.

`FileSysRedSea.UCPP` implements `RedSeaFreeFreeLst`, `RedSeaFreeLstBuild`,
`RedSeaAllocClus`, and `RedSeaFreeClus` with the circular `CFreeLst` records
anchored in `CDrv`. Allocation selects the smallest sufficient extent;
freeing merges the first adjacent extent in queue order. Successful native
bitmap writes maintain the queue and sector cache. A `BlkWrite` on the
same drive preserves its free list. Writes through another device and
device reinitialization invalidate the queue so the next allocation rebuilds it.
Direct releases also rebuild a missing queue before returning the extent.
As in `Kernel/BlkDev/FileSysRedSea.HC`, a free-list scan confined to the
selected bitmap sector sees pending edits without writing them. When the
scan will switch sectors, the rewrite flushes the edit before linking any
nodes because a native bitmap write can invalidate the queue. Direct allocation
and release flush edits under the drive lock and validate the root before
changing the requested bits.
These two operations keep unrelated cached blocks. When read caching is
enabled, a successful bitmap write adds the sector to the drive cache,
including when the only previous copy was in `CDrv.cur_fat_blk`.

The scan checks 64 bits at a time and stops at the partition end.
`RedSeaBitmapProbe.HC` checks the selected sector, dirty bit, queue order
and raw bytes on two RAM disks. Equal-size holes straddle word and sector
boundaries so the test also checks how the allocator breaks ties.
Mount-time allocation for an unpublished drive still scans the bitmap.
`RedSeaValidate` and `RedSeaFmt` expose validation and formatting through the
HolyC ABI. The native formatter rejects pending dirty allocation metadata.

## Drive and device lifecycle

In `Kernel/BlkDev/DskAddDev.HC`, `DrvEnable` returns the inverse of
the bit that `LBEqu` replaced. The native routine uses `LBtr` or `LBts`
on bit 15. Disabled drives retain their geometry, raw block access,
pending allocation writes, resident files and mounted images. A drive
can change state while a task holds its lock.

`Kernel/BlkDev/DskDrv.HC::DrvMap` installs the caller's record and
updates its letter. The record can live outside the original drive table.
`Let2Drv` checks its signature on lookup. All aliases share the
record's current letter. Changing a mapping leaves resident files in
Adam's hash table under their original absolute names.

`DrvMakeFreeSlot` and `DrvNextFreeLet` select physical records in
`blkdev.drvs`, even when the letter maps to a different drive.
`DrvDel`, `DrvBlkDevDel` and `BlkDevDel` release drive metadata and
clear resident files. The mappings in `let_to_drv` still point at the
cleared record. Its aliases resolve again when a mount gives the same
record a valid signature.
Read-only images keep the drive slot's block cache until a successful
mount. Other devices discard their cached blocks on deletion.

For a mounted device, the native kernel removes the drive records
and the device together under the table locks. It moves the free lists
and file pointers to private records before releasing those locks.
`DrvBlkDevDel` then calls `DrvDel` on each copy. This lets a heap hook
run without the table locks and keeps it from clearing a replacement
drive. A detached RedSea free list uses its own device lock.

As in `Kernel/BlkDev/DskBlkDev.HC`, `BlkDevDel` leaves a RAM disk's
buffer allocated. Replacing a RAM drive with `BlkDevAdd` and
`make_free` changes the drive record. The old device still owns a slot.
[DriveReplacement.HC](../Linux/Fixtures/DriveReplacement.HC) checks
both detach orders on one caller-owned buffer, three consecutive
mounts and a re-read through the surviving drive. Save `bd->RAM_dsk`
and `bd->max_blk` before detaching to remount the same volume. Free the
buffer after the last detach if you no longer need the disk. A failed
`BlkDevAdd` releases any buffer it allocated before publishing the drive.

HolyC callers can also supply private records. As in
`Kernel/BlkDev/FileSysRedSea.HC`, `RedSeaFreeFreeLst` clears
`next_free` and leaves the old value in `last_free`. That value can
point at freed storage. `DrvDel` releases the extents, FAT sector and
file system information before it clears the record. `BlkDevDel` calls
`DrvBlkDevDel` and `FClose` in order. If the final cluster write throws,
the caller still has the file, its buffer, the device ID and the name.
[DriveDelete.HC](../Linux/Fixtures/DriveDelete.HC) checks the memory
use, locks, yields and exception frames on a private RAM disk. It
then corrects each write error and checks that closing the same
file flushes the full sector and releases the allocations.

For mounted records the native path rejects locked or dirty drives and devices
with forwarding or backing-file dependents. This guard differs from
`DrvDel` in `Kernel/BlkDev/DskDrv.HC`. The native kernel does not track
all open `CFile` handles and current-directory references. Close files
and change drives before teardown. A live file-backed device prevents
deletion of its backing device.

`Drv2Let` checks the current drive when its argument is null.
`Let2Let` uses that entry for a zero letter. The drive report,
device ID queries, selection and cache commands keep their HolyC
callers in the exception stack. `DriveCommands.HC` walks the saved
frame pointers for 46 failures and checks the current drive, directory,
drive mapping and device ID strings after successful calls. On a RAM
disk it also checks that changing media or invalidating the block
cache leaves resident files in Adam's hash table.

On a fresh IDE drive, `DskChg` initializes the device. On a mounted
removable device it refreshes the cached state. It then calls `Drv`
to select the root. Selecting a fresh raw DVD through `Drv` reports
`File System Not Supported` twice, once inside `DskChg` and again
when the first `Drv` resumes. Both calls leave the raw drive selected.
On an initialized device, `DskCacheInvalidate` removes block entries only
with `BDF_READ_CACHE` set. Re-enabling the flag can expose a previous read.
Device reset still discards stale blocks during reinitialization.
`DskChg` releases the drive after refreshing removable media, changes the
current drive and then locks it again to clear the RedSea free list.
`CacheChangeProbe.HC` checks these transitions with a RAM disk. It also
checks lock ownership and context switches when the caller owns the
drive or just its controller. On a mounted DVD, `ISOInit` reads through
`BlkRead`. The visible volume grows one descriptor at a time.
`OpticalImageProbe.HC` checks blocks 64, 71, 75 and the RedSea boot block.
Reading the descriptor again restores `FSt_REDSEA` on a disabled drive.
The read-only override skips that read and leaves the drive disabled.
Physical media retries need separate testing.

## Optical disc images

`Kernel/BlkDev/DskCDDVDImage.UCPP` contains the image operations from Terry A.
Davis's `Kernel/BlkDev/DskCDDVD.HC`. The boot-time `ISOInit` stays resident in
`DskCDDVD.UCPP`. `DVDImageRead` starts at physical LBA 0 and rounds the logical
drive size to an optical sector. This preserves the reference's shorter
copy length on RedSea boot discs. It can copy a stock disc whose RedSea
extent exceeds the remaining space after the prefix, provided that the
rounded copy fits in the physical disc. `DVDImageWrite` uses two buffers and a
producer task. It checks the source controller, writes from LBA 0, and
closes the tracks and disc with the reference's CD and DVD packet sequences.
`Adam/ABlkDev/FileMgr.UCPP::FMBurnISO` calls this writer.

Both commands look up the drive before opening the image and check the
ATAPI device type after the open. The HolyC calls preserve the order in
`DskCDDVD.HC`. An unassigned drive raises `Drv`. A read from a RAM
drive can delete a previous output file before raising `BlkDev`. The
exception leaves the transfer buffer, file and names on the task heap.
The writer allocates its 56-byte descriptor before the drive lookup.
If the input is missing, it frees the descriptor and returns with both
names still allocated. `DVDHeapProbe.HC` also checks the extra free-list
record when the deleted file leaves a hole between two allocations.
For a null output argument, UnholyOS uses the default image name before
`ExtDft`. The original reader tests for null only after opening the file.

Each read attempt takes the controller lock through `ATAPIReadBlks2`.
FAT32 allocates the file as the copy progresses. For a nonempty RedSea
copy, UnholyOS reserves the contiguous extent before the first write.
The original `FOpen` call supplies no block count, which can leave
`FBlkWrite` with cluster zero. `DVDTransferErrors.HC` compares a
65-block request with a direct read of all 17 optical sectors, then
checks drive ownership and the contents of the FAT32 file. The VMware
comparison also checks both callers in the exception log.

The HolyC entry for `DskCDDVD.HC::DVDImageWriteTask` lives in
`Kernel/BlkDev/DskCDDVDImage.asm`. It accepts the original 56-byte
`CDualBuf` layout, opens the named file and yields while both buffers
are full. The record and the shared producer loop live in
[`DskCDDVDImage.UHPP`](../Kernel/BlkDev/DskCDDVDImage.UHPP).
Both producers limit a read to 128 blocks and the device limit. The
HolyC entry leaves bytes past the last requested block untouched and
advances the slot even when a read runs past EOF. With a missing file,
the original `DskCFile.HC::FBlkRead` loads the drive before its null
check. The VMware test stopped in the reader on that input. UnholyOS
checks for a null handle first and treats it as a failed read.
The reader chooses the size before waiting for a slot. A zero limit publishes
empty slots until the consumer changes the limit and releases enough
space for another read. The native packet writer keeps
its file handle and cancellation flags in `CDiscPackets`. It stops on a
failed read and clears the rest of the last optical sector before
publishing the buffer.

The stock terminal requires the `ISOInit` declaration from
`Kernel/KExts.HC` for a direct call. The drive tests supply it and the
private `CDualBuf` and `DVDImageWriteTask` declarations from
`Kernel/BlkDev/DskCDDVD.HC`. They exercise direct and indirect calls,
the seven field offsets and a spawned reader on a RAM drive.

The image writer uses bounded PIO waits and reports failed write or close
commands. The raw IDE entry `ATAPIWriteBlks` waits indefinitely and
`ATAPIClose` only waits for the busy bit to clear. The image writer checks
GET CONFIGURATION before writing when the drive supports it and rejects
media used by a mounted image. It uses 16-bit PIO words for the data phase.
The QEMU CD-ROM tests cover reading and read-only rejection. The host tests
check packet words, order, and early termination after an error. A
physical burn and read-back remain unverified.

## File-backed RedSea devices

`Adam/ABlkDev/Mount.UCPP` translates `MountFile` and `Unmount`, including
the default `.ISO.C` extension. `MountFile` keeps both temporary names
until `BlkDevAdd` returns, then frees the absolute path first.
[MountFrames.HC](../Linux/Fixtures/MountFrames.HC) checks those calls,
the read-only open, volume initialization, cache invalidation and the
seven releases under `Unmount` on a RAM-backed ISO.

As in `Kernel/BlkDev/DskBlkDev.HC`, `BlkDevInit` calls `FileFind` before
`FOpen`. The first lookup leaves its name on the calling task's heap.
The second name belongs to the stream. UnholyOS allocates that name,
the stream and its cluster buffer on Adam's heap so the mount survives
the exit of the task that opened it. The guest calls still go through
`CAlloc`, `FileFind`, `MStrPrint` and `StrNew`.

A directory lookup can yield. `BlkDevAdd` reserves the device first and
checks the file's extent again under the backing lock. It releases the
table locks before calling `RedSeaValidate` and `RedSeaInit`. Only the
mounting task can look up the new letter until initialization succeeds.
Early boot and writable image creation use native file and volume helpers.

`Kernel/BlkDev/DskAddDev.UCPP` initializes
read-only image devices on M–P and writable image devices on Q–S. Both
use the 88-sector RedSea offset and a fixed contiguous extent. The
writable path creates the backing file, formats its RedSea volume and
writes the ISO descriptor and El Torito prefix before publishing the device.
The backing stream, name and cluster buffer belong to Adam. Device locking
forwards to the backing device. `DskCFile.UCPP`, `DskBlk.UCPP` and
`FileSysRedSea.UCPP` share bounded device I/O for RAM and writable images.

The host build links Adam's `Mount2`, `Mount`, `Unmount`, `MountFile` and
`DskPrt` into `Compiler.BIN` alongside the file manager. This leaves room
for the storage routines below the relocated BIOS loader. `KCfg.BIN`
imports `Mount2` by its HolyC name. `MakeDoc` binds `MountFile` for the
terminal's right-click menu.

`Kernel/BlkDev/DskBlk.HC` calls `FBlkRead` or `FBlkWrite` on the
image's backing file. For a contiguous file those functions issue a
block request on the parent. `BlkImageTransfer` follows the same
sequence. A hit in the outer image's read cache advances the inner
stream position. It leaves the outer stream position and the outer
device's `last_time` alone. After a write the timestamps and cache
entries change in order from the physical device to the inner image.
`ImageTransfers.HC` checks that all three times are positive and that
HPET values follow this order. Without HPET the PIT can reload before
IRQ0 updates `cnts.timer` in either system. The check then allows one
reload and the latch correction in `Kernel/KMisc.HC::SysTimerRead`.

For HolyC block calls, `BlkDevTransferTarget` follows the registered
forwarding links to the controller. Once `DrvLockBoth` acquires the
controller and the drive, `BlkReadyRange` checks initialization, write
permission and the current drive's range, in that order. The wait for
a drive can change its state. A cache hit can avoid a shortened or
disabled parent entirely.

On a miss, `FImageTransferRange` checks the backing file and physical
extent. The mounted entries in `Kernel/KUtils.asm` call `Clus2Blk` and
the parent block routine with their HolyC arguments. The parent takes
its own lock before checking its visible range. A disabled filesystem
raises `Drv` in `Clus2Blk`. A short drive raises `Drv` in the block
routine. A read-only device raises `BlkDev` unless the caller has set
`BDF_READ_ONLY_OVERRIDE` on a writable medium. Each catch releases the
drive it acquired. The exception record keeps the intervening
`FBlkRead` or `FBlkWrite` calls from `Kernel/BlkDev/DskCFile.HC`.

In `Kernel/BlkDev/DskBlk.HC`, `BlkRead` copies from RAM while the
drive is locked. `BlkTransferHeld` follows that branch directly. A
standalone `BlkDevReadBytes` still takes the controller. Both reads and
writes use `BlkRAMRange` for the physical extent. An image has no
sibling slot under `BlkDevSameBacking`, so its own cache update
finishes that layer. RAM aliases and shared IDE units still use the
sibling scan. `RCache` in `Kernel/BlkDev/DskCache.HC` trims the leading
and trailing blocks at each layer. The
[VMware test](VMware.md#compare-storage-document-configuration-and-graphics-behavior)
checks all 24 three-sector cases.

`BlkCopy` uses `REP MOVSQ` for aligned, disjoint RAM and cache transfers
whose size is a multiple of eight. Overlapping or unaligned spans keep
the forward byte order of `MemCpy`. The forwarding test compares 1,089
combinations of source, destination and length against that byte loop.

`make test-disk-forwarding` links the guest routines into a host test.
It checks each possible depth, changes the flags and stream length
at each level, and tries valid and invalid controller links.
`make time-disk-forwarding` compares the separate checks with the
combined check on initialized images. It reports the median of 13
samples in nanoseconds per validation. File I/O, drive locking, cache
access and task switches run separately in the VMware comparison.

The device count bounds each mounted image walk. The public lock
routines can also receive a chain of private records. For those calls
`BlkDevLockFwding` checks the first device and follows the pointers
without consulting the mount table. A second pointer advances at half
speed to detect cycles. A loop raises `BlkDev` instead of spinning
forever. A successful lock gives the caller no extra I/O permissions.

In [`DskBlkDev.UCPP`](../Kernel/BlkDev/DskBlkDev.UCPP), `BlkDevInit`
can open an image before `BlkDevAdd` sets `lock_fwding`. A private
device takes its own lock. Each transfer checks the open file and
its physical extent on the registered parent. A write stream opened
with `"wc"` keeps `FF_NEEDS_WRITE` until close. The caller must have
allocated the whole file. A published device still requires a clean
stream and a forwarding link to its parent.

[`PrivateImages.HC`](../Linux/Fixtures/PrivateImages.HC) opens a short
image, a volume with a partial trailing sector, a missing file and
a writable image through eight commands. It checks the original
callers on failure and reopens each output to read the volume
descriptors, boot record, bitmap, root and changed sectors. It also
checks the default image name, an invalid drive, a bad signature and
the `File` exception from a FAT32 file without the contiguous attribute.
`CExcept` in `Kernel/KernelA.HH` omits RBX. The file adapter saves RBX
so a C++ caller keeps its device pointer when a catch accepts the error.

`DrvLockBoth` acquires the controller first and retains it while waiting
for a busy drive. When the current task owns both locks it returns
false after reading the two lock bits and owners. If the task still
owns the drive but released its controller, it reacquires the
controller and returns false. `DrvUnlock` gives up the controller and
yields before releasing the drive. A task that already gave up the
controller on a deeper call only yields for its own drive. Neither yield holds
`disk_lock_flags`.

`Kernel/KUtils.asm` checks the caller's lock bit and task pointer
on the HolyC stack. The four public entries can return false without
building a C++ frame. They call `DrvChk` or `BlkDevChk` through the
original HolyC call chain on an invalid argument. The assembly walk
hands chains longer than the device table to `BlkDevLockFwding`.
The native functions handle every ownership change and recheck it
under `disk_lock_flags`. See the [drive tests](ATA.md#drive-and-controller-ownership).

Checking a mounted image uses the drive geometry with the disable bit
masked out. A cache miss that reaches `Clus2Blk` on a disabled drive
raises `Drv`. A hit higher in the chain still returns the cached data.

The implementation accepts contiguous RedSea and FAT32 backing files on
RAM, ATA, and nested image devices. FAT32 requires the contiguous `.C`
attribute. Read-only optical backing uses ATAPI medium-removal prevention
until the last direct image dependency is detached. Native byte requests
use `BlkDevImageChain` to check every ancestor's extent, access mode and
forwarded lock before I/O. Nested writes pass authorization through the
immediate child at each hop. The driver rejects unrelated backing
mutations and teardown.
Multiple read-only mounts may coexist, while a writable child requires
exclusive access to its immediate backing device. Closing its owned stream
directly raises `File`. These restrictions are broader than the reference's
lifetime rules. Occupied-slot replacement remains restricted.

[`ImageMountErrors.HC`](../Linux/Fixtures/ImageMountErrors.HC) follows
`Adam/ABlkDev/Mount.HC::MountFile` into `DskBlkDev.HC::BlkDevInit`.
A missing image returns zero. A FAT32 file without the contiguous
attribute raises `File` inside `FOpen`. The mount catches it, prints the
filename hint and returns zero. On a bad signature the driver prints
`Not RedSea`. `DskCacheFind` still finds the rejected sector at block
88 of the M slot. The test shows a valid image failing there, then
clears the entry with `DskCacheInvalidate2` and mounts the same file.

A read after a successful mount can also leave a sector behind. With
the cache enabled, `RedSeaInit` can take the previous volume's 40-sector
size from block 88 when the new file holds only four volume sectors.
The backing stream still bounds physical reads. `DskCacheInvalidate`
then clears the slot, so the next read sees the four-sector header.
Disabling `BDF_READ_CACHE` skips both lookup and invalidation.

The backing stream rounds up to include a partial final sector.
The block device exposes only full sectors. If sector 88 lies past
the last full sector, `BlkRead` raises `Drv` before lock forwarding
starts. The catch can inspect the original drive, stream and flag
values, then call `Unmount`. The incomplete image cannot serve I/O.
The native exception report names the C++ routines and HolyC adapter
between the mount and its caller.

Writable mounting validates geometry before allocating and saves an existing
backing file before replacement. A failed staging operation attempts to
remove its new extent or restore the saved file; restoration requires enough
memory and working storage. Persistent hardware I/O errors have no guaranteed
transactional rollback.

`Adam/Opt/Boot/DskISORedSea.UCPP` calculates the tree's extent, mounts
the image, calls `CopyTree`, refreshes the descriptors if the root moved,
calls `RedSeaISO9660Stage1` and verifies the loader bytes before
calling `DrvDel` and `BlkDevDel` in that order. The mounted image
handle releases its names and buffer through the guest's `Free` entry.
A direct call to `RedSeaISO9660` opens
a separate output handle. The native writer preserves the mounted stream's
block position under the device lock. Creating a writable image writes
its descriptors. Reformatting the mounted volume leaves the prefix alone.
Call `RedSeaISO9660` to refresh the descriptors after moving the root.
Interrupted copies and forced replacement of optical media can still
leave partial images.

## Initial optimizer passes

`Compiler/CMisc.UCPP` implements `Echo` and `Trace` from `Compiler/CMisc.HC`
through the active compiler's option record. `Compiler/Lex.UCPP::LexGetChar`
sends printable input to the key device as Terry A. Davis's `LexGetChar` does, including
characters read from DolDoc source. `Trace` calls the instruction decoder on
the emitted JIT and AOT bodies from `PrsLib.UCPP::COCCompile` and on resolved
standalone JIT assembly from `AsmNative.UCPP`. The trace decoder stays within the
emitted allocation.
[TempleOS Debugging Overview](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Doc/DbgOverview.DD)

`Compiler/PrsLib.HC::COCHeaderPut` selects the previous pass for a
listing and the current pass for a header alone. The HolyC entry walks
the active `CCodeCtrl` queue and prints only instructions marked with
`ICF_PASS_TRACE`. `Compiler/CExcept.UCPP` formats their class, flags,
and operands using the pass that just ran.
[TraceRecordsProbe.HC](../Linux/Fixtures/TraceRecordsProbe.HC) captures
that output in a document. It also checks the prompt callback in
`CMisc.HC::CmdLinePmt`, warning counts, the `UndefExt` exception and
the map file bytes. The reference runs use `TestBoot --trace-records-reference`
and `TestBoot --trace-records-module-reference`.

`PassTrace` uses the mask and previous-mask return from `Compiler/CMisc.HC`.
Its default follows the public declaration in `Compiler/CompilerB.HH`.
`Compiler/PrsLib.UCPP` marks instructions when the parser creates them, so
turning tracing off inside `#exe` leaves the current region marked.
The statement parser calls `PrsLib.UCPP::COCCompileLinked`.
`COCHeaderPut` lists the marked instructions in the linked queue for
passes 0–6. In passes 7–9, `OptPass789A` disassembles each marked
instruction from its own byte buffer. Pass 10 reads the emitted code.
The indexed `COCCompile` overload handles separate expression trees.

When a class has no name or too many pointer stars, `ICClassPut`
prints one error and yields until another task stops it.
`ICPut`, `COCHeaderPut` and the optimizer carry the HolyC callers
through the C++ helpers so `PrintErr` can show all four names.
[ICClassTraceProbe.HC](../Linux/Fixtures/ICClassTraceProbe.HC) checks
both errors through 18 paths, including missing instructions with
tracing disabled.

Terry A. Davis's original
`Demo/TimeIns.HC` exercises the final pass trace around a floating multiply.
The guest test reads the generated function on both systems and checks the
empty and measured loops against the pinned reference bytes. The `FLD`
displacement varies between builds, so the test follows it to check the
actual `1.00001` operand. The demo's TSC samples also depend on VM scheduling.

`Compiler/OptLib.UCPP` implements the linked-list operations from
`Compiler/OptLib.HC`. HolyC calls use `CIntermediateCode` and its
24-byte queue header. The three backward walks differ at `IC_END_EXP`
and `IC_NOP2`. `OptSetNOP1` clears the instruction flags, while
`OptSetNOP2` keeps them and sets the stack delta. Both retain the
raw type of the first operand and result. `Kernel/KernelA.HH` declares
`U16 class CICType`. As in `PrsVar.HC`, `CInit.UCPP` sets its
`fwd_class` to `U16`. The class retains its two byte fields and
`OptClassFwd` follows the declared type for whole-word operations.

`OptFixupBinaryOp1` and `OptFixupUnaryOp` return 0, 1 or 2 through
their byte return slots. The comparison with floating zero at
`fb_here1` changes the classes but leaves `IC_IMM_F64` intact.
`CmpMinTypePointed` writes back the existing type when the proposed
type is smaller. [OptLibProbe.HC](../Linux/Fixtures/OptLibProbe.HC)
checks these details, register offsets and floating stack flags.

`OptBrZero` and `OptBrNotZero` share the list edits in `OptBr`.
They reuse the two NOP slots that `PrsExp.HC` puts after the operands
of `&&` and `||`. A negation reverses the branch. The bit-test forms
preserve the lock flag and consume the call terminator.
[OptBrProbe.HC](../Linux/Fixtures/OptBrProbe.HC) checks both directions
and the links and return values after the edits. The native compiler
still uses `OptBranch` on indexed nodes.

The HolyC entry in `Compiler/OptPass4.UCPP` reads the register offsets
from pass 3, removes unreachable instructions and folds addresses into
loads, stores and bit tests. `OptIC4` repeats until the current instruction
stops changing. It shares the immediate conversions and operand widths
in `OptFoldArg` with pass 5. A scaled index without a base uses
`REG_NONE` (32). RIP-relative operands use `REG_RIP` (16).
[OptAddrProbe.HC](../Linux/Fixtures/OptAddrProbe.HC) checks these forms,
return types and label counts. It also runs passes 3 through 6 on a
frame load followed by an integer multiply. The reference modes are
`--opt-addr-reference` and `--opt-addr-module-reference`.

The HolyC entries in `Compiler/OptPass5.UCPP` and `Compiler/OptPass6.UCPP`
operate on the same linked queue as `ICAdd`. Pass 5 pops the right operand
first. It folds `IC_MOV` and `IC_REG` into the consumer and leaves
`IC_NOP2` in the queue. The first operand's unsigned cast still goes
through the signed x87 load in `Compiler/BackFA.HC::ICFCvt`. An immediate
with every bit set therefore becomes `-1.0`.

Pass 6 removes the NOPs and expression boundaries. It can send a result
straight to an assignment destination or pass it to the next operation
in RAX or R8. `OptPass6Lag` tracks R9 across calls and updates the
function's register masks. As in `OptPass6.HC`, the final instruction
has no successor to trigger that step. The comparison under
`ICF_PUSH_RES` leaves the result mode unchanged.
[OptStackProbe.HC](../Linux/Fixtures/OptStackProbe.HC) exercises these
cases and the displacement limits in `OptIC6`. Run the reference with
`TestBoot --opt-stack-reference` and `TestBoot --opt-stack-module-reference`.

`Compiler/OptPass012.UCPP::OptPass012Cpp` implements the linked queue in
Terry A. Davis's `Compiler/OptPass012.HC`. Pass zero returns the last typed
instruction for `PrsExp.HC::PrsFunCall`. Passes one and two rebuild the
operand trees and class stack as they fold instructions. Eliminated nodes
stay in the queue as `IC_NOP1`. Signed quotient and remainder folds use
`OptSignedDivide` in `Compiler/OptPass012.asm` to preserve the processor's
overflow exception. Literal zero divisors leave the operation in place.

`OptTreeProbe.HC` hashes opcodes, values, flags and class fields across
24 operators with four operand pairs each for I64, U64 and F64. It omits
the second class of floating logical operators because the reference can
read an unset signedness flag there. The rewrite initializes the flag to
zero. For F64, `IC_NOT` stores the raw zero or one bit pattern. The
constant shift forms convert the count to F64 before using its low six
bits. `OptFlowProbe.HC` follows a frame load and multiplication from the
postfix queue through pass six. The reference driver accepts
`--opt-tree-reference`, `--opt-tree-module-reference`,
`--opt-flow-reference` and `--opt-flow-module-reference`.

The HolyC entry point `Compiler/PrsLib.UCPP::COCCompileCpp` accepts
the instruction queue in `CCmpCtrl.coc`. It runs both passes of
`OptPass012`, followed by passes 3 through 6, and resolves forwarded
switch labels. `Compiler/OptPass789A.UCPP::OptPass789ACpp` sizes the
code in passes 7 and 8. Pass 9 repeats until the byte count stabilizes.
A larger result on a repeat raises the reference optimization error.
Pass 10 writes code, string data, jump tables and floating constants
into one allocation. JIT addresses use the code heap. AOT addresses
start at the controller's current RIP.

The late passes retain final instructions and restore the three
`CICArg` records on instructions that need another layout, except when
the emitter sets `ICF_DONT_RESTORE`. An inline assembly block goes
directly into the output buffer before its fixups run. The block can
exceed the space for an ordinary instruction. The debug map records
the first address for each source line and one entry for the end of
the allocation, including the data.

In `OptPass789A.HC::IC_ENTER`, the local initialization test reads
`i` before the register loop assigns it. The C++ pass starts that
scratch value at one. The TempleOS probe emitted the fill on entry
with initialization enabled. A later entry in the same pass sees the
value left by the preceding instructions.

`OptCodeProbe.HC` runs 1,024 integer expressions through the linked
passes. Its hash includes the generated bytes and the return values.
It also calls functions with a stack argument and an argument assigned
to RSI. `OptEmitProbe.HC` checks jump shortening, line addresses,
constant pools, all three table widths, x87 conversions, local fills
and the interrupt epilogue with an error code.
`OptPatchProbe.HC` covers a 300-byte assembly block, imports, external
calls, heap references and 9,216 encodings. The port instructions are
compared as bytes. The guest never executes them in this test.
Use `--opt-code-reference`, `--opt-emit-reference` and
`--opt-patch-reference` or the matching `-module-reference` forms.

### Linked expression and declaration parsers

`Compiler/PrsExp.UCPP` follows Terry A. Davis's `Compiler/PrsExp.HC`.
The five public `LexExpression` routines use the linked parser, including
when the assembler requests an expression. They save the caller's code
queue and pass trace flag, compile the expression with `COCCompile` and
restore the caller's queue. A function pointer cast puts the pointer
companion in `CMT_HASH_ENTRY`. When releasing that record, `COCDel` in
`PrsLib.UCPP` finds the allocation base before calling `HashDel`.

`LexExpression`, `LexExpressionI64` and `LexExpressionF64` call the
generated code directly. As in `Compiler/PrsExp.HC`, a throw skips the
following `Free` and reaches the caller's handler with its original
frame and caller addresses. `Linux/Fixtures/LexThrowProbe.HC` compares
`except_rbp` and `except_callers[0]` in two successive handlers for
each evaluator. The probe identifies the allocation containing the
return address of its throwing function and checks that the evaluator
left it allocated. The probe then frees it and evaluates another
expression.

`PrsClass` and `PrsFunJoin` in `Compiler/PrsStmt.UCPP` use the linked
declaration routines from `Compiler/PrsVar.HC`. For fixed byte arrays
longer than the string, `PrsVarInit2` zeroes the excess bytes. The
reference copies the declared count even past the end of the token.
`AsmInit.UCPP` links Adam's kernel table to the assembler dictionary.
The lexer sees the same internal classes as `cmp.internal_types`.
For example, a declaration of `U8 *` selects the first pointer record
after the shared `U8`. The named `I64` union still forwards to `I64i`.

`PrsExprProbe.HC` hashes the linked instructions, precedence, flags,
data and results for 144 operator pairs. `PrsDeclProbe.HC` checks layout,
metadata, variadic arguments, defaults and local offsets.
`PrsInitProbe.HC` checks scalar conversions, arrays, records and AOT
string fixups. `PrsCallProbe.HC` executes calls and indexed field updates.
Run `make test-function-records-source` to check source and loaded modules.
The matching reference modes are `--prs-expr-reference`,
`--prs-decl-reference`, `--prs-init-reference` and `--prs-call-reference`,
with `-module-reference` in place of `-reference` for AOT.

### Linked statements and functions

The C++ and HolyC entry points in `Compiler/CMain.UCPP` share the
option and hash context setup from `Compiler/CMain.HC::ExePutS`.
`ExeIncludeRetained` also keeps the code blocks that Adam needs for
startup rollback. The private `BootIndexed` helper in `Linux/BootProbe.cpp`
calls the older parser directly for tests of allocation balance, partial
declarations and error recovery. A missing `catch` exercises both paths.
The linked parser raises `Compiler` and restores the enclosing command
queue. The indexed parser reports a failed statement without a JIT throw.

The catch and untry labels in `Compiler/CMain.asm` use the original
`ExePutS` frame. The catch accepts `Compiler` and `Break`. Other tags
reach the enclosing handler while the interrupted compiler is still
queued. The adapter saves RBX because the exception record restores
R12 through R15 and leaves RBX to the caller. `ExePutS2` calls `Lex`
and `ExeCmdLine` directly.

`Kernel/KTask.UCPP` uses `StrNew` and `Free` on the command frame for
the saved title. A title that fills the field without a terminator uses
a bounded copy. The input filter sends both individual keys and each
byte of a string through `Msg`, as in `Kernel/KeyDev.HC`. A heap hook
can follow those messages through `TaskMsg`, `PostMsg` and `Msg` back
to the filter.

Four source entries in `Linux/Fixtures/ProbeAOT.LST` carry the
`indexed` prefix. `RegisterAllocationNativeProbe.HC` checks the indexed
emitter's frame slots. `AddressFoldNativeProbe.HC` inspects the bytes of
its own functions and those from `AddressFoldProbe.HC`.
`StackTempLiveProbe.HC` counts R9 saves and spills. The list selects
the emitter before execution. A failure never triggers a retry with
another parser. The AOT projects still use the linked compiler.

`Compiler/PrsStmt.UCPP` follows Terry A. Davis's `Compiler/PrsStmt.HC`.
HolyC calls to `LexStmt2Bin` enter `CMain.UCPP`, which asks `PrsStmt`
for a queue of instructions. `PrsFun` saves that queue, adds the entry
and exit records around the body and calls `COCCompile`. A JIT function
gets an executable address. An AOT function gets an offset in the current
binary. The last partial word is zero padded to avoid reading beyond
the generated code in `PrsFun` and `LexStmt2Bin`.

`PrsGlblVarLst` and the static branch of `PrsVarLst` patch initialized
bytes across 64 KiB blocks in `AsmLib.UCPP`. For an inferred JIT array
length, `PrsGlblVarLst` uses the computed byte count for the optional
initial fill. The reference uses a local count that can be unset there.

Both parsers read through the closing brace before checking the table
size. A low bound from 1 through 16 extends the table down to zero.
Empty switches and ranges above 65,535 slots report a range error
before the duplicate check.

The linked parser follows `Compiler/PrsStmt.HC::PrsSwitch`. Each
`CSubSwitch` and each case value has its own 32-byte record. A
descending range expands from the smaller value to the larger one.
The parser pushes each record on the front of the list, allocates the
jump table in multiples of 512 bytes and frees the records as it
fills the table. An exception leaves pending records on the task heap.
A duplicate also leaves the unfinished table there. The separate
indexed parser keeps its compact range representation.

`PrsFor` saves the outer code queue and parses the step into a fresh
queue. It detaches the step with `COCPopNoFree`, restores the outer
queue and parses the body before `COCAppend` appends the step.
`StmtHeapFrames.HC` checks the two saved queues, the five case records
for a reversed range followed by an implicit case, the order of frees
and the resulting labels.

A failed `CmpBuf` call retains its instruction and label queues on
the task heap. `SwitchAbortProbe.HC` checks the task's heap counters and
active compiler after eight rejected buffers. The cases include nested
switches, missing delimiters and a duplicate following inline assembly
in the second function of a module.

`SwitchRangeProbe.HC` inspects a 15-slot table and a 65,535-slot table.
It samples heap use inside each switch before the parser allocates the
table. Both VMware guests used 8,096 and 3,153,056 bytes respectively.
The difference is 65,520 additional records at 48 bytes apiece with
heap headers. The expected mask is `FF`. Bit 8 tests the former compact
representation. The boot test also checks the diagnostic text and symbol lookup
after a duplicate, a padded range, an implicit case past `I64_MAX` and
a switch with only a default.

`PrsFlowProbe.HC` calls seven generated functions with 32 inputs each.
`PrsCasesProbe.HC` calls six with 64 inputs each, including reversed
ranges and nested sub-switches. `PrsGlblProbe.HC` checks global
storage, imports, exports and a string crossing a block boundary.
`PrsGuardProbe.HC` checks streams, static locals, early returns and
exception frames. `PrsBlockProbe.HC` inspects lock flags, comma
sequences and nested AOT output. `PrsInlineProbe.HC` updates a stack
local with assembly and checks the token after four rejected statements.
Use `make test-function-records-source` for both forms of each probe.
The reference modes use `--prs-<name>-reference` and
`--prs-<name>-module-reference` with `flow`, `cases`, `glbl`, `guard`,
`block` or `inline`.

### Indexed expression trees

The native statement parser in `PrsStmtNative.UCPP` uses `PrsExpNative.UCPP` to construct
typed, indexed trees. `PrsLib.UCPP::COCCompile`
runs the optimizer before sizing and emitting either JIT or AOT code.
The emitter handles `IC_ADD_CONST`, `IC_SUB_CONST`, `IC_SHL_CONST`, and
`IC_SHR_CONST` using the reference opcode identifiers.

`OptPass012.HC` tests an immediate's bits for `ToBool` before it applies
the pending integer conversion. Both `ToBool(-0.0)` and `ToBool(0.125)`
yield one. Loading 0.125 from an F64 variable first gives the integer
zero. An explicit `ToI64` also truncates a literal before the test.

`OptPass789A.HC` emits integer squares, absolute values, signs, min/max
comparisons and character conversion even when their inputs are literals.
`LiteralIntrinsicProbe.HC` checks carry and RDX across these calls. For
floating-point templates, `BackFB.UCPP` passes a binary64 value through
RAX at the ends of a chain. Consecutive operations can share ST0. The
single-operand NASM spelling `FMUL ST0` selects the `D8 C8` encoding
that TempleOS emits for `FMUL ST0,ST0` in `Compiler/Templates.HC`.

`BackFA.HC::ICFOp` can use a folded operand after a call has changed it.
For example, `IFLate` in `FloatStackProbe.HC` starts with 3, calls a
function that writes 11 and returns 4, then subtracts 4 from 11. With
two computed F64 operands, `OptPass6.HC` can assign the first result
to R9. A direct callee that writes R9 in assembly can change the result.
An indirect call spills the register, and a nested operation uses a
stack slot while R9 is occupied. The probe checks both call forms and
the R8 value left by a call multiplied by a memory operand.

Integer operations preserve the existing 64-bit intermediate semantics;
constant division faults remain executable. As in
`Compiler/OptPass012.HC::IC_DIV`, run-time division by a literal integer
power of two uses a right shift. Arithmetic right shifts round negative
signed values down. Signed constant folding and division by a variable
retain truncation toward zero. Division by one keeps the numerator.
The `IC_MOD` case masks run-time unsigned remainders by literal powers of
two. Signed remainders use division. The mask lives on the intermediate
operation so readers of the original divisor still see its original value.
Immediate multiplication by a power of two uses a left shift.
`Compiler/BackA.HC::ICShift` emits the implicit-count encoding for one-bit
shifts. `OptPass012.HC` adds the counts of adjacent constant shifts in the
same direction. The emitted instruction applies the processor's count mask
to the sum. The unary fixup uses the shifted value's type for literal
shifts and lowered divisions. A comparison keeps the unsigned flag it
acquired during the first pass. Fully constant expressions fold each
shift separately. For ordinary integer division, remainder, and variable
right shifts, `Compiler/BackA.HC::ICDiv`, `ICMod`, and `ICShift` use the
signedness of the wider raw operand class. The constant folder considers
whether either operand is unsigned.

For integer compound assignments, `Compiler/BackA.HC::ICDivEqu` keeps
an indirect destination in RBX while the CPU divides. The quotient
remains in RAX and the remainder in RDX. A discarded `%=` stores RDX
without copying it to RAX. `ICShiftEqu` uses RDX for a pointer and
shifts a register local in place. Only a variable count needs RCX.
The native back end selects the same immediate shifts for multiplication
and division assignments by powers of two. `DivideStoreProbe.HC` checks
the registers, stored values and expression results before and after
loading the compiled module.

For `*=`, `/=`, `%=`, `<<=` and `>>=`, `BackA.UCPP::ICUpdateOperands`
uses the displacement or scaled index that `OptPass4.HC::OptIC4` folds
into the destination. The processor reads that address after the right
operand. If a call changes the index or base register, the update reaches
the new element. A pointer increment on the left still executes first.
When the right operand is already available, `OptPass6.HC` puts that
pointer result in R8. `BackB.UCPP::EmitDirectIncDec` copies the pointer
before a postfix step or after a prefix step, leaving RAX available.

`ICUpdateResult` handles the next assignment when the optimizer forwards
a result. For example, `x=p[i]%=7` can leave the quotient in RAX while
both destinations receive the remainder. A folded LEA can also cause
a qword store after a byte update. `Linux/Fixtures/IndexedUpdateProbe.HC`
checks both stores in a padded array. It also checks bare pointers,
stack slots, high products, shifts, call order and the incoming RAX.
`make test-register-allocation` runs the probe at boot and in a terminal.
Run `build/Linux/TestBoot --indexed-update-reference qemu-system-x86_64
TempleOS.ISO` to check the same source and loaded module on the stock DVD.

Constant branches retain
evaluation order and comparison-chain links. As in
`Compiler/OptPass012.HC::IC_MUL`, the compiler evaluates literal binary64
products using its x87 control word. Products outside the supported
normal range and those that could raise an unmasked precision exception
remain executable. Binary64 literal addition, subtraction, and division
also use the compiler task's x87 control word, including the zero sign on
cancellation. The rounded folds use finite normal operands or zero and
masked overflow, underflow, and precision exceptions. Division by zero
remains executable. The remainder fold requires an exact result at single
precision.

For floating expressions with a binary64 value operand, the second pass
combines adjacent literals according to `IC_ADD`, `IC_SUB`, and `IC_MUL`
in `OptPass012.HC`. Removing a positive additive zero preserves the other
operand's bits. A zero minuend still subtracts. The pass deletes a
right-hand multiply by one and keeps the multiply when a pair of factors
combines to one. The emitter retains negative zero as a literal memory
operand. The backend probe checks tiny values, signed zero, signaling
NaNs, a call evaluated once, and explicit and implicit conversion. A
relational branch can consume the remaining right operand from ST0
after a removed identity, as `BackFB.HC::ICFCmpAndBranch` does.

When a literal identity leaves an integer operand, `OptPass012.UCPP`
retains the pending F64 promotion from `OptFixupBinaryOp1`. A direct
`ToI64` cancels it, and a following x87 operation can consume the integer
without a preceding binary64 store. In integer assignments and bitwise
updates, a forwarded register or memory operand is interpreted as F64
before truncation. A computed producer retains its promoted bits.
That includes loads through a function call, pointer increment,
or indexed address that needs a separate pointer or index load. Returns
and ordinary call arguments also keep the promoted bits. This follows
the operand and result conversion order in `OptPass4.HC`,
`OptPass5.HC`, and `OptPass789A.HC`. The same HolyC probe exercises JIT
and AOT output.

## Frame operand allocation

`PrsVar.UCPP` and `PrsStmtNative.UCPP` recognize `reg`, `noreg`, and named
register hints on local and parameter declarations. The parser retains the
hint in `CMemberLst.reg`. Static variables remain in memory.

The HolyC entry for `Compiler/OptPass3.HC` walks the linked instructions
and reads the operand classes from `CICTreeLinks`. It records which
operands came from the stack before folding frame addresses, arithmetic
and conditional branches. A reference from inline assembly counts as a
use of its goto label. A comparison with `ICF_PUSH_CMP` counts the
original label before forwarding.

For register allocation, each frame address adds to the member's
`lea_balance`. A load or store at its starting offset subtracts one.
A nonzero balance keeps the member in memory. `QSortNative` orders
the remaining candidates by score. As in `OptPass3.HC`, the narrow
register warning skips internal type names containing `Bool` in any
case. [OptRegsProbe.HC](../Linux/Fixtures/OptRegsProbe.HC) checks
the queue, label counts, register assignments and warning text.
The reference modes are `--opt-regs-reference` and
`--opt-regs-module-reference`.

Terry A. Davis's `Kernel/StrPrint.HC::PrintWarn` formats four return
addresses. Native calls between compiler routines bypass the HolyC
adapters, so their C++ return addresses can fall outside the HolyC
symbol table. `CCmpCaller` records the corresponding adapter addresses
as the parser and optimizer call each other. For warnings and errors,
`Compiler/CExcept.UCPP` puts up to four of these addresses in stack
order and continues through the HolyC caller's frame when available.
The normal `Caller` and `%,p` lookup still resolves each name.
This leaves the task and compiler control record layouts unchanged.

For example, the three register warnings in `OptPass3.HC` show
`OptPass3 COCCompile PrsFun PrsGlblVarLst` when compiling a function.
A direct call to `UnusedExternWarning` instead shows the function
and the three HolyC callers. The covered paths also include header
mismatches, unused locals, duplicate types, parentheses and return
warnings. For a guest call, `PrsExpressionChecked` in `PrsExp.asm`
keeps the HolyC frame across `SysTry`, `PrsExpression2` and `SysUntry`.
The native path passes the caller chain to `PrsExpressionBodyHC` as
a fourth argument. The public `PrsExpression` arguments stay the same.
For an invalid assignment to
a local record, `LexExcept` first reports `PrsExpression2 PrsExpression
PrsVarLst`. When the handler finds entries left on the parser stack,
the second error starts at `PrsExpression` and continues through
`PrsVarLst PrsStmt`.

When HeapLog is active, `CCmpHeap` calls the guest allocation and
release entries with the compiler frame. This lets `Caller` see which
parser or optimizer pass owns each intermediate instruction. With
logging off, the compiler calls the allocator directly.

In `Compiler/PrsExp.HC::PrsFunCall`, `COCPop` releases the saved outer
queue before `ICAdd` emits `IC_CALL_START`. The C++ parser keeps the
argument queues linked during parsing so an exception can unwind them.
On success it detaches them, restores the enclosing queue and calls
`COCAppend` for the arguments in reverse order. As in
`Compiler/PrsLib.HC::COCDel`, `QueDel` releases the remaining
instructions before the compiler releases strings and their records.

`MemberAdd` uses the same chain for a duplicate member as it does for
a duplicate type. An implicit `argc` or `argv` passes through
`PrsDotDotDot`. The last two names on a conflicting `argc` are therefore
`PrsDotDotDot PrsVarLst`. A duplicate local instead ends in
`PrsVarLst PrsStmt`. The first `Lex` in `CmpJoin` and `ExePutS` carries
its caller through token limits, `#assert` and `#exe`. Direct HolyC
calls keep their adapter frame. Native calls without a complete chain
can still print dots.

The indexed pass in `OptPass3.UCPP` gives explicit RSI, RDI, and R10 through R15 requests
priority, including parameters used only from inline assembly. It scores
direct accesses for automatic allocation to RSI, RDI, R10, R11, R14 and
R15 in that order. A member with one access can qualify, as in
`OptPass3.HC`. When more than six members qualify, R12 and R13 take
nonpointer members first. The selected registers appear in
the member records and `CHashFun.used_reg_mask`, and the dereference
nodes carry the register operands for the emitter.

`BackCNative.UCPP` keeps existing frame offsets and saves the assigned registers
in the prologue. `OptPass789A.HC::IC_ENTER` loads parameters from their
argument slots. Allocated locals retain the incoming register contents
until assigned. The emitter supports direct register loads, assignments, compound
assignments and prefix/postfix updates. `BackC.HC::ICAssign` copies
integer locals directly between their allocated registers and drops a
self-copy. A discarded integer assignment from a register local writes the
destination width directly through a folded address. This covers frame
slots and register-based operands with a displacement or scaled index.
Reading or writing RAX does not block address folding in `OptPass4.HC`.
The backend probe checks byte, word, doubleword and quadword stores and
verifies that the sequence leaves the accumulator intact.
`BackLib.HC::ICMov` stores discarded integer literals through folded
addresses. A quadword literal outside the signed 32-bit range passes
through RBX. It also writes integer immediates directly to the
destination register, keeping the full value for narrow locals.
Zero and small positive immediates use the reference XOR sequence and
its flags. A discarded assignment leaves RAX intact.

`BackA.HC::ICAddEct` combines integer results with ADD, AND, OR or XOR.
When the left result lives in R9 and the right result arrives in RAX,
the emitter uses R9 directly. For a discarded compound assignment to a
64-bit register local, `ICAddSubEctEqu` can then update that register
from RAX. Used results, locked updates and floating-point conversions
keep their own paths. The compiler checks the callee's clobber mask
before saving R9.

`OptPass4.HC::OptIC4` and `BackLib.HC::ICLea` distinguish a plain pointer
store from a folded displacement. For a register plus a small constant
the former can use RAX, while the latter uses RCX. When
`BackA.HC::ICAddSubEctImm` updates a narrow memory result directly,
it first copies the low bytes and then applies the immediate at that
width. Even adding `0x100000000` can leave an ADD of zero in the code.
`GetRAX` can observe the earlier expression's value.

`BackC.HC::ICAndEqu`, `ICOrEqu` and `ICXorEqu` can use BTR, BTS and BTC
for a discarded single-bit update. `BackB.HC::ICBitOps` selects a
32-bit operand for bits below 32. This clears the upper half of a
register. OR masks through 127 use ordinary OR and keep those bits.
`make test-register-arithmetic` checks these cases, register aliasing,
shifts, nested calls and narrow stores in source and loaded module code.
The `--register-arithmetic-reference` mode runs the same probe on TempleOS.

The HolyC ABI makes RSI, RDI and R10–R15 callee-saved, as documented in
`Doc/GuideLines.DD`. The compiler saves assigned local registers in
ascending order and restores them in reverse, following
`Compiler/OptPass789A.HC::IC_ENTER` and `IC_LEAVE`. The full register
survives even for a narrow local. Direct, indirect and imported calls
leave the caller's frame slots alone, so a slot written through
`GetRBP` remains independent of the corresponding register local.
`Adam/ADbg.HC::UpdateRegVarImg` reads the task registers separately when
displaying a frame. UnholyOS still aligns its frames for the native
adapters. The compiler emits the reference warning for automatically
allocated narrow internal integer types other than `Bool`.

The allocation is conservative. A promoted parameter is loaded at its
declared width at entry and retains the full register value on later
reads. Its ABI slot still occupies eight bytes. An ordinary `F64` stays
in memory. As in `OptPass3.HC`, an explicit `reg` makes an `F64` eligible
for allocation, and a named request such as `F64 reg R10 x` selects a
specific register. Its integer view shares the same register.
Aggregates, arrays, static storage, `noreg` members and unsupported named
registers stay in memory. An address passed directly to a function keeps the
addressed member in memory. The bit instructions also keep a direct
frame base in memory when the member spans at least eight bytes.
For example, `Compiler/OptPass3.HC` passes `&used_reg_mask` to `Bts`.
The bit index and other locals can still use registers.

`Compiler/OptPass4.HC` looks up an assigned register by frame offset.
A direct `U64` or `F64` view of an `I64` local uses the same register as
the original word. The view determines the operation. For example,
`Compiler/BackA.HC::ICAddSubEctEqu` compares `d3(U64)` as unsigned.
The floating-point increment and decrement paths use the templates in
`Compiler/BackFB.HC` and preserve the previous value for a postfix result.
When `Compiler/PrsVar.HC::PrsVarInit` passes `&r` to `MemCpy`, both `r`
and `r(F64)` use the same memory instead.

For a one-dimensional local array, `Compiler/PrsExp.HC::PrsUnaryModifier`
scales the index by the element size. The allocator identifies the array
by its dimension record and frame offset before `OptPass4.HC` combines
the base and index. The array stays in memory while the index can occupy
a register. This includes the byte view of `k` in `Compiler/Lex.HC::Lex`
and the partition entries in `Kernel/BlkDev/DskAddDev.HC::BlkDevAdd`.
`IndexFrameProbe.HC` checks the register assignments and the order of
index updates in JIT and loaded AOT code.

The check covers the declared extent of the array. HolyC still permits
unchecked indexing. Taking the address of a dynamically indexed element
or passing a partially indexed array can disable automatic allocation
for the whole function. A named register uses its own address check.
Pointer views with the same raw type share a register whether the compiler
or the programmer chose it. Each view keeps its own stride.
`Compiler/OptPass789A.HC` advances `ptr` by one, two or four bytes as
it writes jump tables. `FrameViewProbe.HC` checks mixed byte and word
stores alongside a local bit mask in JIT and loaded AOT code.
Register sharing also lets
the HolyC and assembly in `Adam/Gr/GrScrn.HC::GrUpdateTextBG` share `dst`
in RSI, `w1` in R12, and `c` in R13. `OPTf_NO_REG_VAR` disables automatic
allocation while preserving explicit assignments.

`Compiler/OptPass3.HC` can allocate registers in functions with inline
assembly. For example, the job queue functions in `Kernel/Job.HC` save
and restore flags and use PAUSE in their wait loops. In the C++ compiler,
`PrsAsmBlk` checks each block before passing it to the optimizer.
`OptAsmRegSafe` recognizes NOP, PAUSE, PUSHFD, POPFD, CLI, STI, CLC,
STC, CMC, RDTSC, CPUID and selected moves, shifts and arithmetic on
scratch registers. It accepts SETcc on AL through BH without REX and
on a byte in the current frame.
For fixed RBP offsets the compiler checks the full operand against the
local or argument area. MOVSX, MOVZX and MOVSXD use the source width.
Integer arithmetic, immediate stores, shifts and unary updates can
access a stack slot while HolyC keeps a separate register copy.
`AsmMathProbe.HC` checks these results in JIT and AOT code, including
products, division and exchanges. In `Compiler/OpCodes.DD` the single
register form of BSWAP has `/R` and lacks `+R`. As in `Compiler/Asm.HC`,
the encoder leaves the last opcode byte at `C8`. A 32-bit operand swaps
EAX and a 64-bit operand swaps RAX, even when the source names ECX or R10.

`AsmBitsProbe.HC` checks how the register copy and original argument
slot interact with CMOVcc, SETcc, LAHF, SAHF, TEST, bit scans and the
two-operand SHLD and SHRD forms that use CL. The immediate BT family
can address a fixed slot, as in `Adam/Gr/GrAsm.HC`. A register bit index
on memory can reach beyond that slot, so the compiler keeps the frame
in that case. For LOCK it recognizes BTC, BTR and BTS with immediate
indices and CMPXCHG and XADD on fixed memory operands.

These blocks can keep automatic register locals, folded operands and
the R9 temporary. A pending fixup or an unrecognized instruction
disables those choices for the function.
`AsmLocalProbe.HC` checks function results and source lines in both
compiler modes and inspects local register assignments after JIT compilation.

Try/catch, known context transfers and label addresses keep the memory
lowering. Variadic functions can allocate fixed parameters and `argc`
when the frame matches `PrsDotDotDot`. The allocator checks
that sub-switch calls target a group entry and that group entries and
returns balance. A catch return cannot close a group.
Reference stack layout and full clobber metadata remain open.
The verified paths use named registers and
typed frame accesses. Arbitrary aliases fabricated from external stack
addresses need separate verification.

## Address and right-operand lowering

`Compiler/BackLib.UCPP` and `BackLib.asm` export all 21 routines in
Terry A. Davis's `Compiler/BackLib.HC`. HolyC passes each `CICType` in
one stack slot. `ICModr1` returns the mode, REX, ModR/M and SIB bytes
packed in the low 32 bits. `ICModr2` appends the addressing tail,
accounting for the width of a following immediate on a RIP-relative
store. `ICU24` writes four bytes and advances by three. The native
writers reject a write outside the 131-byte `ic_body` before it can
overwrite the next record. The original checks the count later in
`OptPass789A.HC`.

`BackLibProbe.HC` checks byte stores, stack updates, register masks
and x87 constants. It hashes 53,248 addressing cases across integer
widths, registers, scales and displacement boundaries. `BackMovProbe.HC`
checks move folding, loads, stores and the absolute address added by
`ICLea`. It hashes the lengths and bytes of 4,336 moves and calls an
emitted function. Run both with `make test-function-records-source`.
The DVD comparisons use `TestBoot --back-lib-reference` and
`--back-mov-reference`, with `--back-lib-module-reference` and
`--back-mov-module-reference` for compiled modules.

The indexed compiler also uses the `ICMov` byte comparison for adjacent
64-bit register and displacement moves. `CCodeOut::MoveInstruction` keeps
the last encoding during sizing and output. Labels, subroutine and catch
entries, inline assembly and branch fixups end the pair. For example,
after `p[1]*=5`, `p[1]>>=3` can use RAX directly. The corresponding
`p[i]` sequence still reloads through the scaled index, as `ICMov`
requires for `MDF_SIB`.

`MovePairProbe.HC` checks results and instruction bytes in source and
compiled code. Run `make test-register-allocation` for the boot and
terminal paths or `TestBoot --move-update-reference` on the TempleOS DVD.

`Compiler/BackA.UCPP` exports the eleven integer emitters from Terry A.
Davis's `Compiler/BackA.HC`. The NASM entries in `BackA.asm` accept the
packed `CICType` and a separate register and displacement per operand.
`ICAddSubEctImm` negates subtraction literals before testing the immediate
width. The compound forms use `ICF_BY_VAL` to distinguish a destination
operand from a pointer to one. Division holds an indirect destination in
RBX while a shift holds it in RDX.

`BackMulProbe.HC` hashes the instruction lengths and bytes for 12,288
multiply, divide, remainder and shift cases. `BackAddProbe.HC` does the
same for 15,360 arithmetic and bitwise cases. Each also executes eight
generated functions. Run them with `make test-function-records-source`.
The reference driver takes `--back-mul-reference`, `--back-add-reference`
and the corresponding `-module-reference` options.

`OptPass4.UCPP` annotates scalar dereferences with an x86-64 base, optional
index, scale and signed displacement. It folds the indexed expression
tree without removing or duplicating evaluation of its dynamic operands.
`BackLib.UCPP` selects ModR/M, SIB, REX and displacement fields, including
the special RBP, R13, RSP and R12 cases. Typed loads sign- or zero-extend
narrow integers, and ordinary stores write the destination width. Floating
loads and stores retain the raw binary64 representation.

When an x87 expression reads an F64 lvalue from memory, `BackCNative.UCPP` emits
`FLD m64fp` from that address. A right operand at a fixed frame offset or
a fixed offset from a local pointer can go straight into the arithmetic
instruction. This follows the memory operands in `Compiler/BackFA.HC::ICFOp`
and keeps the left result on the x87 stack while reading the right operand.
For a right-hand chain of x87 operations and simple loads, the alternate
form in `ICFOp` keeps the right result in ST0 and takes the left value
directly from memory. The emitter uses the reverse forms for subtraction
and division. When the other operand is a built-in x87 constant, `ICFOp`
loads the constant first and uses the lvalue in the arithmetic
instruction. The reverse forms preserve subtraction and division order.
A right operand with a call, assignment, or runtime integer
conversion keeps the existing evaluation order and temporary storage.

`Compiler/BackFB.UCPP::ICFOpEqu` follows `Compiler/BackFB.HC::ICFOpEqu`
for `F64` compound arithmetic. It keeps the right expression on the x87
stack through the update and rounds the result at the store. The subtraction
and division instructions use the destination as the left operand. A simple
pointer is read after the right expression. When a computed pointer uses the
reference's indirect form, the store leaves the prior accumulator as the
expression result. The backend probe checks that case with a right-hand call
whose return bits are known.

`Compiler/OptPass4.HC::OptIC4` marks folded addresses with `ICF_BY_VAL`.
For a direct `F64` update, the C++ emitter uses the frame, indexed memory
or RIP-relative location in both the x87 arithmetic instruction and the
store. It reloads the rounded value only when the expression needs it.
Register operands use stack slots in right-to-left order. With two
registers the store replaces the older slot before the destination pop.
These forms preserve RAX when the statement discards the result.
For a bare pointer, `ICFOpEqu` reads the pointer into RCX and uses a
snapshot of the old value on the stack. The folded pointer can come
from a global, a frame slot or a field selected by a register and a
scaled index. `ICFPointerAssign` also delays that load until the right
operand has run. An address computed from a loaded pointer and a
displacement still needs saving across the call.

`FloatPointerOrderProbe.HC` checks both destinations when the call
redirects the pointer. It covers all four compound operations, conversion
from an integer, an indirect call and the accumulator left by a discarded
update. It also checks how `Compiler/PrsExp.HC` handles a prefix increment.
`++*p[1]` advances the pointer before reading the next value.
`++(*p[1])` increments the value at the original address.

When an F64 expression updates an integer through a pointer,
`Compiler/BackFB.HC::ICFOpEqu` converts the old integer to binary64.
It rounds the arithmetic result to binary64 before truncating to I64.
The indirect store writes the destination width and leaves the full
integer in RAX. For example, adding 2.5 through a U8 pointer to 254
stores zero and returns 256. For remainder, `Compiler/BackFA.HC::ICFModEqu`
uses the FPREM template with the dividend in RDX and divisor in RAX.

`MixedPointerProbe.HC` checks these cases in direct execution and in a
compiled module. Calls that redirect a folded pointer write to the new
destination. The frame and offset controls use addresses computed before
the call. The probe checks both locations and counts the calls.

`Compiler/BackLib.UCPP::ICBuiltInFloatConst` selects the same x87 constant
instructions as `Compiler/BackLib.HC`. `OPTf_NO_BUILTIN_CONST` keeps π and
the logarithm constants at binary64. Ordinary floating literals use
`FLD` and arithmetic with RIP-relative operands. `Compiler/PrsLib.UCPP`
collects unique literal bits after each function's emitted code and strings,
following `PrsLib.HC::COCFloatConstFind` and `CMT_FLOAT_CONSTS`. Both JIT and
AOT refer to the same per-function layout. The expression emitter follows
`CmpNoteFloatOp` and `ICFCvt` in `Compiler/BackFA.HC` for adjacent x87
arithmetic, sine, cosine and square root in the paths it lowers. It
uses `FISTTP` directly for an implicit integer result. An explicit `ToI64`
call rounds its argument to binary64 first, as `Compiler/BackB.HC::ICToI64`
observes after argument evaluation. An integer literal used with F64 is
converted at compile time by the rule in `Compiler/OptPass3.HC`. A runtime
integer conversion can break the x87 chain and round a preceding F64 result.
The backend probe checks both orders of multiplication and the distinction
between explicit and implicit truncation.

The disc includes Terry A. Davis's original `Apps/GrModels` files. The
QEMU test uses the original menus and default dimensions to generate
the ball and the human model. The TempleOS disc produced a 59-vertex,
128-triangle ball and a 112-vertex, 168-triangle human model. Both
serialized meshes are checked byte for byte via their reference hashes.

`BackCNative.UCPP` consumes these annotations for direct frame loads, stores,
compound assignments and increments. For a dynamic destination it captures
the address before evaluating the right operand, then reads the current
destination value for a compound update. Ordinary pointer increments use
the full pointee size rather than truncating the immediate to eight bits.
For a class pointer directly updated inside an arrow expression,
`PrsExpNative.UCPP` preserves the reference's one-byte stride: the reference's
`PrsUnaryModifier` changes the class on the update before its emission.
The prefix and postfix forms of both increment and decrement were checked
for packed three-byte and 136-byte classes. Standalone updates and direct
scalar and pointer-pointer dereferences retain their full stride.

`OptPass4.UCPP` also follows `Compiler/OptPass4.HC::OptPass4` when an
assignment to a foldable address supplies the right operand of another
assignment. The pinned compiler forwards that slot and applies any
remaining integer or floating-point result conversion there.
`BackCNative.UCPP` writes the inner assignment first, then applies the
conversion to the same slot, following `Compiler/OptPass789A.HC`.
This can read and overwrite eight bytes at a narrow memory destination.
The probe gives that destination eight bytes of backing storage and
checks all of them. It also covers promoted narrow registers, folded
fields and array elements, compound operations, direct globals and
statics, plain indirect stores, and floating-point arithmetic.

`OptPass5.UCPP` selects sign-extended immediates, promoted registers and
direct 64-bit memory operands for integer addition, subtraction,
multiplication, bitwise operations and comparisons. Memory operands
can use a frame or a register base and a scaled index. A promoted
narrow variable supplies its full register value. The right operand
reads memory after the left expression, including when a call changes
that memory. Integer division, remainder and variable shifts load the
selected operand into RCX, following `BackA.HC::ICDiv`, `ICMod` and
`ICShift`.

When only the left operand folds, `Compiler/OptPass5.HC::OptPass5`
removes its MOV or REG producer. The right expression runs before the
operator reads the left value. For example, if `f(p)` sets `p[1]` to
12 and returns 3, `p[1]-f(p)` yields 9 with a register base. The same
rule applies to register locals, frame slots and direct indexed loads.
`BackA.UCPP::ICDirectLeft` follows `BackA.HC::ICSub` by negating the
right result in RAX and adding the left qword. A comparison branch
uses the operand order in `BackB.HC::ICCmpAndBranch`. The native trace
identifies the folded operand as ARG1. A computed left value can still
need R9 across a call. `LeftOperandProbe.HC` checks both compiler modes
and `StackTempLiveProbe.HC` checks direct and indirect calls separately.
This selection excludes comparison chains, assembly that can touch
register locals, explicit processor state and addresses that need a
computed base or index.

Terry A. Davis's `Compiler/OptPass5.HC` removes a MOV even when the
operator needs a separate instruction to load its operand. The indexed
compiler records that operand in `folded_arg`. `OptPass6` leaves it out
of the R9 count and `BackA.UCPP::ICFoldedInt` reads it after evaluating
the other expression. This matters when a call changes a global read
through a cast or writes R9 in inline assembly. `FoldedCallProbe.HC`
checks the results and both register masks, including a nested call
where the caller really does have a live R9 temporary.

`Compiler/OptPass4.HC::OptIC4` uses displacement zero for a register
pointer. In `Kernel/KDate.HC::Struct2Date` this includes the first
byte of `CDateStruct`. A pointer stored in a frame slot needs its own
load and retains the earlier read. For a global left operand, the
emitter checks the symbol and displacement against the current JIT
allocation or AOT module before evaluating the right expression.
`CCodeOut::RipInstruction` patches the trailing disp32 or records
the module relocation. Unreachable symbols use the ordinary address
path. `PointerOperandProbe.HC` covers these operand forms in JIT and
loaded code.

`BackCNative.UCPP` uses promoted pointer and index registers directly in memory
operands, as in `Compiler/OptPass4.HC`. Its conditional branches follow
`Compiler/BackB.HC::ICCmpAndBranch` by comparing qword memory with a
register. The final link of a comparison chain can use this operand when
there is no later comparison to consume the right value. Narrow memory
values still extend before comparison. The common address selection also
serves argument pushes. `ICSwap` takes promoted pointer operands directly
and loads both values before either store, following `Compiler/BackC.HC`.

`make test-address-fold` checks the emitted forms and runs the same source
through the guest's JIT and AOT compilers. The stock DVD runs the shared
behavior probe. Full operand allocation, instruction scheduling and exact
machine-code parity remain incomplete.

The DVD includes Terry A. Davis's original `Demo/Lectures/NegDisp.HC`
and `Demo/Lectures/Optimization.HC` (pinned blobs
`a26b50427dc59ad66fea08e081c4629814a4e793` and
`33f7fa58d1fdb39b6669ca745e27fb7321a7463f`). `OptPass4.UCPP` and
`BackCNative.UCPP` emit `LEA` for a promoted pointer plus a signed displacement,
following `Compiler/OptPass4.HC::OptIC4`. `make test-compiler-lectures`
checks the `+128` and `-128` forms and the return values of all four
assembly loops in the optimization lecture.

Terry A. Davis's original `Demo/Lectures/FixedPointAdvanced.HC` also ships
on the DVD (pinned blob `a4ef676cd78fb4f29bf608085559258290f265ae`).
`Compiler/AsmNative.UCPP` evaluates parenthesized HolyC calls in immediate operands
and data definitions through `Compiler/PrsExpNative.UCPP`, following
`Compiler/Asm.HC::PrsAsmImm` and `PrsAsmDefine`. An expression outside the
call can still carry a relocation. Calls that require unresolved addresses
in their arguments need the reference's deferred expression evaluation.
`make test-uasm` covers nested calls, floating-point data, label arithmetic
and `DUP` in the guest's JIT and AOT compilers.
`make test-compiler-lectures` checks all four sums against the seeded stock
TempleOS run.

The DVD also carries Terry A. Davis's original
`Demo/Lectures/MiniCompiler.HC` (blob `179afe8698125e273f30e23f76ecc9d90aea9567`)
and `Demo/Lectures/AndNotMod.HC` (blob `59e2028401dd1c52a84f0da2b6549f95897860e7`).
`make test-mini-compiler` enters two expressions and checks the answers
and the disassembled arithmetic instructions before returning to the shell.
`make test-compiler-lectures` checks that both remainder timing reports appear.

The assembler shares the HolyC parser's precedence for shifts, arithmetic
and bitwise operators, and uses the compiler's integer folding for signed
division, remainder and right shifts. This follows
`Compiler/Asm.HC::PrsAsmImm` and `PrsAsmDefine`, which evaluate expressions
through the main compiler. `make test-uasm` checks immediate operands and
data definitions through the guest's JIT and AOT compilers.

An AOT assembly expression that takes the address of a HolyC `import` global
uses the ordinary pointer arithmetic and import emission in
`Compiler/PrsExpNative.UCPP` and `Compiler/BackCNative.UCPP`. Following
`Compiler/Asm.HC::PrsAsmImm` and `PrsAsmDefine`, the assembler evaluates the
temporary code with a zero address placeholder and retains its import sites.
`Compiler/OptPass789A.HC::IC_ADDR_IMPORT` records the site in the temporary
instruction, so the patch may start inside the resulting data. Inline assembly
uses its block-relative offset. A `DUP` repeats the value from one evaluation.
`make test-aot-typed-asm-import` checks top-level data, inline data and
instruction immediates. It loads the top-level cases with a separate provider
module.

Postfix casts on those addresses use the same parser as HolyC expressions,
following `Compiler/PrsExp.HC::PrsUnaryModifier`. The cast sets the pointer
class for subsequent arithmetic. The test checks that casting an imported
`I64i` address to `U8 *` scales an addition by one byte.

AOT assembly expressions can use the distance between labels in the same
module when computing a typed imported address. Following
`Compiler/AsmResolve.HC::AsmResolve` and `AOTGlblsResolve`, unresolved
distances are supplied to the compiled expression after the labels are
laid out. The compiler records the typed import at the original expression
site. `make test-aot-asm-label-distances` checks forward and backward
labels, a label in a later assembly block and late linking with a provider.
The assembler keeps known addresses as `IC_ABS_ADDR` operands and reads
forward addresses from their resolved slots, following `Compiler/PrsExp.HC`.
The address subtraction uses the register sequence in
`Compiler/BackA.HC::ICSub`. The test compares the patch records with the
distance on either side of the import, including a forward distance on
the left.

`make test-asm-label-sums` combines two label distances in one expression.
The JIT resolves those distances against the final image address. In AOT,
register and stack operand selection follow
`Compiler/BackA.HC::ICAddEct` and `ICSub` for these expressions so a
following import keeps its reference patch offset.

When the linear assembler representation runs out of label slots, the
compiler keeps the additive chain in the original expression order.
`Compiler/Asm.HC::AsmStoreNum` adds the image base for an odd count of
absolute label operands. `make test-asm-label-chains` checks that record
and its loaded value alongside typed imports and JIT expressions. The
inline case checks the final function-relative position of the relocated
address.

The typed import can also precede the individual labels in an ungrouped
chain. The ordinary expression parser applies the pointer's element size
at each arithmetic step while the assembler counts absolute operands for
the relocation.

Both JIT and AOT evaluate expressions such as `(L1+L3)*2` using label
offsets, then apply one base fixup if the count of absolute labels is odd.
`Compiler/Asm.HC::AsmStoreNum` records top-level sites newest first.
`Compiler/CMain.HC::CmpFixUpAOTAsm` reverses each inline assembly block's
sites as it joins them to the enclosing module. `make test-asm-label-products`
checks those orders and the values before and after loading.
An expression with one subtracted or negated label also adds the base once.
`DU8` can emit the same absolute record as a wider directive.
`Kernel/KLoad.HC::LoadPass1` applies the record as a 32-bit addition starting
at that byte, so the following three bytes participate in the addition.
At the end of the payload, that addition can reach the patch table header.
The validated loader accepts this with `LDF_JUST_LOAD`, which skips the
second pass, or with `LDF_NO_ABSS`, which leaves the table bytes intact.
The recorded offset must still start inside the payload and the full
four-byte field must fit in the file.

Assembler layout operands use label values already available when the
directive is read. `Compiler/Asm.HC::PrsAsmDefine` requires both the `DUP`
count and value to be known. `Compiler/AsmLib.HC::AsmLexExpression` evaluates
the `ALIGN` boundary and fill byte before choosing the padding.
`make test-asm-label-layout` checks JIT data, AOT padding and exports, and
the errors for forward counts and values.

Top-level JIT assembly publishes double-colon labels, following
`Compiler/CMain.HC::CmpFixUpJITAsm`. Two assembly blocks in one file can
reuse a private label independently. AOT assembly can still resolve an
unexported label from a later block in the same module.

`Compiler/AsmNative.UCPP::PrsAsmAddress` follows `PrsAsmArg` and `PrsAsmImm` in
`Compiler/Asm.HC`. Register and displacement terms may be adjacent, and
separate plus tokens are optional. One complete immediate expression is
allowed per operand, including a displacement before the brackets.
`PrsAsmBlk` accepts optional commas in `IMPORT` lists and rejects `ALIGN`
within a function. `make test-asm-grammar` compares the equivalent
instruction bytes, imported addresses in JIT and loaded AOT code, and
rejected forms against the pinned TempleOS compiler.

`Compiler/PrsStmt.HC::PrsStmt` records `IC_ASM` before advancing past
the closing brace. The C++ assembler uses newline tokens to separate
instructions. It keeps the line where the reference lexer started its
read across a comment or blank lines. This also applies to a group of
bare instructions, which share one debugger entry.

`Compiler/OptLib.HC::OptBrZero` and `OptBrNotZero` fold a conditional
branch into `Carry` or a bit intrinsic. The branch keeps the intrinsic's
line and reads CF directly. For a plain `Bt` with a signed immediate
below eight, `Compiler/BackC.HC::ICBrBitOps` emits byte TEST and uses ZF.
The low byte of the mask for literal `-1` is zero. A variable index of
`-1` instead selects the preceding bit in memory. The locked updates
keep the LOCK prefix and branch on the previous value of the bit.

`Linux/Fixtures/InlineMapProbe.HC` checks these cases in JIT and loaded
AOT code, including the value of RAX across the branches. It also checks
the order of a pointer declaration. In `Compiler/PrsVar.HC`, `PrsVarLst`
consumes `noreg` before `PrsType` reads the pointer stars. The reference
accepts `U8 noreg *p` and rejects `U8 *noreg p`.

`Compiler/OptPass789A.UCPP` omits a terminal jump to the adjacent function
epilogue, following `Compiler/OptPass789A.HC::IC_JMP`. This also applies
after inline assembly because the jump follows the assembly and its removal
leaves the assembly offsets intact. The typed import test checks the inline
function's exact instructions through the epilogue.

Terry A. Davis's original `Demo/Lectures/FixedPoint.HC` (blob
`2049cb5d4705c2e4e1ef5d399842e6164c56a47c`) and `Demo/SubIntAccess.HC`
(blob `f73945e32408e51ced1272c6b2f8e4ecb5624cb0`) ship on the DVD.
`make test-fixed-point-lecture` checks the sums of the two billion-iteration
loops and the signed and unsigned integer field reads. It also captures
the emitted code for the loops and records the guest-reported times.
The host allows four minutes for the lecture and polls the terminal every
250 ms while QEMU runs the loops.

`Compiler/BackCNative.UCPP` omits the accumulator reload for a discarded F64
compound assignment to a direct frame slot, following
`Compiler/BackFB.HC::ICFOpEqu`. The x87 operation still rounds to binary64
at each store. A compound assignment with a used result still loads it.
When an unused 64-bit integer update has both operands in registers, it
emits the operation directly on the destination, following
`Compiler/BackA.HC::ICAddSubEctEqu`.
Branches on an integer register local test that register directly, following
`Compiler/BackB.HC::ICTestAndBranch`. For literal AND masks, the
single-bit cases in `Compiler/OptPass3.HC` use `ICBrBitOps`, which
selects byte TEST or a wider BT. Other masks that fit in 32 bits use
the AL, AX or EAX forms in `Compiler/BackC.HC::ICAndBranch`. The
probes check the selected condition flags and accumulator values.

`Compiler/BackC.HC::ICBrBitOps` uses byte TEST below bit 8 and
dword BT for bits 8 through 31. For example, `Compiler/OptPass5.HC`
checks `MDF_IMM` at bit 9 of a 16-bit `CICType` field. The dword read
can include a neighboring field. For masks at bit 32 and above, a
64-bit operand selects qword BT. A narrow operand keeps dword BT,
so the processor uses the low five bits of the index. These tests
leave RAX intact. `WordBitProbe.HC` exercises both outcomes in JIT
and loaded code, including an adjacent field and bit 32 on a register.

For a condition such as `if (x&mask)`, `Compiler/OptLib.HC` combines
the AND and the branch. When both operands are direct integers,
`Compiler/BackC.HC::ICAndBranch` tests the narrower width. It can use
one memory operand, including an indexed address. For two memory
operands it loads the first into RCX. A multi-bit literal wider than
32 bits goes into RDX. These forms leave RAX intact. The sign flag
comes from the high bit of the tested width. The guest probe reads
both registers and flags in JIT and loaded code. Expressions that need
evaluation, such as a post-increment, still use the expression emitter.

`Compiler/BackC.HC::ICAssign` and `Compiler/BackLib.HC::ICMov` load a
direct integer memory operand into the destination register. When both
operands are in memory and the assignment result is discarded, the copy
uses RBX and leaves RAX intact. `Compiler/BackB.HC::ICCmpAndBranch`
extends a direct narrow right operand into RAX before comparing it with
the left qword in memory. If both memory operands need extension, it
loads the left operand into RCX. HolyC can read the right value with
`GetRAX` after the branch. `ICTestAndBranch` tests a direct byte in memory
without loading it into RAX. Constant integer returns use the immediate
forms from `ICMov`, including its flag-setting zero idiom.

`Compiler/OptPass4.HC::OptPass4` can pass the address of an inner
assignment to the next store. In `Compiler/OptLib.HC::CmpMinTypePointed`,
the assignment writes `pt` back unchanged. A chained store from an I8
slot to an I64 slot therefore reads eight bytes starting at the I8 slot.
`StoreLineProbe.HC` initializes those bytes and checks the qword, the
surrounding bytes and RAX in both JIT and loaded code. The C++ emitter
handles direct integer destinations in discarded chains. A fixed global
source can load directly into RBX, preserving RAX. The hash table chain
in `Compiler/Lex.HC::CmpCtrlNew` instead loads through FS into RAX and
copies the stored value through RBX. The compiler also accepts a stable
address plus or minus a constant, as in `Kernel/KTask.HC::TaskInit`.
It keeps the general expression path when an address needs evaluation.

`Compiler/OptPass6.HC::OptPass6` can give the arithmetic instruction
the destination of an unused F64 assignment. For direct operands,
`Compiler/BackFA.UCPP::ICFOpStore` follows `BackFA.HC::ICFOp` and
`BackLib.HC::ICPop`. It rounds the x87 result in a stack slot and pops
it into the destination. This preserves RAX. The debugger records the
arithmetic line when the operand loads and assignment fold into it.
`ICFMod` leaves the remainder in RAX. A displaced address through R12
or R13 also takes a different path because `OptPass4.HC::OptIC4`
checks `cmp.non_ptr_vars_mask` before folding an offset.

`Linux/Fixtures/FloatStoreProbe.HC` checks those cases in JIT and
loaded code. It covers register pairs, frame slots, indexed memory,
F64 views of integer fields, literals and a store over an input.
Assignments whose result is used, operands with side effects and
runtime integer conversions still go through the expression emitter.

`Compiler/BackA.HC::ICAddSubEctImm` updates memory at the destination
width for immediate arithmetic. `ICAndEqu`, `ICOrEqu` and `ICXorEqu` in
`Compiler/BackC.HC` send selected masks to `BackB.HC::ICBitOps`. Those
instructions use a dword for bits 0 through 31 and a qword for bits
32 through 63. The displacement of a RIP-relative update accounts for the
trailing immediate. When both integer operands fold, the debugger
records the arithmetic line instead of a separate left operand load.

`Compiler/PrsExp.HC::PrsExpression2` leaves two `IC_NOP1` slots for
`&&` and `||`. Reducing a pending comparison after reading the operator
can move the first slot to the next line. The C++ parser saves the two
line numbers on the logical expression. `Compiler/OptLib.UCPP::OptBranch`
uses them for the branches that `OptBrZero` and `OptBrNotZero` put in
those slots. A folded operand shares the branch's debugger entry.

The parser records a string at its first token before `LexExtStr` joins
adjacent literals. The first token from a `#exe` block uses the stream's
line number, following the final `Lex` in `Compiler/PrsStmt.HC::PrsStreamBlk`.
For a register destination, `Compiler/OptPass789A.HC` passes the string
address to `Compiler/BackLib.HC::ICLea`. Both JIT and AOT code can use
a single RIP-relative LEA because the string follows the function body.

`Linux/Fixtures/FoldLineProbe.HC` checks these line entries, branch
results and RAX in JIT and loaded AOT functions. It also tests unsigned
remainders by powers of two. The C++ optimizer stores those AND masks
on the operation itself. `OptAndBranchImm` reads that field and leaves
masks wider than 32 bits to the full integer operation.

The DVD carries all eight original `Demo/Asm` programs by Terry A. Davis
from the pinned TempleOS tree. `make test-assembler-demos` verifies the
packaged bytes and runs every program in the HolyC shell. It checks the
terminal results, including the default input in `AsmAndC1.HC` and
`AsmAndC2.HC`.

`Compiler/OptPass3.UCPP` recognizes fixed-offset accesses that stay within a
single frame member, following the address accounting in
`Compiler/OptPass3.HC`. A partial access, including one at the first byte,
keeps that member in memory while other eligible locals can use registers.
The reference counts each frame LEA against the member that contains its
offset. When a call takes the address of a local, parameter or array at
its starting offset, the C++ allocator checks each candidate separately.
The callee can change the addressed slot, so later reads still use memory.
`Linux/Fixtures/CallFrameProbe.HC` checks the JIT member records and runs
the same writes in JIT and loaded AOT code.

The assembler also passes the address of a field inside a record.
`Compiler/Asm.HC::PrsAsmInst` copies into `&cur.disp.num`. The allocator
keeps `cur` in memory and can still assign registers to other locals.
`Compiler/PrsStmt.HC::PrsSwitch` initializes a local queue, compares links
with `&head` and swaps the limits of descending case ranges. The queue
operations require room for both links. Each swap checks both addresses
at the width used by `Compiler/BackC.HC::ICSwap`.
`Linux/Fixtures/QueueFrameProbe.HC` checks the register assignments, queue
order, field writes and all four swap widths.

`Kernel/StrPrint.UCPP` implements the double-pointer interface of
`SPutChar` and `OutStr` in Terry A. Davis's `Kernel/StrPrint.HC`. When the
cursor reaches the end of an allocation, `SPutChar` requests twice the
cursor offset plus one byte and updates both caller pointers. Passing
a null buffer pointer selects fixed storage. Passing the address of a
null buffer lets the first write allocate it. The native formatter keeps
its buffered output path and shares `MPrintQ` and `MPrintq` with HolyC.
`PRTF_NEG_AUX_FMT_NUM` uses bit 11 from `Kernel/KernelA.HH`.

For a direct `OutStr` call, a field that fits in both the destination
and a `STR_LEN` stack buffer can be written in eight-byte chunks with
a byte tail. This reduces writes to small heap buffers that can share
a page with generated code. Overlapping strings keep the forward byte
order of `Kernel/StrPrint.HC`. A field that needs more space calls
`SPutChar` at the first byte beyond each allocation. `StrPrintJoin`
passes the live stack frame through `OutStr` when the field grows.
For `%Q` and `%q`, the heap hooks see `MPrintQ` or `MPrintq` allocate
the first buffer and `StrPrintJoin` release it after printing.

`make test-strings` runs `PrintBufProbe.HC`, `SortEntryProbe.HC` and
`SegEntryProbe.HC` from source and as compiled modules. The source
looks up private kernel symbols by address. For the modules,
`MakeProbeProject` generates import slots for those names.

`Kernel/StrPrint.HC::StrPrintJoin` assigns `&buf` and `&dst` to pointers.
These assignments keep the addressed members in memory. The allocator
also keeps the string base used by `StrLen` and the eight-byte quotient
updated by `ModU64` in memory. `Linux/Fixtures/AliasFrameProbe.HC` checks
the JIT register records and exercises those operations from source and
a loaded module.

The C++ check remains conservative for a displaced array address passed to
a call, an address stored as an integer or an access across a member boundary.
An explicit HolyC `Push` still disables automatic register allocation.
A dereference through the full slot's explicit address preserves the
memory operand used by the reference x87 conversion.

## Stack temporaries and branch layout

`OptPass6.UCPP` implements the single R9 temporary from the reference
`OptPass6Lag` for selected integer binary expressions. A call that
produces a store address also holds that slot while the compiler
evaluates an integer calculation on the right. For example, in
`*GetPtr()+=Left()+Right()`, the destination can occupy R9 while
the sum needs a separate stack slot. An indirect call saves the live
pointer. A direct callee that writes R9 in inline assembly without
declaring it in its clobber mask can change the destination, as in
Terry A. Davis's compiler. When a local holds the pointer, the final
update reads that local after computing the value. In
`*p+=Redirect(&p,q)+1`, the update goes to `q` if `Redirect` sets
`p` to `q`. With a frame local and `p[1]`, the earlier calculation of
the element address keeps the original destination.

The compiler checks the evaluated right subtree, including folded
address operands. The emitter tracks whether R9 is live.
Nested expressions use the stack while the
slot is occupied. A direct HolyC call uses the callee's clobber mask.
The compiler propagates that mask to the caller even when the caller
has no temporary of its own. A call with an unknown target or a native
adapter saves live R9 before evaluating arguments and restores it after
cleanup. As in `PrsExp.HC::PrsFunCall`, only the indirect target and
arguments occupy the call's stack slots. `Kernel/KernelA.inc::HC_FRAME_INVOKE`
aligns the stack at the C++ boundary. For more than six arguments the
adapter pushes the remaining words in reverse order from the HolyC frame.
If their count is odd, it pushes one padding word first. Argument seven
then sits next to the C++ return address. The adapter restores the stack
from RBP before returning to HolyC with the original argument count.

As in `OptPass6.HC::OptPass6Lag`, the mask omits writes hidden in raw
assembly. An inline `MOV R9` in a known callee can therefore replace a
live temporary. The indirect call in `StackTempLiveProbe.HC` preserves
the temporary across the same callee. Unrecognized assembly, variadic
functions, explicit accumulator access and nonlocal control flow still limit
where the compiler selects R9.

For two computed arguments to `QueIns`, `QueInsRev`, the four swaps,
`ModU64` and port output, the last argument is evaluated first. It can
occupy R9 while the first argument runs. In a nested `ModU64` with R9
already in use, the divisor stays on the stack. `OperandPairProbe.HC`
checks both cases and the effect of inline assembly in a direct call.

`PrsExp.HC::PrsFunCall` puts `IC_CALL_START` after the target expression
of an indirect call. The emitter evaluates that expression, saves any
live R9 with the register encoding from `BackLib.HC::ICPushRegs`, then
pushes the target and arguments. After cleanup it uses `ICPopRegs` order
to restore R9. Resolved JIT function addresses can use an immediate
store. Externs still read their address slot and modules keep relocations.

`Compiler/OptPass012.HC` forwards adjacent labels and branches to a
label that immediately jumps elsewhere. `OptLabelLinks` follows the
statement list because a loop step can appear earlier in the node array
than the body. It uses the unused right operand of each label for the
forward link and clears it before register allocation. A final break
falls through to the switch exit before the compiler follows a jump
at that exit. A folded condition can still write RAX, so a jump that
evaluates one remains an execution point.

`Compiler/OptPass4.UCPP` drops unreachable statements after a jump or
return. An unused label keeps its address. A label with a live reference
resumes execution. The pass keeps inline assembly and stack boundaries
for catch blocks and shared switch bodies. `LabelFlowProbe.HC` and
`DeadLabelProbe.HC` check source lines and return values across jump
chains, loops, switches, assembly and exception handlers.

`OptPass789A.UCPP` selects rel8 branches from recorded branch ends and
label offsets. The backend first measures all branches in their near
forms, then repeats layout for up to 32 rounds, selecting short jumps
and conditions. Forward targets move with the shortened branch.
Backward candidates account for the branch's own size reduction.
Unconditional jumps to the next instruction disappear, including returns
that fall through to the epilogue. This follows the zero-displacement
`IC_JMP` case in `OptPass789A.HC`. The return expression still runs.
The final emitter checks signed displacement ranges and total code size
before publication. The switch bounds check can also use a short branch.
Subroutine calls keep their five-byte encoding.

`Compiler/Asm.HC` rejects ALIGN inside a function. Each inline assembly
block has a fixed byte count, so the compiler can shorten jumps that
cross it. `AsmLayout` updates the block origin on each pass. The emitter
resolves fixups after the last pass, as in `OptPass789A.HC::IC_ASM`.
An address taken for a catch or untry label uses a fixed-width LEA.
The displacement changes when earlier branches shrink.

## Conditional comparisons

`Compiler/PrsExp.HC::PrsExpression` marks a comparison that must
carry its right operand to the next comparison. `OptLib.HC::OptBrZero`
and `OptBrNotZero` branch as soon as a comparison decides the
condition. `BackCNative.UCPP` uses the comparison nodes to emit those branches
and carry the middle operand forward once. A chain used as a value
evaluates all operands.

Single integer comparisons branch directly on the flags, following
`BackB.HC::ICCmpAndBranch`. A sign-extended 32-bit literal on the left
moves to the right of CMP and reverses its relation. A direct memory
operand uses its declared width, including literal truncation for
byte and word operands. Register operands use the register width.
The flags remain available to `GetRFlags` and `Carry`.

As in `Compiler/OptPass3.HC` through `OptPass6.HC`, reading carry or
saving and restoring flags permits named registers, automatic locals,
folded operands and the R9 temporary. `OptPass789A.HC` reads carry with
`SETC AL` and `AND EAX,1`. An unused qword update can take that value
directly from RAX, leaving it visible to `GetRAX`. With a folded second
operand, the compiler can put a mask or signed immediate product in R8.

For a register subtraction with a large literal, `BackA.HC::ICAddSubEctImm`
negates the literal before calling `ICAddEct`. The generated ADD and a
SUB of the original literal give the same integer but opposite carry.
`FlagLocalProbe.HC` checks both sides of that boundary, an explicit R13
write in assembly and the counter, shift and branch patterns from
Terry A. Davis's `Demo/Carry.HC` in live and loaded code.

`OptPass4.HC::OptIC4` folds fixed global addresses into RIP-relative
operands. `BackB.UCPP` uses those operands for comparisons, byte tests
and single-bit branches. The rightmost comparison in a chain can read
the memory operand directly. A comparison that carries the right
operand forward still loads it once. For CMP, TEST and BT with an
immediate, the displacement includes the immediate's width so it
points to the same bytes after JIT emission or AOT relocation.
Imports without a fixed local address and heap-relative globals keep
their address evaluation path.

Even in a function with inline assembly, a conditional branch can
test a fixed global field directly. A byte test or low bit mask uses
`TEST byte [RIP+disp32],imm8` and preserves RAX. `ConditionFieldProbe.HC`
checks RAX on both paths, reads a full word, and checks the source lines
for a break and a goto in loops with inline assembly.

The DVD includes Terry A. Davis's original `Demo/Carry.HC`.
`make test-carry-demo` captures the whole output to a DolDoc document
and checks the two-word counter, the two-word shift and every bit in
the conditional branch loop.

Integer chains compare promoted 64-bit locals in their assigned
registers. Other paths save the left operand before evaluating the
right. Equality uses the integer bits as in
`Compiler/OptPass789A.HC`, including floating signed zero. Floating
relational branches follow `BackFB.HC::ICFCmpAndBranch` in `BackFB.UCPP`
and `BackFA.UCPP`.
The selected x87 operand order governs unordered comparisons. The
branch can compare a computed right operand while it is still on the
x87 stack, then store it for the next comparison. Value comparisons
use the carry or no-carry conditions in `Templates.HC`. The full x87
operand-lifetime model and machine-code layout remain incomplete.

`ComparisonBranchProbe.HC` and `IntegerBranchProbe.HC` check branch
results, operand visits and flags in source and guest-compiled modules.

When both operands are directly addressable F64 values or literals,
`ICFCmpAndBranch` loads the left operand first and compares the right
against it with `FCOMIP`. The branch uses those flags after `FFREE` and
`FINCSTP`. This leaves RAX intact. An unordered pair takes the same
branches as a greater left operand in this sequence. The separate
signed-bit tests against positive zero still follow `OptPass012.HC`.

For register operands, `BackFB.UCPP` pushes the right operand before
the left. After the comparison it pops each temporary into RBX to keep
the flags and RAX intact. The debugger records the folded branch at the
line chosen by `OptLib.HC::OptBrZero` or `OptBrNotZero`.
`FloatLineProbe.HC` checks those lines, explicit register assignments
and bit-preserving copies of negative zero and a NaN payload.

`BackCNative.UCPP` follows `BackLib.HC::ICMov` for direct F64 copies and literal
stores. It uses RBX for a memory copy or a large immediate. For a direct
F64 argument to an integer parameter, `BackFA.UCPP` pushes the source
qword and truncates it in place with `FISTTP`. The converted argument
also passes through RAX. `BackFB.UCPP::ICFIncDec` follows `ICFPreIncDec`
and `ICFPostIncDec` for direct and indirect operands. The compiler loads
a bare pointer into RCX. If the address depends on a call or a pointer
update, the compiler evaluates it once and keeps it in RCX for both
memory accesses. A used postfix expression saves the old value in RDX.
A discarded increment or decrement leaves the new value in RAX.

`BackFA.HC::CmpNoteFloatOp` links an update to the next x87 operation.
For a linked increment or decrement, `Templates.asm` uses the two
`CMP_TEMPLATES_DONT_POP` entries from `Compiler/Templates.HC`. FST
rounds the stored value to binary64 and leaves the extended result in
ST0. RAX still holds the original value after a used postfix update.
An implicit integer return consumes ST0 with FISTTP. An explicit
`ToI64` consumes RAX. With `a=4.75`, an I64 function returning `a++`
returns 5, while one returning `ToI64(a++)` returns 4.

`make test-float-branches` checks twelve complete functions against stock
machine code and runs 33 checks as source and as a loaded HolyC module.
They cover both operand orders, infinities, NaNs, signed zero, register
values, indexed updates and a global limit. `FloatStepsProbe.HC` checks
the stored value, the return register and side effects in the index.
At 2^53 the increment rounds away in memory, but the following
subtraction still sees the extra unit in ST0. Use
`TestBoot --float-branches-reference` with the stock DVD to repeat the
comparison.

`FloatChainProbe.HC` also checks 16 binary64 results in both compilation
paths. `BackCNative.UCPP` passes adjacent unary floating operations to
`BackFB.UCPP::ICFTemplateFun` with the operand still in ST0.
`CMP_TEMPLATES_DONT_PUSH_POP` in `Compiler/Templates.asm` follows the
table of the same name in `Compiler/Templates.HC`. This preserves the
intermediate precision of the nested squares in
`Sup1HDAudio/HDCfg.HC::MyDerivative`. An explicit F64 store still rounds.

## Backend instruction selection and templates

`test-float-branches` sends the branch, step, expression and x87
fixtures together. It runs the same file through `ExeFile` and `Cmp`,
checks the hashes of 12 function bodies against the DVD and compares
both sets of 16 expression results bit for bit.
`Linux/Fixtures/FloatChainX87.HC` evaluates expressions 12 through 15
in assembly. It uses the argument layout in `Kernel/KMathA.HC` and
keeps intermediate values on the x87 stack as in
`Compiler/Templates.HC`. These four expressions use transcendental
instructions whose rounding can vary between processors. KVM uses
the guest's x87 results for those four comparisons. The other twelve
results must match the recorded DVD bits on both accelerators. TCG
must also match the recorded bits for the last four.

Integer unit increments and decrements follow
`BackB.HC::ICPreIncDec` and `ICPostIncDec`. A register operand updates
at 64 bits. A memory operand updates at its declared width and its
address is evaluated once. INC and DEC preserve carry. The backend
reads the old value for a used postfix result and the new value for a
used prefix result. A standalone update in a function skips that read.
For a top-level statement, `Compiler/CMain.HC::LexStmt2Bin` clears
`ICF_RES_NOT_USED` on the last node. `BackCNative.UCPP::EmitBody` applies
the same rule so a loop increment can leave RAX alone while a final
postfix expression still returns the old value.

`GlobalIncDecProbe.HC` checks RAX, carry, signed byte and unsigned word
results, and a top-level loop in both JIT and loaded code. The emitter
uses RIP-relative INC and DEC for reachable globals and statics. A
constant field offset stays in the memory operand even around inline
assembly. This avoids an extra address calculation that could change
carry. An indirect expression that needs a temporary still evaluates
the address once.

In `if (--n)` and `if (! --n)`, `OptLib.HC` folds the update into the
branch. The reference calls the prefix operation `IC_MM_`. The C++
parser calls it `IC__MM`. For an integer unit decrement,
`BackB.UCPP` and `BackCNative.UCPP` branch on the flags left by DEC.
An extra TEST here would clear overflow. For a scaled pointer in a
register or directly addressable slot, the compiler adds the negative
stride and branches on the resulting flags. `DecBranchProbe.HC` exercises the zero
and nonzero paths, signed word overflow, indexed byte writes, a loop
and the distinct postfix result. Both probes run in `make test-source-map`.

`LockedStoreProbe.HC` exercises locked updates in JIT and loaded code
with `make test-register-allocation`. It checks carry across a byte DEC,
RAX across discarded updates, the stride of a pointer on the stack,
and the old and new values of indexed operands. Its qword total mirrors
the register addition in `Demo/Templates/MultiCore1.HC`.
The byte test uses R11 for its pointer. With R12, the pinned compiler
emits `F0 41 FE 0C` followed immediately by `0F 92 C4` for SETC AH.
The processor consumes the 0F as a SIB byte. This is the same
`BackLib.HC::ICModr1` displacement case discussed above. The native
emitter supplies the required SIB byte for R12.

`PrsExp.HC::PrsExpression` consumes a prefix update at
`PE_DEREFERENCE` before applying pending explicit unary dereferences.
So `--*p` steps the pointer before reading the byte, and `--(*p)`
updates the byte itself. A bare function-call result leaves the prefix
update unused, as in `--*PointerCall(p)`. A postfix update takes priority
in `--*p++`. `UnitIncDecProbe.HC` covers the parser and the emitted update
in JIT and AOT.

`PrsExp.HC::PrsExpression2` can place an implicit `sizeof` multiplier on
the left of addition or subtraction. `OptLib.HC::OptFixSizeOf` fills it
from the right operand's pointed-to class. The parser has already chosen
the dereference width from the left class. Chained arithmetic such as
`(n+p)-p` can likewise treat the left side as an integer.

`PrsExpression2` checks the last dereference before it reduces pending
arithmetic for an assignment. In `8+slots[0]=42`, the addition operates
on the byte address of `slots[0]`. For an I64 array this writes 42 to
`slots[1]`. Parentheses around the entire sum finish the addition before
the check and produce an invalid lvalue. The integer case in
`PrsExpNative.UCPP` also handles the assignment to `ROP_EQU+color` in
`Sup1Graphics/Bling.HC`. The zero offset leaves the address unchanged
and the integer assignment stores the raw bits in an F64 variable.
`make test-assignment-address` checks the results in both source and
loaded module code, including an index with a side effect. The same
probe runs on the original DVD with `TestBoot --assignment-address-reference`.

For a two-dimensional F64 array, stock `rows[i]+3` advances three bytes
while `&rows[i][3]` advances three elements from the start of the row.
`PrsExp.HC` leaves the partial index as an addition with a remaining
dimension. `PrsExpNative.UCPP` records that distinction for `PrsBinaryValue`
while retaining the stride for the next subscript. `RowOffsetsProbe.HC`
checks 16 offsets in the same test, including global and local arrays,
an explicit pointer cast, and the last dimension of a U16 cube.

`OptPass789A.HC` uses a relative call for a reachable direct target
and RBX for a distant target or a JIT extern slot. UnholyOS resolves
JIT call distances after allocating the code block, then recalculates
branch and literal offsets. AOT calls to module definitions use a
relative fixup. Calls through a function pointer read the saved target
from the argument stack with an eight-bit displacement through 127 bytes
and a 32-bit displacement above that. `CallEncodingProbe.HC` checks
entry RAX on direct and forward calls and exercises both stack encodings.

For an unused 64-bit compound result, `BackA.HC::ICAddSubEctEqu` can
use the return value of a call directly as the source operand and keep
the destination in its assigned register. `BackCNative.UCPP` follows that
path for add, subtract and the three binary bitwise updates.
A discarded update with a register source can write its qword destination
with the same arithmetic instruction when the memory address is folded.
`CompoundCallProbe.HC` checks RAX on the next call, the consumed
assignment value, the order when the argument updates the destination,
and accumulator preservation across folded memory updates.

`Compiler/BackA.UCPP::ICUpdateDirect` follows the two operand directions
in `BackA.HC::ICAddSubEctEqu` for integer `+=`, `-=`, `&=`, `|=` and
`^=`. A discarded qword update uses a register source directly or loads
a memory source into RCX. When the expression needs a value, a qword
source can remain in memory. A narrow operation takes its right operand
in RAX. A bare pointer goes in RCX and the result in RBX. Calls that
supply a fixed destination's right operand finish before the compiler
reads that destination.

`OptPass4.HC::OptIC4` can give a compound update and the next assignment
the same LEA operand. In `z=p[1]+=y` with an I8 pointer and an I16 frame
destination, the byte store is followed by a qword result store at the
same address. The stock compiler overwrites the next seven bytes.
`Linux/Fixtures/OperandUpdateProbe.HC` reserves two qwords and checks
both. `make test-register-allocation` runs the probe at boot and in the
terminal. Each run also compiles and loads the module. To compare the
same source on TempleOS, run `build/Linux/TestBoot --operand-update-reference
qemu-system-x86_64 TempleOS.ISO`.

`BackLib.HC::ICPush` pushes register and 64-bit memory operands directly.
It uses sign-extended immediate pushes for signed byte and dword values
and uses RBX for wider constants and narrow memory loads. Call arguments
use those forms for constants, registers, and memory addressed by the
frame or assigned registers. A narrow register local passes its full
register value and leaves RAX intact. For an immediate argument,
`BackCNative.UCPP::EmitArg` applies the integer or floating conversion from
`OptPass3.HC` before selecting a push instruction. This keeps the
caller's RAX intact even when the formal parameter has a different
numeric type. `ArgumentLiteralProbe.HC` checks the incoming bits and RAX
for zero, signed, wide and fractional arguments in JIT and AOT calls.

`BackLib.HC::ICLea` pushes a string literal's address as a 32-bit
immediate. The AOT module uses the standard absolute relocation for
the immediate, and JIT code uses a RIP-relative address through RBX
if the allocation lies outside the signed 32-bit address range.
`BackFA.HC::ICFOp` rounds a floating result to binary64 with FSTP and
transfers it through RBX when the destination is an argument slot.
`ArgumentValueProbe.HC` checks both argument values and the incoming
RAX and RBX.

`OptPass4.HC::OptPass4` folds a plain global or static load into a
RIP-relative operand. `BackLib.HC::ICPush` pushes qwords directly and
extends narrower values through RBX. The JIT selects this form using
the allocated code range. AOT resolves the displacement and any field
or array offset when it lays out the module. `GlobalOperandProbe.HC`
also checks the address-taking case. JIT pushes the constant address
and AOT uses RAX when it forms the relocated address.

`OptPass789A.HC` uses the same `ICPush` operand forms for the
`Push` and `SetRFlags` intrinsics. `SetRFlags` follows the push
with POPFQ. `Push` places the new word above any live expression
spills that share the native stack. `StackOperandProbe.HC` checks
the stack values, flags, and RAX in source and compiled modules.

`PrsStmt.HC::PrsFun` rounds the final frame size to eight bytes after
assigning local offsets. `OptPass789A.HC` emits a stack subtraction and
selects POP RBP, LEAVE, or ADD RSP followed by POP RBP according to
the frame size. `Compiler/BackCNative.UCPP` counts the reserved words when
aligning calls to keep the native bridge ABI. `FrameLayoutProbe.HC`
checks the stack reservation, carry flag, prologue bytes, and JIT
metadata.

`BackC.HC::ICLocalVarInit` fills the reserved local frame, including
padding, with the byte selected by `sys_var_init_val` at compile time.
`OptPass789A.HC` places the fill before normal register saves and skips
interrupt handlers. The UnholyOS emitter captures `sys_var_init_flag`
and the fill byte once for both sizing and emission. The enabled sequence
also runs in an empty frame, where REP STOSB transfers zero bytes but
the preceding moves still set RAX and RCX. `LocalInitProbe.HC` checks
these entry rules. `LocalInitAOTProbe.HC` runs a compiled module after
restoring the settings.

`PrsVar.HC::PrsVarLst` fills JIT static local storage when the option
is enabled. AOT static local storage starts zeroed before explicit
initializers are applied. Both probes check the static local value
alongside the stack frame.

`OptPass4.HC::OptPass4` folds fixed assignment destinations into
RIP-relative operands. `BackC.HC::ICAssign` can then store a value
already in RAX. The emitter uses this form for `GetRAX` assigned to
global or static storage, including fixed array offsets. A discarded
narrow assignment leaves the full RAX value intact. A consumed
assignment loads the stored value at its declared width. Assigning
to F64 converts the incoming integer before the store.

For `GetRAX` through a pointer, `BackCNative.UCPP` keeps a register
base, scaled index and displacement in the memory operand. It can also
load a pointer from a fixed stack slot or global field without changing
RAX. This covers the store through `dbg.mp_crash` in Terry A. Davis's
`Kernel/KInts.HC::IntDivZero`. `BackA.UCPP` uses the same address for the
read and write of a compound assignment. `RaxPointerProbe.HC` checks the
stored bytes and the value left in RAX separately. An index read from
a second stack slot still follows the computed-address path, as in
`RaxStoreProbe.HC::RaxStorePointer`.

`BackLib.HC::ICMov` also stores integer literals directly in fixed
destinations. The RIP displacement accounts for the one, two or four
immediate bytes that follow it. An eight-byte value outside the signed
32-bit range goes through RBX, preserving RAX. `GlobalImmediateProbe.HC`
checks narrow writes, adjacent array elements, signed limits, a static
local, an F64 constant and the result of a word assignment in JIT and
loaded code.

For a discarded integer assignment to a fixed symbol, the compiler
can evaluate the right operand without pushing the destination address.
This matters when a call reads RSP. In `make test-window-pump`, the
caller compares its stack pointer with an earlier sample and stores
the result in a global array. Both samples must see the same stack.

`BackA.HC::ICAddSubEctEqu` updates fixed integer storage for `+=`, `-=`,
`&=`, `|=` and `^=` with `GetRAX` as the right operand. A discarded
qword result uses one RIP-relative memory instruction. For a narrow
destination or a result the caller uses, the compiler computes the
full result in RCX and writes the declared width. When the result is
used, the full value moves to RAX.

`BackA.HC::ICMulEqu` loads the multiplicand into RBX and multiplies
it by the incoming RAX. `ICDivEqu` and `ICShiftEqu` move the right
operand from RAX to RCX before reading the destination. The compiler
uses these sequences for RIP-relative integer destinations with `GetRAX`
and for compound assignments to fixed RBP-relative integer destinations.
A discarded remainder assignment leaves the quotient in RAX and
stores the remainder from RDX. A consumed remainder returns RDX's value.
Accumulator access permits local register allocation. A discarded
register shift updates its destination directly through CL and leaves
RAX intact. Integer arithmetic and assignments keep the full value in
allocated registers, including narrow locals and parameters.
When a 32-bit register variable receives an addition or subtraction
with an oversized immediate, `BackA.HC::ICAddSubEctImm` uses the
sign-extended low 32 bits as the addend to the full register.

`CompilerB.UHPP` contains the shared code emitter. `BackA.UCPP` and
`BackB.UCPP` implement integer binary operations, compound assignments,
unary instructions and min/max selection; `BackFA.UCPP` and `BackFB.UCPP`
implement floating binary operations and template selection. `BackCNative.UCPP`
coordinates expression and statement emission. The module copies bounded,
position-independent instruction sequences from `Templates.asm`, derived
from Terry A. Davis's public-domain `Compiler/Templates.HC`. Each table
holds 20 absolute U32 addresses immediately before its instructions.
Both linkers translate internal `R_X86_64_32` entries to `IET_ABS_ADDR`.
`Kernel/KLoad.UCPP` adds the module base to each four-byte slot.
The two emitters read the same unaligned tables. A template's length
is the difference between consecutive addresses.
An empty alternate entry falls back to the ordinary no-push template.
The linked remainder template uses RBX as in `Templates.HC::@@15`.
The indexed emitter uses `CMP_NATIVE_MOD` to preserve RBX across its
expressions. NASM `FNSTSW AX` produces the two bytes DF E0 that the
reference assembler emits for `FSTSW`.

Each of the five tables has two guest names. For example, `cmp_templates`
and `CMP_TEMPLATES` point to the same array. The host and guest linkers
accept multiple export names for one symbol and reject repeated guest
names or an import of that same symbol. The lower-case source link opens
the declaration in `Compiler/CompilerB.UHPP`. The upper-case link opens
the instructions in `Compiler/Templates.asm`.

`Compiler/Lex.HC::lex_zeros` is a writable four-byte zero used between
document entries. `LexDocSource` reads `cmp_type_flags_src_code` when
it looks for the first text, tab or binary entry, as `LexAttachDoc` does
in the original. `Compiler/CInit.UCPP` exports the 185 records of
`intermediate_code_table` used by the parser and optimizer.

When `Compiler/Lex.HC::LexAttachDoc` finds no source entry, the frame
uses a one-byte allocation. Its buffer, line start and read cursor point
to the same zero byte. `LexFilePop` frees that buffer unless the caller
retains the root input with `CCF_DONT_FREE_BUF`. The empty frame does
not set `LFSF_DOC`, so popping it leaves the document alone. In a HolyC
`#include` with no source entries, that document can stay on the task
heap until task exit. The native loader releases an empty document it
owns. The editor and indentation code release their private empty buffers.

`LexGetChar` skips unquoted anchors without moving the text cursor to
`lex_zeros`. At the end of the document, `cur_entry` identifies the last
entry while `cur_buf_ptr` still points to the terminator of the last text.
`LexTailProbe.HC` checks nested saves at that boundary and restores the
earlier position to read the same anchor as quoted text.

For nontext entries the native lexer accepts offsets within the four
bytes of `lex_zeros`. It returns to byte zero if the column would address
unrelated storage. For text it bounds the starting column by the tag's
length and skips the length scan at column zero.

HolyC can call the eleven routines in `Compiler/BackFA.UCPP`. During
pass seven, `CmpNoteFloatOp` records links between x87 operations.
`CCmpCtrl.last_float_op_pos` occupies one byte like the HolyC Bool in
`Kernel/KernelA.HH`. It holds four distinct positions, including 2 for
the instruction and 3 for its result. Later passes use the recorded
flags to omit loads and stores. `ICFPow` records a relative or immediate
import for `SYS_POW` when an AOT output buffer is present.

`BackTplProbe.HC` checks stack links and the emitted lengths and bytes
for 19 templates in five modes. `BackFpProbe.HC` checks 3,136 operand
combinations, executes emitted instructions and inspects power imports.
The reference driver accepts `--back-tpl-reference` and
`--back-fp-reference`, plus `--back-tpl-module-reference` and
`--back-fp-module-reference` for the AOT forms.

The nine HolyC entries in `Compiler/BackFB.asm` pass linked records to
`Compiler/BackFB.UCPP`. For a compound assignment, `ICFOpEqu` converts
integer destinations before the operation and converts the result back
after rounding to binary64. `ICFPreIncDec` returns the updated bits in
RAX. `ICFPostIncDec` saves the old bits in RDX when the expression needs
a result.

`ICFCmpAndBranch` reverses the condition for the normal operand order.
It pops temporary slots into RBX to preserve the flags from FCOMI or
FCOMIP. Forwarded targets that discard a saved comparison operand add
four bytes to the destination when the instruction saves another operand,
or eight otherwise. The sizing pass records short jumps after this
adjustment.

With `ICF_POP_CMP` and a built-in constant, the normal comparison can
read `r2` before assigning it. In the reference compiler the comparison
at offset 0x461 in `ICFCmpAndBranch` checks the previous value at
`[RBP-0x60]` against 0x404. That selects either [RSP] or [RSP+8] for
the earlier operand. The HolyC entry preserves this slot and passes
its value to C++ as an extra argument. The caller still passes seven
arguments and the callee removes 56 bytes.

`BackEquProbe.HC` hashes 6,272 instruction sequences. `BackBrProbe.HC`
hashes 12,544 sequences, including comparisons after both stack and
frame operands. Both probes run generated functions and check x87
stack depth. The reference driver accepts `--back-equ-reference`,
`--back-br-reference`, `--back-equ-module-reference` and
`--back-br-module-reference`.

The 18 HolyC entries in `Compiler/BackB.asm` pass linked instructions
to `Compiler/BackB.UCPP`. `ICCmpAndBranch` can swap an immediate with
the other operand, reverse the condition and retain the second value.
`ICTestAndBranch` and `ICFlagBranch` share the jump sizing logic with
the floating comparison. For byte operands in memory, `ICNot` and
`ICTestAndBranch` pass the instruction address as the first argument
to `ICModr1`, matching `BackB.HC`. Its low bits and the REX prefix
affect the encoding.

`ICPreIncDec` and `ICPostIncDec` scale a pointer step by the size of
the pointed class. `ICDerefPostIncDec` reads through the old pointer.
`ICAssignPostIncDec` stores through that pointer and returns the value
it wrote. `BackJumpProbe.HC` checks these updates and conditional jumps
in generated functions. It hashes 25,600 instruction sequences.
`BackLogicProbe.HC` covers 12,800 more, including bit operations with
immediate and register indices and the lock prefix. The reference driver
accepts `--back-logic-reference`, `--back-jump-reference` and their
`-module-reference` forms.

`Compiler/BackC.UCPP` accepts the linked instruction records used by
all sixteen routines in `Compiler/BackC.HC`. The indexed expression
and function emitter now lives in `Compiler/BackCNative.UCPP`.
`ICAssign` can fold a preceding address increment into a store and
leave a NOP in its place. The three bitwise assignments can replace
a single-bit mask with a bit set, reset or complement instruction.

`ICAndBranch` keeps a near jump when sizing a branch with a known
target. The reference tests a U64 displacement against both signed
byte limits. A previously set `ICF_SHORT_JMP` still selects a short
jump. `ICBrBitOps` can use TEST for the lowest eight bits and branch
on zero instead of carry.

`ICSwitch` selects signed or unsigned byte and word tables from the
target offsets. Wider and unresolved targets use absolute entries.
The dispatch occupies 17 bytes after the bounds check. In AOT code
the table address and the base of a compressed table have separate
32-bit absolute address records.

`BackQueProbe.HC` checks 6,400 sequences and executes queue changes,
swaps and integer operations. `BackMaskProbe.HC` checks 25,600 sequences,
store folding, branches and updates. `BackCaseProbe.HC` covers another
25,600 sequences, table selection, bounds and AOT patch locations.
Use `--back-que-reference`, `--back-mask-reference` or
`--back-case-reference` for the source tests and the corresponding
`-module-reference` forms for compiled modules.

`BackFA.UCPP::FltBinary` applies bitwise operations and shifts to binary64
words, following `Compiler/OptPass789A.HC` and `BackA.HC::ICShift`. It
converts a mixed integer operand using x87 and operates directly on the
resulting register values. Two binary64 operands need no temporary stack
slots for the operation. The backend probe checks raw results with a NaN,
a subnormal shift count, and integers in both operand positions.

Fourteen additional typed internal functions cover sign, absolute value,
unsigned square and min/max, bit scans, Boolean conversion, uppercase,
TSC, floating square/absolute value, tangent and arctangent. The parser
resolves their signatures and inserts needed numeric conversions.
The optimizer folds the supported floating cases described above and
leaves other rounding-sensitive and exceptional cases for execution. `CExts.UCPP` resolves register-ABI exports, including
`SYS_POW`, whose RDX/RAX calling convention is implemented in
`Kernel/KMathA.asm`. AOT uses a named import rather than embedding a host
address; the compiler no longer imports `__unholyos_sysv.F64PowerBits`.

The bit-operation, swap, unsigned remainder and port-I/O families add
eighteen typed intrinsic signatures from `Kernel/KernelB.HH`.
`BackB.UCPP` emits memory bit instructions with the reference's immediate
operand widths and lock prefix, width-specific swaps, `DIV` with quotient
writeback, and immediate or DX-based port accesses. `BackCNative.UCPP` preserves
right-to-left operand evaluation and stack alignment while lowering these
operations. The statement parser in `PrsStmt.UCPP` evaluates the
`_intern` opcode with `LexExpressionI64`. The resulting function record
stores the opcode in `exe_addr` and sets `Ff_INTERNAL`, so `AOTDel`
leaves that value alone. The separate indexed parser in
`PrsStmtNative.UCPP` checks the supported opcode and arity combinations.

[CompilerBuiltins.HC](../Linux/Fixtures/CompilerBuiltins.HC) checks all
60 `_intern` declarations in `Kernel/KernelB.HH`. Each wrapper calls
one original name. A second wrapper calls a fresh declaration with the
same opcode written as an expression. The test compares the generated
bytes and register masks with register variables enabled and disabled.
It leaves the wrappers uncalled, including the ones that change the
stack pointer or access I/O ports.

## Adam math

The desktop compiles Terry A. Davis's unchanged `Adam/AMath.HC` after
`AExts.HC`. Before loading the next source, `Adam/MakeAdam.UCPP` points the
16 function records at the HolyC entries in `Adam/AMath.asm`. The original
parameter lists, default arguments, help entries and source maps stay with
the records. If startup fails, `AdamUnstageSources` restores the compiled
addresses before releasing the namespace.

`Adam/AMath.UCPP` checks the complex record layout, registers the entries
and implements squared distance. `Adam/AMath.asm` uses HolyC stack arguments
for the coordinate conversions and complex operations. `R2P` calls
`Kernel/KMathA.asm::_ARG` with x and y and stores the angle before the
magnitude. `P2R` stores x before y. Each leaves the last stored value in
RAX and preserves the incoming RAX if both output pointers are null.

`CDiv` converts both operands to polar form before writing either
result. `CPoly` keeps the two temporary complex numbers from the HolyC
loop so that the destination can overlap x or a later zero.
In `CMul`, the first product of each expression rounds to binary64.
The imaginary part reads both operands after the real part has been stored,
which matters when an operand is also the destination.

`Adam/AMath.inc` shares the inverse functions between the compiler module
and the kernel sound mixer. `ASin` and `ACos` round the square and square
root before division and pass the extended quotient to `FPATAN`.
`ASin(-1.0)` returns positive pi over two, `ACos(-1.0)` returns zero and
the zero test in `ACos` distinguishes the sign bit.

Terry A. Davis's `Kernel/KMathA.HC` exports `_SQR` for callers using the
HolyC stack. The ordinary `Sqr` intrinsic still uses `IC_SQR`. The power
operator enters `SYS_POW` with the base in RDX and exponent in RAX. For
nonzero inputs it leaves the exponent in RCX. The C++ entry
`F64PowerBits` moves its two arguments into those registers and falls
through to the same instructions. The sign, rounding, exponential,
logarithmic and x87 control routines retain their reference frames.

`Kernel/KLoadExports.inc` lists the guest entry points.
`Compiler/RuntimeMath.inc` provides the 23 intrinsic, 36 assembly and
nine ordinary function declarations. The boot check reads their flags,
argument counts, visibility, help indexes, source lines and opcodes or
addresses. `Linux/Fixtures/MathEntryProbe.HC` calls `_SQR` directly and
through a pointer, checks stack balance over 1,024 calls and checks the
registers after raising -2 to the third power. It compares all 1,728
combinations of 12 inputs to `Clamp` with the register entry. These
include reversed bounds, negative zero and NaNs. The pointer case uses the
binary64 result observed for the HolyC decimal literal `0.25`.
`Compiler/KernelRecords.UCPP` registers the two-member `Complex` class. The class occupies 16 bytes with binary64 members at
offsets 0 and 8. The native compiler processes the original math file in
the JIT and AOT test media, in the native Adam startup namespace, and
during the original startup from DVD and hard drive. The tested scope
and reference comparison are in [Boot.md](Boot.md).

`Kernel/KernelAPoints.UHPP` holds the 64-bit point records from
`Kernel/KernelA.HH`. `Compiler/KernelRecords.UCPP` publishes `CD2I64` and
`CD2` with two members at offsets 0 and 8, typed as `I64` and `F64`
respectively. `test-supplemental-point-records` compiles the original
`Sup1CodeScraps/Circuit.HC` and checks both record layouts and member values.
It then runs the editor's [layout routines](Supplemental.md#circuit-layout)
without opening the editor.

`Compiler/AsmInit.UCPP` publishes the cache line width and the complete
semaphore index block from `Kernel/KernelA.HH`. `test-supplemental-hd-compile`
checks the definitions and the size of `CSema`, then compiles the original
`Mem2Meg.HC`, `HDAudio.HC`, and `HDCfg.HC` without running their hardware
initialization code. `HDGraphProbe.HC` uses the original configuration
graph routines to place four masses and connect them through the mixer
and selector. It checks the spring colors, four Euler steps, eight RK5
steps and removal of the solver from the task queue.

## Ordinary differential equations

`Adam/AMathODE.UCPP` follows `Adam/AMathODE.HC`. It provides the
mass and spring queues, force calculation, the adaptive Cash–Karp
integrator, and the simulation budget used by the window manager.
`Adam/Gr/GrScrn.UCPP` visits task ODE queues after the window pass, as
in `GrUpdateTaskODEs` and `WinMgrTask` in the reference.
`Adam/AMathODE.UHPP` checks the sizes and offsets of the records from
`Kernel/KernelA.HH`. `Compiler/ODERecords.UCPP` publishes their HolyC
fields and callback signatures, including the original `CSpring.const`
name. `Adam/AMathODE.asm` adapts the public calls and the worker entry
to the HolyC stack ABI.

Adam compiles the unchanged `Adam/AMathODE.HC` before starting graphics.
The original functions and Cash–Karp coefficients are inherited by HolyC
tasks. The source owns `ode_alloced_factor`. `Adam/MakeAdam.UCPP` passes its
address to the native `ODEsUpdateCpp` and `GrUpdateTasks`, so the solver and
the window manager use the same budget that HolyC reads and updates.

Adam checks the argument counts and stack cleanup of all 28 functions in
`Adam/AMathODE.HC`. The compiler module carries 27 native adapters, as it
does for Adam's other math functions. The kernel keeps `LowPass1` for
`GrUpdateTasks` and the sound file routines. The HolyC definitions supply
the defaults, visibility, source links, line tables and `Math/ODE` help
index. Startup restores the compiled addresses if a later file fails.
Once graphics startup succeeds, `MakeAdam` publishes the same `ODEsUpdate`
entry for `GrUpdateTaskODEs` that HolyC tasks inherit. The empty queue path
clears both the task's elapsed time and `sys_task_being_scrn_updated`.

`MassFind`, `SpringFind` and `MassOrSpringFind` compare squared distances.
The two loops in `Adam/AMathODE.asm` keep each midpoint and coordinate
difference in the x87 register through the square. The stock compiler
stores the running sum as F64 after each axis. Equal distances keep the
first node, with masses visited before springs. Rounding at the earlier
subtraction can select a different node. The solver also calls
`Kernel/KMathA.HC::SYS_POW` with the base in RDX and exponent in RAX.

`ODENew` reads its step and both limits from the power table used by
`Compiler/Lex.HC`. C++ rounds the literals `1e-64` and `1e32` differently.
The heap hooks see `ODENew` allocate the control record, zeroed state
and working array in that order. `ODEState2Internal` counts six more
values per mass, stores the new count before allocating the array on
`mem_task` and publishes the new base before freeing the old array.
It initially points both mass buffers at the same record. When the caller also passes a shared
buffer to `ODECallDerivative`, clearing acceleration before copying
velocity affects the result.

The step loops in `AMathODE.asm` keep products in ST0 until each store
observed in the stock code. Cash–Karp rounds each partial sum except the
last, which feeds the step multiplication. The first stage rounds
`ODEb21*h` before multiplying by the derivative. The coefficients in
`AMathODE.UCPP` follow the decimal conversion in `Compiler/Lex.HC`.
In particular, stock `0.25` is one binary64 step above an exact quarter.
This affects both the error estimate and the exponent used on a retry.
The solver calls the x87 vector operations in `Kernel/KMathA.asm` for
spring forces, drag, mass division and acceleration limits.
`AMathODE.asm::ODESpringForce` rounds displacement, force and scale
separately. In `Adam/AMathODE.HC::ODECalcSprings`, the two comparisons
of the stored force with zero differ. The tension test uses a floating
comparison. The compression test checks the sign bit, following
`Compiler/OptLib.HC::OptFixupBinaryOp1` for a loaded `F64` less than zero.
With negative displacement and zero stiffness, a spring retains negative
zero unless `SSF_NO_COMPRESSION` clears it.

`ODEMPWake` stores the worker list on the caller's heap before it spawns
one task per CPU. Each worker calls the derivative from `ODEMPTask`.
Only a normal return clears that CPU's bit in `mp_not_done_flags`.
`ODEMPSleep` waits for every bit to clear before suspending the workers.
An uncaught exception on a worker can therefore leave its caller waiting.
Bit 63 in `ode->flags` passes through unchanged.

The Cash–Karp output and error loops read the six saved slope pointers
directly. The output uses slopes 1, 3, 4 and 6. The error estimate also
uses slope 5. `ODERK5OneStep` saves the output and error buffers before
its retry loop. It reads the count, scale and tolerance after the
derivatives return. `ODEMaxError` rounds each absolute ratio to binary64
before comparing it with the running maximum on the x87 stack.
`ODERK5Shrink` computes the smaller step for a rejected trial.

The Euler, RK4 and Cash–Karp entries call `ODECallDerivative` with the
current HolyC frame. A slope can inspect the whole path back through
`ODERK5OneStep`, `ODEsUpdate` and `GrUpdateTaskODEs`. A throw during
`ODEsUpdate` leaves `ODEF_BUSY` set and skips the time adjustment and
worker suspension, as in `Adam/AMathODE.HC`. A caller recovering from
that exception must account for the busy flag before calling `ODEPause`
or `ODEDel`.

`ODEOneStep` reads the step size, state, derivative and count after the
callback. RK4 saves its count and four scratch pointers before the first
call. It uses the initial slope in `tmp3` after writing the derivative
to `DstateDt`. Cash–Karp saves the buffers and step size once, then
reads the current time at each of its five calls. `ODEsUpdate` uses RK5.

The DVD image includes Terry A. Davis's original
`Demo/Templates/ODE1.HC` and `Doc/ODE.DD` from the pinned tree.
It also includes his unmodified `Demo/Games/MassSpring.HC`
(blob `b0f31be728c007807330e42f388c53424e67be6b`).
With `make test-mass-spring`, the guest receives two left clicks and a
right-button drag. The test checks the spring's endpoints and rest
length, reads the masses moving together and finds the red spring in
the VGA image. Enter rebuilds empty queues and Escape restores the
original draw callback. The same inputs run on the stock DVD with
`build/Linux/TestBoot --mass-spring-reference qemu-system-x86_64 TOS_Distro.ISO build/mass-spring-stock`.

The kernel C++ build uses `-Oz` to preserve the DVD loader's
`0x96600` memory boundary. The separate compiler module keeps its
existing optimization settings. In `Kernel/BlkDev/DskCFile.UCPP`,
`FBlkWrite` computes the signed FAT32 stream block count by quotient
and remainder to avoid a compiler runtime dependency on 128-bit
division. The block count and write bounds remain the same.

`Kernel/KUtils.asm` shares return sequences for fixed calls with up to
twelve arguments outside the drawing loops. An unsigned byte result enters
at `MOVZX EAX,AL` before the common register restores. The final `RET`
removes eight bytes per fixed HolyC argument. Variadic print calls share
the zero-argument return so their callers still remove the arguments, as
in `Compiler/OptPass789A.HC::IC_LEAVE`. Each adapter retains its own call
to C++ and return address. This saves space in the two IDE test kernels
without changing the DVD loader address or the packed export format.

Nearby `HOLYC_CPP` wrappers and command callbacks use `HC_ADAPTER_RETURN`
to share the final jump to the same cleanup routine. NASM uses a
two-byte jump when the direct branch lies within 126 bytes of its
start in the same section. Each short jump leads to a direct branch,
so the wrappers never form a chain. The call to C++ stays in the
original wrapper.

`HC_INVOKE_ENTRY` moves the return address above the HolyC arguments
and jumps to the callee. The caller address still belongs to the
command, as required by `Kernel/KDbg.HC::Caller` and
`Kernel/KExcept.HC::SysTry`. For a variadic call the command restores
RSP from RBX. Calls to `_MALLOC` and `_FREE` skip the three-byte
restore because heap hooks can overwrite RBX. NASM checks the size
of that instruction. The `Spawn`, `SpawnQue`, `JobQue` and
`ClusBlkWrite` map checks include the last instruction of each
callback.

For kernel commands with zero through four arguments, two argument
registers remain available for `CExeFrame`. The corresponding
`HC_COMMAND_ENTRY` in `Kernel/KernelA.inc` passes RBP and the address
of the command's own `.execute` callback. The callback follows a
five-byte call to C++ and a five-byte near jump to the shared return.
NASM checks that distance at assembly time. Commands that borrow
another callback still pass its address explicitly.

With five or six fixed arguments, the shared entry puts both words of
`CExeFrame` on the stack. The variadic entries pass the count and
original argument vector before the frame. `HC_JOIN_1` prepares the
four stack arguments for `StrPrintJoin`. The named formatter still owns
the call and return site.

For example, `FileReadHC` calls `HC_COMMAND_3`, which loads the three
HolyC arguments, puts RBP in RCX and the callback address in R8.
The call at offset five in `FileReadHC` reaches `FileReadGuestCpp`.
`Linux/Fixtures/PrivateMapProbe.HC` follows the relative displacement
and checks the name, file, source line and editor link.

## File search and replacement

`Adam/Opt/Utils/Find.UCPP` follows Terry A. Davis's `Find.HC`.
`Find` uses the directory masks and option list shared by Adam's file
utilities. It reads documents as plain text with tabs, reports the first
match on each text entry in search mode, and retains the per-match menu
and its replace, skip, edit and abort actions. `FileOcc` restores
the caller's silent mode after a caught exception. While output is silent,
`FindFile` counts matches without constructing match links or formatting
their lines. An empty needle returns
zero before traversal so it cannot advance past the end of a text entry.

The DVD adds UnholyC++ examples to Terry A. Davis's `Doc/FileUtils.DD`.
It includes the original `Demo/PhoneNumWords.HC`,
`Demo/DolDoc/UnusedDefine.HC`, `Demo/WordSearch.HC`, and the three
`Apps/Vocabulary` sources by Terry A. Davis from the pinned tree.
`Adam/AutoComplete/ACFill.UCPP` shares the two-block dictionary read
between `ACDDefGet` and `ACDDefsGet` from `ACFill.HC`. A numbered lookup
copies the selected field directly. A full lookup retains the original
word marker and all fields up to the next word.
`Adam/Opt/Utils/FindWiz.UCPP` translates `Find.HC::FindWiz`. Ctrl+Shift+F
opens its `CFind` form using the current document's search settings, then
opens the file manager's directory picker. Accepting the directory starts
`Find` in a separate terminal with the chosen mask and options. The rewrite
quotes the chosen directory in the generated HolyC command. `make test-doc-find`
drives the wizard from the keyboard and checks its output. To exercise the same
flow on TempleOS, use `build/Linux/TestBoot --find-wizard-reference qemu-system-x86_64 /path/to/TOS_Distro.ISO`.

## DolDoc file utilities

`Adam/Opt/Utils/DocUtils.UCPP` follows Terry A. Davis's `DocUtils.HC`.
`CursorRem` removes ASCII 5 cursor markers from text files.
`Collapse` sets or clears the collapse flag on DolDoc trees. Both
commands write the original directory timestamp with the file data.
TempleOS restores it with a separate `Touch` call.

`DocOpt` removes redundant link targets, eligible `.Z` suffixes, and
duplicate formatting entries. It reads the current
`doldoc.type_flags_chk_dup` mask that `Adam/DolDoc/DocInit.UCPP`
initializes from the command types in `Adam/DolDoc/DocInit.HC`.

## String file utilities

`Kernel/BlkDev/DskFind.HC::FilesFind` can raise `'Drv'` while opening
the directory context. File utilities pass that exception to the caller.
The search, conversion and reporting commands call `FilesFind` through
their HolyC entry points. `CopyTree`, `Words`, `Merge`, `GR2MV`, `GR2BMPLst` and
`ISO9660ISO` already own a directory context, document, list, bitmap or
path when they search.
Most use `Adam/ABlkDev/ADskA.UCPP::FileUtilityFind` to release that
storage before rethrowing. `GR2MV` keeps one cleanup record from the
flag scan through the final write. Both searches in `Merge` show the
same stack. Its date warning starts with `&Merge`.

`Who`, `GodInit`, `Find` and `Merge` reject recognized flags outside
their own masks. Other commands pass unsupported bits to `FilesFind`.
For example, `SU` passes `+p` through. This distinction determines where
`'FUF'` starts the stack trace. The four shortcuts in `HomeWrappers.HC`
reach the same check in `Find`.

[FlagCallers.HC](../Linux/Fixtures/FlagCallers.HC) checks the saved
callers against the live stack in 54 flag cases and 24 drive and lookup
cases. They include a compressed entry below a directory, where both
calls to `Size1` or `SizeRep1` must still be visible. Run
`make test-home-default-tools` after building the DVD or
`make run-vmware-doc` for the paired comparison with TempleOS.

[UtilityCallers.HC](../Linux/Fixtures/UtilityCallers.HC) runs 39 cases on a
private RAM disk. It checks an unsupported filesystem, then a missing
directory or file. `test-directory-reports` compares the results, drive,
exception tags and all 129 messages with Terry A. Davis's DVD, including
the four callers and the DolDoc color commands. The `S2T` case checks the
nested `SU` call. `FileOcc` runs silently.

`test-tour-search`, `test-tour-masks` and `test-tour-filter` run Terry A.
Davis's `Misc/Tour/Tour7.IN` through `Tour9.IN` from the tour menu. The
DVD includes native and supplemental files, so the tests check the
effect of narrowing the search and the filenames removed by the Print
exclusion. The filter test checks the order of the Bible passages and
waits for the terminal's input filter to accept Escape. It verifies that
the editor cleared the filter before confirming the final prompt.
`Misc/Tour/Tour.IN::TourPut` draws the button before `TourPutTask` takes
focus. The tests send Space once that task has selected the button.
`FindMaskProbe.HC` checks drive errors, flag precedence and preservation
of the working directory. `test-bmp-codecs` checks `GR2BMPLst` separately
because stock TempleOS loads `FileBMP.HC` on demand.

`Adam/Opt/Utils/StrUtils.UCPP` follows Terry A. Davis's `StrUtils.HC`.
`Sort` orders complete line groups by their first text entry and leaves
the final incomplete group outside the sort. It reads the input before
dividing by the group size. An invalid drive raises `'Drv'` even if the
size is zero. With a readable input, a zero size raises `'DivZero'`.
A negative size and no text entries produce an empty output. With a
negative size and at least one text entry, the reference loop never
advances `i`. The port returns zero without overwriting the file.
`Words` uses the `char_bmp_alpha` symbol as its default bitmap and
appends its results to the current document. `LongLines`, `SU`, and `S2T` use the
reference file masks and preserve the original defaults for recursion.

`Kernel/StrB.UCPP` sizes `ScaleIndent` for the tabs and spaces it
actually emits. A negative scaled width emits no tabs and keeps the
reference's low-three-bit space count. Including a negative tab count
in the allocation could leave it too small for the copied text.

## Adam task reporting

`Adam/TaskRep.UCPP` follows Terry A. Davis's `Adam/TaskRep.HC`. The
desktop keeps the original public `TaskRep` and private `TaskRepTask`
records. Their entries in `Adam/TaskRep.asm` use the HolyC stack ABI.
The report disables interrupts while it visits each CPU's Seth task and
recurses over the child lists. Each child list ends at the address of the
parent's `next_child_task` field minus the offset of `next_sibling_task`.
The two lines per task retain the original DolDoc macro, title, flags,
allocation count and indentation.

`Kernel/MultiProc.UCPP` initializes the CPU-record pointer and
active CPU count for core zero. `Kernel/KLoad.UCPP` exports both public
names and their reference system-symbol names. The compiler resolves
their typed global aliases through the kernel export table. Typed
`Raw` and `IsRaw` declarations and `DOCF_NO_CURSOR` allow a guest to
capture the original report with its DolDoc formatting intact.
The public `Kill` API executes the command generated by the original
report, preserves protected tasks, and uses the existing scheduler's
task-deletion path. `make test-task-report` checks processor headings with
one and four vCPUs, clicks the original DolDoc Kill macro for a sleeping
child, and verifies that the task is deleted and disappears from the next
report.

## Adam source namespace

`Adam/MakeAdam.UCPP` compiles the original `AExts.HC`, `AMath.HC`, `Training.HC`,
`AMem.HC`, `TaskRep.HC`, and `AMathODE.HC` before calling the graphics
startup in `Adam/Gr/MakeGr.UCPP`. The first five use the compressed names
that `Demo/AcctExample/TOS/TOSDistro.HC` copies into its debug project.
`AdamSourceLoad` reads each file once. Before `RLf_DOC`, it passes the
same bytes it checked to `Compiler/CMain.UCPP::ExeIncludeRetained`.
The compiler sets the two warning options from `StartOS.HC` after
inheriting the enclosing options. It pushes the buffer with
`LexIncludeStr`, following `Compiler/Lex.HC::KW_INCLUDE`. The include has
the absolute name and the stored `.Z` suffix. If the parser reads past
the end of a broken include, `Fix` still points to line two of the
enclosing command. The lexer frees the buffer on return or error.

The graphics includes follow `Adam/Gr/MakeGr.HC`. Before compiling the
next file, Adam checks each function's arguments and stack cleanup.
It binds native entries only for files matching the build inputs in
`Adam/MakeAdam.asm` and the graphics initializers. If the user changes
a file on the boot drive, later HolyC calls keep the compiled body.
The window manager uses the selected `ODEsUpdate` and `DrawStdMs`
entries. `GrInitStart` still binds older modules that supplied no saved
entry. An edited file must retain the ABI that native callers use.

`make test-compiler-failures-adam` edits five Adam files and fifteen
graphics files on a private DVD. It checks calls from a later include,
the window manager callbacks, bitmap fallbacks and the edited menus.
The test kernel reports the elapsed TSC ticks for `MakeAdam` on its
serial log. This interval excludes the initial load of Compiler.BIN.

Adam owns the JIT functions and typed symbols. During startup the compiler
builds two private tables for the includes and headers. If an include fails,
Adam restores the palette and graphics contexts and frees both tables and
the generated code. The desktop stays closed.

`AdamPublish` joins the successful includes, header types and loader
symbols in that order in each bucket. The original 1,024-bucket table
stays at the same address for the idle and Seth tasks. Its next pointer
leads to `cmp.asm_hash`, as in `Compiler/AsmInit.HC::AsmHashLoad`.

[StartOS.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/StartOS.HC)
calls `HashTablePurge` after the headers. The native build defers that
call until the last graphics include passes its checks so the original
loader table survives a failed include. As in `Kernel/KHashB.HC`, each
function or global displaces one older export of the same name.
`MakeHome.UCPP` removes its temporary labels after binding the ten
declarations and keeps the distinct assembly aliases. The original
module patch records still describe the loader's relocation addresses.

A compiler namespace created later can use the typed entry in Adam
when the raw export has gone. A late call accepts an assembly label or
the executable address of a bound function. `HashVal` itself still
returns the declaration for an unresolved `extern`.

All 27 files that `MakeAdam` and `MakeGr` read through `AdamSourceLoad`
use the linked HolyC parser. The compiler installs typed headers before
`Adam/AExts.HC`. `AdamExterns` removes forward declarations that would
hide a bound definition. A plain `extern` in `GrExt.HC` can also bind
directly to a kernel export. Once all the files compile, `AdamJoinHeaders`
removes the older header or bound extern when a source definition
has taken its place. Rollback uses the compiled function's line table
to distinguish its code from a borrowed address.

The Home task can still look up both definitions of `DrawIt` and
`MakeAll`. Adam also keeps the two declarations of `winmgr` and the
earlier values of `BOOT_DIR`, `KERNEL_BIN_C` and `MODULE_SIZE`.
`UtilityCallers.HC` checks the repeated names in Adam's table and
rejects a raw export that shadows a typed function or global.
`Kernel/BlkDev/DskDrv.HC` defines `blkdev_text_attr` and `drv_text_attr`
without publishing declarations in `KernelC.HH`. Both remain loader
exports. The test reads the two arrays and checks `DrvTextAttrGet`
against their entries for the current drive.

`Adam/WinRegistry.UCPP` places the public definition of `winmgr` from
`Adam/Win.HC` ahead of the private extern in `Adam/AExts.HC`. Both point
to the same storage. The public definition has zero flags. The private
record keeps `GVF_ALIAS | GVF_EXTERN` and `HTF_UNRESOLVED`. The `MN:` links for the
window routines open the corresponding definitions in `Win.HC`,
`WinMgr.HC` and `AMouse.HC` under `Adam`.

When no window accepts focus, `WinFocus` still calls `WinToTop` with a
null task. That call updates the current window's derived geometry. The
focus test in `Linux/Fixtures/WinFocusProbe.HC` checks that path, restores
the focus permissions and verifies the return values of both focus calls.

`Kernel/KTask.HC::ExeCmdLine` keeps a statement's machine code when
`CCF_HAS_MISC_DATA` is set, even with `CCF_JUST_LOAD`. A single parse
can read function bodies containing strings before reaching the next
statement. This leaves the flag set for `GrInit2;` and the assignment
to `gr.fp_draw_ms`. Adam tracks the allocations before the statement
runs so it can release them if startup fails. The private compiler
trampoline takes a second stack argument for this list. The public
`ExeCmdLine` still takes one argument and `CCmpCtrl` keeps its layout.

The private command loop passes the same list to the statement parser.
Each top-level assembly block has its own allocation unless `ORG`
specifies a destination. Inline assembly shares its enclosing function's
allocation. `Compiler/CMain.HC::CmpFixUpJITAsm` publishes immediate
exports with source links. Their typed `_extern` declarations carry
the help indexes. The kernel supplies the typed text functions during
early startup and leaves the four `_TEXT_*` labels to `Gr/GrTextBase.HC`.
The boot test checks that all nine assembly labels point into the two
retained blocks and that the typed functions use those addresses.

[`AdamSourceRecords.HC`](../Linux/Fixtures/AdamSourceRecords.HC)
checks the two `fp_hndlr` declarations in `Training.HC` and the last
source line of `ODEMPTask`. As in `Compiler/PrsStmt.HC::PrsFunJoin`,
the callback signatures carry the enclosing declaration's source
link and help index, with `UndefinedExtern` as their entry point.
The loop in `ODEMPTask` runs forever. `Compiler/OptPass789A.HC`
records its closing line at the end of the code. Both the stock DVD
and the rewrite printed `Adam records 1 344 11 1 DONE` under QEMU.
The boot test also checks the final line of `SpriteSideBarTask2` and
the declaration lines of the eight `fp_plot` parameters in `GrMath.HC`
and four callback fields in `GrGlbls.HC`. A callback declared on a
continuation line links to that line, even when its parent function
starts on the previous line.

`Gr/GrInitA.asm` stores the original `GrInitA.HC` in `Compiler.BIN`.
When the installed bytes match, Adam keeps the HolyC declaration and
line table and calls `GrInit1Cpp` to register both sprite lists.
An edited file runs its own top-level statements and retains its
`GrInit1` entry. The startup test throws after creating both lists
and checks that Adam removes the failed namespace.

As in [MakeGr.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Adam/Gr/MakeGr.HC),
`Gr/Gr.HH` supplies the sprite and mesh classes before `Gr/GrExt.HC`
declares its five functions. Adam reads the original definitions and
the `sprite_elem_base_sizes` array in `SpriteNew.HC`. A compiler table
built without these includes still needs the translated records from
`Compiler/AdamRecords.UCPP` and `Compiler/RuntimeHeaders.UCPP`.

`Gr/GrBitMap.asm` adapts the four arguments to
`GrBitMap4ToBitMap8`, and `Gr/SpriteEd.asm` adapts the nine arguments to
`SpriteSetSettings`, including the `_thick` output. `Gr/GrGlbls.HC`
declares `CGrGlbls` and publishes the graphics and text dimensions.
The two `HashPublic` calls publish the existing `GR_WIDTH` and `GR_HEIGHT`
definitions. TempleOS restores their `KernelA.HH` links when it reads
`Kernel.MAP`. The native map covers code, so `AdamGrGlobals` saves the
declaration links across the include and restores them on return.
The original file derives `TEXT_ROWS` and `TEXT_COLS`
from the live text state. Adam binds the source declaration of `gr` to
`Gr/GrGlbls.UCPP::gr` before later includes can use it. This preserves
direct native loads and the VGA assembly offsets. The AOT compiler builds
a temporary alias that borrows the original class members and links
`gr` through the kernel export.
The native bootstrap owns the compiled top-level statements that keep
string literals, and releases them along with the private tables if
startup fails.

The original `Gr/GrTextBase.HC` assembles the four `_TEXT_*` labels
against the live `gr.text_base` member. Their typed aliases keep the
assembled entry points. Adam binds `TextPrint`, `TextBorder` and
`TextRect` to native code before it loads `GrAsm.HC`. The caller cleans
up the variable argument list for `TextPrint`. The compiler resolves typed
global member addresses in JIT assembly and for data in an AOT module.
External AOT relocations still use the original patch format, which
has no field for an imported member offset. The native rectangle fill
combines consecutive full rows. For partial rows it uses the same
`REP STOSD` as `Kernel/KUtils.HC::_MEMSET_U32`. This keeps a fill
starting on an odd column aligned to the size of a text cell.

The original `Gr/GrAsm.HC` assembles the scanline copy and flush,
four-plane packing, window coverage, and foreground glyph routines during
Adam startup. The five `_extern` declarations bind to labels in its retained
machine code. Guest calls use the original HolyC stack conventions. The
native renderer uses `Gr/GrAsm.asm` and `Gr/GrScrn.UCPP` for its optimized
packing and batched VGA writes. `Gr/GrPalette.HC` publishes the source-owned
arrays and the signatures for the native DAC routines. `GrPaletteInit`
loads the ten rainbow names from writable kernel data through
`DefineLstLoadCpp`. The sprite menu initializers in `SpriteEd.asm`
and `SpriteBitMap.asm` call `DefineLstLoad` on the guest stack.
All three keep the double terminator and index the original literal.
For each of these three files Adam compares the installed source with
the bytes in `Compiler.BIN`. A change leaves the top-level statements
and all function bodies in that file under HolyC control.

`Gr/GrDC.HC` follows the palette and supplies device contexts, transforms
and GR file routines. The AOT compiler can use
the original `GR_FILE_MAX` definition. Adam compiles `Gr/GrInitB.HC` next
and retains its definitions and line tables. `GrInitB.asm` includes the
build's source bytes in `Compiler.BIN`. When the installed file matches,
`GrInitPrepareNative` selects `GrInit2Cpp` and `GrSetUpTablesCpp`. Editing
the installed file makes both tasks run its HolyC routines. The original
`GrInitPrepare` entry also accepts older compiler modules.

As in `Adam/Gr/MakeGr.HC`, Adam initializes the palette, six screen
contexts and sprite hash before loading the math, screen and bitmap
sources. It discards the initialized graphics state if any
intervening source fails to load. For the original source, HolyC calls
to `GrSetUpTables`, `WinZBufFill`, `WinZBufUpdate` and `GrInit2` enter
the same implementations through `GrInitB.asm`. A direct `GrInit2` uses
the calling task's sprite list and allocation exceptions. The boot path
checks the expected 30 entries and can unwind before a handler exists.

`Compiler/CMisc.UCPP` implements `Option` and `GetOption` on the active
compiler context. `OPTf_NO_REG_VAR` disables automatic local-register
and expression-stack register selection in the current backend. Other
option bits are stored, but not all their reference effects are implemented.
`Kernel/KHashB.UCPP` implements the same-table purge of superseded raw
exports and invalid entries without modifying inherited tables.

`Kernel/KLoadExports.UCPP` exports the live `rev_bits_table` and
`set_bits_table` pointer slots declared in `Kernel/KernelC.HH`.
`Compiler/KernelRecords.UCPP` registers them as `U8 *` globals for the
native compiler. The original `Adam/Gr/GrAsm.HC` loads `rev_bits_table`
through its address when converting bitmap rows for VGA output.

`Kernel/KernelC.UHPP` follows the order of Terry A. Davis's
`Kernel/KernelC.HH`. It declares the native counterparts of the 441
routines and 58 globals. `KernelB.UHPP` includes it so existing kernel
callers and inline helpers use the shared signatures. A caller that
needs only those signatures can include `KernelC.UHPP` directly.

The native signatures make argument arrays and caller frames explicit.
For instance, `PrintErrCpp` takes the format, argument count, argument
array and frame. The HolyC declaration remains variadic. Assembly labels
such as `_HASH_ADD_AFTER` provide addresses for the export table and
expect the HolyC stack layout. The PCI service words use their assembly
labels, as specified by the two `_extern` declarations in `KernelC.HH`.
[VerifyKernelC.hpp](../Linux/Bootstrap/VerifyKernelC.hpp) compares the
names and order in both headers on the DVD. It does not compare types.

`Compiler/RuntimeHeaders.UCPP`
registers `HashSrcFileSet`, `HashDel`, and `ProgressBarsRst` with the
types and defaults in `KernelC.HH`. `KernelCProbe.HC` checks the same
behavior through JIT calls using these declarations and through a compiled
module with explicit imports.
The compiler record exposes the four fields from `class_dol_offset` through
`cur_help_idx` in `KernelA.HH::CCmpCtrl`, with their original offsets.
`ProgressResetProbe.HC` checks the inherited callback, a missing callback,
and a task-local override that can throw.
The probe also checks the sizes and field offsets of `CHashExport` and
`CHashImport`, which inherit the `CHashSrcSym` metadata from `KernelA.HH`.

`Kernel/KHashB.UCPP` adds `HashLstAdd` and `HashDefineLstAdd` from the
original kernel. Each name receives its zero-based index in `user_data0`.
An `@` alias shares the preceding index, and a leading alias receives
`-1`. The original `Adam/Gr/GrInitB.HC` uses the define-list entry point
to build its sprite hash table.

## Document trees

`Adam/DolDoc/DocInit.UCPP` publishes `ST_DOC_CMDS`, `ST_DOC_FLAGS`, and
`ST_LINK_TYPES` in Adam's symbol table in the order and byte encoding of
`Adam/DolDoc/DocInit.HC`. Child tasks inherit the definitions.
`DocInit` stores the result of `HashTableNew(512)` in `doldoc.hash`
before it inserts the first command. The three calls to `HashDefineLstAdd`
add the command names, flags and the calling task's `ST_COLORS` list.
Aliases retain the previous index. Each entry reaches `CAlloc` and
`StrNew` from `HashLstAdd` on the guest stack. The initializer clears
both default flag arrays after adding the colors. If the command or flag
count is wrong, `DocHashDel` clears the DolDoc type bits before cleanup.
The system destructor would treat a command as an export and a color
as a string definition.

With the stock lists, `DefineLinks.HC` checks 391 allocation and free
events during a second `DocInit`. It observes which table and text
flags the callbacks see, follows all 121 hash entries and checks who
reads each of the 58 identifiers and frees the compiler state.

`DocInit` parses the 17 commands in `doc_defaults` with `Lex` and
`PrsDocFlags` through their HolyC entry points. It turns off macro
lookup while reading the defaults. The underline bits stay in
`dft_type_flags` after the formatting bits are cleared from
`dft_de_flags`. The form mask includes tagged commands other than text
and also includes the hex editor. `EdLineDown` reads the live
`type_flags_nontag_invis` mask for zero-width entries at the target
column.

`Linux/Fixtures/DocInitProbe.HC` checks the hash lookup counts,
both arrays, the form mask, color alias serialization and Shift+Down
selection before and after changing the invisible entry mask.

Markup parsing and serialization read the exported `doldoc` default
flag arrays. Document serialization and clipboard copies use its
`type_flags_data` bitmap, and form navigation uses `type_flags_form`.
List labels are allocated on the document's memory task heap.
The document callback fixtures check modified classifications,
save/reopen on a RAM drive, and cross-task list label ownership.

`Adam/DolDoc/DocTree.UCPP` follows the reference tree paths and relative
indent records. It finds existing branches, creates nested missing branches,
rewrites and appends formatted text, and reads and writes the DolDoc files
through the ordinary filesystem. `DocTreeFind` and `DocTreeMake` copy
the path and call `StrFirstRem` on the copy. Each call consumes one
separator. A second trailing slash leaves a remainder after the last
name. `DocTreeMake` keeps another copy of the suffix to insert.

`DocTreeMake` prints missing branches at the parent’s closing indent or
the document head. The new entries inherit that position, the indent and
the document’s text color. As in `Adam/DolDoc/DocTree.HC`, an existing
heading without an indent pair makes the lookup fail. The writers still
insert text at the selected cursor and return false. In plain text mode
the commands print literally and the closing command returns a null cursor.
The native code stops there to avoid using that cursor for another insertion.

`DocClipBoard.UCPP` calls `DocEntryCopy` and `DocEntryDel` on inclusive
ranges. It skips data entries during a copy and keeps the document
sentinel during a cut. The tree writers format the new text before
locking the document. They release the lock and free their text after
a successful write. A write exception leaves both with the caller.

[ExeDoc](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Adam/DolDoc/DocTree.HC#L192)
locks the source and queues the compiler. It attaches the document at
depth zero above the temporary file at depth minus one. When the lexer
reads through the end, [LexFilePop](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/Lex.HC#L11)
releases the source. The final statement can already see the temporary
file. A document with no source entries supplies an empty byte buffer
instead and stays with its caller.

On `Break` or `Compiler`, `ExeDoc` unlinks the compiler without deleting
it and releases a lock it acquired on any surviving source. A different
tag leaves the compiler in the task queue and the surviving document
locked for the outer handler. `DocTreeExe` holds the original tree lock
while it runs a copy. Its caller can inspect that lock after a throw.
The tree and mount callers dispose of their own temporary documents
only when the lexer has left them alive.
The `ExeDoc` and `DocTreeExe` links open those implementations. Their
`Cpp` and `HC` links open the C++ and assembly adapters respectively.

`Adam/DolDoc/DocClipBoard.UCPP` also implements Terry A. Davis's shared
`sys_clip_doc`. Startup creates it after Adam's source files load, following
the order in `Adam/MakeAdam.HC`. The boot test checks the empty document and
accounts for its three heap allocations. Copy and cut remove the selection
bit and omit data, hex,
and checkbox entries from the clipboard. Paste copies the document entries
at the cursor or sends the copied tags through the data field's key input.
`DocNew.UCPP` resets the clipboard's entries, binary data, undo queue, and
cursor. `DocChar.UCPP` splits text at selection boundaries, and
`DocPutKey.UCPP` dispatches the clipboard shortcuts. A failed copy keeps
the previous clipboard contents and leaves the selection intact.

`make test-doc-clipboard` exercises selection and clipboard shortcuts in
QEMU and runs the unchanged `Demo/RevFileDemo/Rev.HC` from the pinned tree.
The demo uses `EdLineDown`, `ClipCut`, and `ClipPaste` to reverse the order
of the lines in William Cullen Bryant's *To a Waterfowl*. The original demo
and its input are stored byte for byte, and the ISO packages the poem at
the `.DD.Z` path the demo opens.

## Registry

`Adam/ARegistry.UCPP` follows `Adam/ARegistry.HC` for the cached
`~/Registry.HC.Z` document, branch defaults, execution, counts, writes, and
appends. At boot, Adam calls `RegInit` in `StartOS.UCPP`. The private HolyC
function `RegCache` returns false on a miss and reads the document into the
calling task's heap with output silenced. Later calls return true. Code
that temporarily replaces the cache must restore it before the task exits.

`RegInit` runs the Adam branch again after updating a mismatched version.
The HolyC entry propagates branch exceptions. The startup caller checks
the status and resulting version. The guest stores both F64 version values
as their 64-bit representations on the C++ side. `CmpAdamSourceLinks` maps
27 functions, globals, and defines to Terry A. Davis's declarations and
help categories in `Adam/ARegistry.HC` and `Adam/InsReg.HC`.

As in Terry A. Davis's `Adam/ARegistry.HC`, the task calling `RegDft`
owns the document through insertion, execution of an Adam default and
the write to disk. On Adam itself the default runs through `ExePrint`.
Other tasks call `Adam` while they still hold the document lock. Code
dispatched this way must avoid waiting for the same lock. An exception
that escapes the branch skips the unlock.

`RegCnt` reads the current registry without loading it. It calls
`DocTreeFind` and counts from the opening indent through the closing
indent. An empty branch counts as two. A missing branch, an unmatched
indent or a null registry returns zero. `RegWrite` and `RegAppend` pass
the original format and argument list to the DolDoc tree writers.

Source links for `RegCache`, `RegInit` and `DocTreeFind` open the cache
loader, startup routine and branch search. The corresponding `HC` names
open the assembly entries. [RegistryFrames.HC](../Linux/Fixtures/RegistryFrames.HC)
uses heap callbacks to check the branch operations on a private document.

## Once startup

`Adam/ARegistry.UCPP` follows the `AOnce`, `Once`, drive variants, flush
functions, and `OnceExe` in `Adam/ARegistry.HC`. The drive variants
format the text before changing the drive letter. They free the text
and restore the letter after `RegAppend` returns. A throw leaves the
temporary drive selected. `OnceExe` runs the Adam branch through
Adam's job queue before running the user branch in the caller. When a
user entry throws, it clears both branches, sets both run-level bits,
and propagates the same exception to the caller.

`HomeSys.UCPP` queues `Cd;#include "Once";` after tiling the user
terminals when a Once script exists. As in `HomeSys.HC`, this goes
through `XTalk` in `Kernel/Job.UCPP`. `Kernel/KeyDev.UCPP` forwards the
input filter's output as key messages to the terminal, where HolyC
compiles and executes the command. Adam posts the input without waiting
and can service the resulting job as soon as it enters server mode.
The startup lookup uses the first terminal's directory and the same
file search as the compiler, preserving Adam's working directory.
The native stock startup test DVD includes Terry A. Davis's original
`Once.HC` at the root and all thirteen `Misc/Tour/*.IN` files. The live
DVD prompt and the tour entry menu run through the original scripts.
The first chapter runs through the help pane and modifier-key holds.
`test-tour-programs` follows `Tour3.IN` through the editor and F5.
`test-tour-macros` runs `Tour4.IN` from the DVD. It creates two entries
in the personal menu, runs CastleFrankenstein in the terminal and in a
separate task, then closes the menu without saving. The last chapter
starts `Misc/OSTestSuite.HC`. See [the suite checks](OSTestSuite.md)
for the limits of the continuous run.

`Compiler/CMain.UCPP` runs the compiled file before forwarding the caller's
arguments to its last declared function. `Compiler/CMisc.asm` bridges
the reference `_LAST_FUN` stack call to the current compiler module's
native code. It copies the argument slots in order and restores the
native frame after the HolyC function returns. The `2` entry points
propagate compiler and runtime exceptions.

`Kernel/Job.UCPP` follows `InStr`, `InFile`, `In`, and the `XTalk` variants
in `Kernel/Job.HC`. `InFile` carries the caller's current drive and
directory into the input filter before including the script. A call
from inside the filter executes there. `In` copies the text to Adam's
heap and sends the print and free commands through `InStr`. The filter
runs those commands in a nested compiler context before the calling
script continues. `InputJobProbe.HC` checks the compiler chain from a
keyboard device callback, the order of the keys and the filter's exit.

`ACFillIn` and `ACDFillin` pass the suffix through the public `In` entry.
The input-file command in `TermRightClickLink` calls `InFile` with the
selected path. The compiler imports the public macro commands for F2
and Shift-F2. These calls use the HolyC caller's frame even when
the keystroke originates in native editor code.

The native links for `In`, `InStr` and `InFile` open their HolyC entry
bodies in `Kernel/Job.UCPP`. As in `Kernel/Job.HC`, `InFile` keeps the
name from `ExtDft` until `InStr` returns. Both the filter and a nested
`InStr` call the public `ExePrint` in the loaded compiler. The compiler
import table holds that entry alongside its native functions. The
assembly adapters share the checks for a missing table or entry.
Their fixed System V signatures leave EAX free for the byte offset.
The variadic HolyC call passes the format, count and values on the stack.

`Kernel/SerialDev/Message.HC::InputFilterTask` catches a throw from
one request, deletes the job and continues with the next. The entry in
`Kernel/SerialDev/Message.asm` uses the same try frame as `JobRunOne`.
`Compiler/CMain.HC::ExePutS` and `ExePutS2` call the
compiler's public `CmpCtrlNew` and `CmpCtrlDel` entries. On a normal
return the heap logger sees the lexer file, the control record and
the formatted text released in that order.

The HolyC entry points for `TaskExe`, `TaskText` and `TaskMsg` follow
the allocation order in `Kernel/Job.HC`. Failure to allocate the job or
its source raises `OutMem`. If the source copy fails, the job's 128
bytes remain allocated. Native callers such as the keyboard driver
can still handle a failed post by checking the return value.
`JobHeapProbe.HC` tests these paths with a private heap in a single-CPU
guest. Both probes run in `make test-task-output`.

The native index sends `JobQueDel`, `TaskExe`, `TaskText`, `TaskMsg`
and `PostMsg` to their shared implementations in `Kernel/Job.UCPP`.
The `JobDel` and `Msg` links open the C++ routines. `PostMsgWait`
and `PostMsgWaitHC` open the same label in `Kernel/Job.asm`, where
the routine calls `PostMsg` and then `TaskWait` on the original
HolyC stack. The four `XTalk` links open the entry points
that serve HolyC callers. `DeathWait` opens the corresponding code in
`Kernel/KTask.UCPP`. The media test checks each destination.

In Terry A. Davis's `Kernel/Job.HC`, the heap logger sees `ACAlloc`
allocate the job and `AStrNew` copy the text. A negative message number
posts a second job for the key release through another call to
`TaskMsg`. The native commands keep those calls on the HolyC stack.
`XTalk` and `XTalkWait` give the input filter a command that prints and
frees a string on Adam's heap. If the servant rejects the command,
the string stays allocated as in the original. The internal C++ sender
can report failure and reclaims the string in that case.

[JobFrames.HC](../Linux/Fixtures/JobFrames.HC) checks the saved callers,
stack balance and release order in 60 cases. It uses a private
queue and reclaims the text after checking the rejected calls. When
`JobQueDel` removes two jobs, the heap logger sees `Free` twice per
job through `JobDel`, including the call with a null string. Another
case queues two requests for the same filter. The first throws. Both
must see `ExeCmdLine`, `ExePutS`, `ExePrint` and `InputFilterTask` as
callers, and the filter must unlink itself after the second job.
The parent then points to itself in both directions. The filter's
own two links still point at the parent when `Kernel/KTask.HC::TaskEnd`
calls `task_end_cb`. The callback checks all four links and the filter
flags before calling `Exit`.
Eleven message cases check 32 releases, keyboard description filtering,
parent lookup, zero-valued modifiers and empty output slots.
Eight dispatch cases call and throw through both the handler and the
message loop. Five more check the releases in `JobResScan`, `JobResGet`
and `JobRunOne` with `JOBf_FREE_ON_COMPLETE`. Eight cases cover the
job and format buffers in `Adam`, `AdamLog` and `AdamErr`, ordinary and
quiet throws, direct and pending breaks, and `PutExcept`. Four more
trace the first format buffer on errors in `DirNameAbs`, `StrScan`,
`Define` and `StrPrint`. On the startup DVD Adam runs the job queue
while a child makes these calls.

Four terminal cases trace `Spawn` from `User`, `PopUp` and `PopUpPrint`.
They also follow the input filter that `XTalk` starts for a formatted
command. The VMware document tests run before `MakeHome`. Both DVDs
load the original `UserStartUp` and `SrvStartUp` definitions from
`HomeSys.HC` for this test. Without `UserStartUp`, `UserCmdLine`
enters the debugger when it checks the display flag.

[HomeFrames.HC](../Linux/Fixtures/HomeFrames.HC) starts two tasks
with preset window bounds. It checks the terminal document, menu,
scrollbars and viewing angle controls and follows the calls through
the heap hooks. The installed test exercises the native Home entries.
The pre-Home VMware probes use the original definitions above.

Run `make test-task-output test-task-wait` or compare both
DVDs with `make run-vmware-doc`.

The DVD carries Terry A. Davis's original `Demo/InFile` scripts and
document from the pinned TempleOS tree. `make test-infile-demos` runs
the directory, popup, mouse, profiler, and editor examples in the
shell. The editor test changes two numbers in a RAM disk copy and
checks the saved opcode list, including the last two edits that wrap
to the beginning of the document. The popup test checks the three
numbered terminal results on the path that calls `TaskWait`.

`Adam/InFile.UCPP` follows the key, character, print, view, and mouse
procedures in `Adam/InFile.HC`. It sends accepted keys back through
`Msg` and uses the existing DolDoc menu for the wrong-key prompt.
`InGetChar` sizes its prompt for the caller's argument count so a long
list fits. It receives the HolyC inline `argv` without a fixed
argument, as does `InUntilChar`. `InSetMs` uses the graphics line
walker and the mouse state from `Kernel/SerialDev/Mouse.HC`.
The callback `InSetMsPlot` reads the button states in `in_plot_l` and
`in_plot_r`, calls `MsSet` and sleeps for the requested interval.
`Adam/InFile.asm` supplies the fixed and variable argument entries.
The module owns both button variables. They and the `wall` pointer from
`Adam/WallPaper.HC` use the original flags for scalar definitions.
`make test-task-output` exercises the callbacks and settings stack with
`DesktopHooks.HC`. The same file runs on the original DVD with
`--desktop-hooks-reference`.

In `Kernel/SerialDev/Keyboard.HC::ScanCode2KeyName`, printable keys and
control characters go through `Char2KeyName` before the special-key
switch. That order gives the Backspace key its full name. The C++ code
indexes the remaining names by the low byte of the scan code. The
compiler packs the strings into one buffer and the lookup needs no
pointer table. `DocScanCodeProbe.HC` checks all 29 cases and an unknown
code with and without modifiers.

`Kernel/KUtils.asm` exports TempleOS's locked bit assignment as
`_LBEQU` and returns the previous bit.

`Kernel/KLoad.UCPP` exports `SYS_BOOT_SRC` for the typed `U32 sys_boot_src`
alias used by `Once.HC`. Adam compiles Terry A. Davis's original
`Adam/Training.HC` and binds all nine functions to the HolyC stack
adapters in `Adam/Training.asm`. The source records keep their argument
defaults, visibility, help headings and line tables. For a native entry
point, `Kernel/FunSeg.UCPP` looks up the first address in the retained
HolyC table. Offsets within the adapter have no corresponding HolyC
line. A startup failure restores the compiled entry points before
discarding the private namespace.

The training and task settings routines live in `Compiler.BIN`.
AutoComplete calls the two key map families through `Kernel/KExts.asm`.
For a key description, `KeyMapKeyPrint` calls `KeyMapKeyMStrPrint`,
then prints and frees the result. `Char2KeyName` and `ScanCode2KeyName`
use the original `StrNew` and `Free` callers when constructing the name.
`TipOfDay` opens the source document and creates the destination before
it sends the word wrap command to the output document.

`TipOfDay` in `Adam/Training.UCPP` uses the same random draw and selects the same
star-delimited DolDoc section. Counting the sections first avoids the
reference's unbounded traversal for a file with no tips. The copy skips
error entries and preserves the remaining DolDoc entries and links.

## Keyboard output hooks and key maps

Terry A. Davis's `Kernel/SerialDev/Keyboard.HC` places three writable
80-byte decode tables next to each other. `Keyboard.asm` exports the same
labels in that order. Both conversion functions in `Keyboard.UCPP` read
the live bytes. `Char2ScanCodeCpp` checks eight bytes at a time, taking
the first match in normal, Shift, then Ctrl order when flags are absent.
With flags it searches the selected table and returns the flags on a miss.
The two writable 256-byte maps both remap index `0xDC` to `SC_GUI` and
leave `0xDB` zero so the raw scan code survives.

`Kernel/KernelC.HH` declares `MsHardDrvrInstall()` without arguments.
The original `Kernel/SerialDev/Mouse.HC` implementation accepts a dummy
argument for `Spawn` in `KMain.HC`. The compiler keeps the zero-argument
declaration. The entry in `Mouse.asm` pops eight bytes as the original
DVD does.

[KeyTablesProbe.HC](../Linux/Fixtures/KeyTablesProbe.HC) checks all 752
table bytes and changes individual entries before restoring them.
`make test-keyboard-lookup` compares all byte values and the adjacent
out-of-range inputs under all 16 combinations of Shift, Ctrl, Alt, and
Caps Lock. It also runs Terry A. Davis's original `Demo/KeyBitMap.HC`
from the DVD and checks both the merged and distinct scan-code
bitmaps on press and release.

`Kernel/KeyDev.UCPP` follows `Kernel/KeyDev.HC` for the priority-ordered
output chain and the `KeyDescSet` and `CtrlAltCBSet` tables. A hook can
replace itself at the same priority. `KeyDevRem` unlinks the supplied
entry through its neighbors, including entries in a private queue.
`KeyDevAdd` allocates in Adam's heap through `ACAlloc`. When it replaces
another hook at the same priority, `Free` sees `KeyDevRem` followed by
`KeyDevAdd` on the stack.

`KeyDescSet` copies the formatted string and saves the caller's address
before freeing the buffer. `CtrlAltCBSet` installs the new handler first.
It frees and replaces the unshifted description, then the shifted one,
and updates the interrupt bit last. The heap hooks in
[KeyOutputFrames.HC](../Linux/Fixtures/KeyOutputFrames.HC) see both
calls to `Free` even when the old descriptions are null.

`PutKey` and `PutS` save the next pointer before calling a hook. If
`KeyDevAdd` or `KeyDevRem` changes the chain, they resume at the first
priority above the one just visited. The input-filter and raw hooks
register at kernel startup. DolDoc joins the chain from
`Adam/DolDoc/MakeDoc.UCPP`.

For calls from HolyC, `PutKey` and `PutS` enter a hook with the
device routine as its immediate caller. `PutChars` shifts a private
copy of the packed characters and leaves the entire word on the
stack. `PrintErr` and `PrintWarn` call `GetOutOfDollar` first and
then pass four return addresses and the message to `Print`. The
color and blink commands belong to the format string. This matches
the slots a hook can read in Terry A. Davis's `Kernel/StrPrint.HC`.

`Kernel/KMain.UCPP` calls the same `KeyDevInit` entry as HolyC.
The heap logger sees three calls to `CAlloc` for 26 pointers each.
`KeyDevInit` clears the list head and interrupt mask before registering
the input filter at priority 0x40000000 and raw output at 0x60000000.
Both registrations use `KeyDevAdd`, and each shortcut uses `CtrlAltCBSet`.
On the BIOS path, [KeyOutputFrames.HC](../Linux/Fixtures/KeyOutputFrames.HC)
checks the caller chain through `KeyDevInit` for 29 heap events, including
the frees of empty shortcut slots. It restores the live keyboard before
looking up the return addresses.
The Ctrl-Alt table stores the same HolyC addresses that the kernel exports.
`KDRawPutKey` and `KDRawPutS` decline non-raw output even when the task
has no document. After all hooks decline, `PutKey` and `PutS` can still
send boot output to the serial console. This preserves the serial log
while allowing hooks after raw output to accept keys and strings.
`KeyDevInitProbe.HC` saves and restores the live device state. It checks
the initial priorities, descriptors, raw-mode gate, late hooks and the
messages from `KDInputFilterPutKey` and `KDInputFilterPutS`.

[KeyDevListProbe.HC](../Linux/Fixtures/KeyDevListProbe.HC) checks list
ownership, equal-priority replacement, per-character fallback, description
filtering and insertion during both kinds of callback. On the original DVD,
a hook that returns 256 stops dispatch even though its low byte is zero.
The probe checks that result with both callback signatures. `make test-task-output`
runs it alongside the task output and character echo checks. The compiler
links the seven functions from `Kernel/KernelC.HH` to `Kernel/KeyDev.HC`.
`PutS` stays private. The guest can also follow the native adapters in
`Kernel/KeyDev.asm`. The keyboard ports, `KDF_HAS_DESCS` and the six
keyboard, mouse and hook records link to `Kernel/KernelA.HH`. Of those
records, only `CKeyDevEntry` and `CKeyDevGlbls` are private.

`PutKey` and `PutChars` are declared `U0`. Their final RAX is visible
through `GetRAX` and through `Adam/AMem.HC::HeapRep`. The assembly
entries in `Kernel/KeyDev.asm` preserve RAX for empty input. A silent
task leaves the address of its display flags. A handler that accepts
the key supplies the result. If every handler declines the key, the
result is the address of `keydev.put_key_head`.

`Adam/Training.HC` and its translation in `Adam/Training.UCPP` build
`KeyMap` by querying the live hooks with `SCF_KEY_DESC`, sorting the
results, and linking to guest callback source when it is available.
`KeyMapKeyMStrPrint` keeps the popup link with an empty address when
lookup fails. `KMComparePrepare` copies the first 32 bytes, including
bytes after a zero, before replacing SHIFT with five shifted spaces.
`KeyMap` restores the original self-description bit when the scan ends.
`Compiler/KernelRecords.UCPP` exposes the live `CKeyDevGlbls.fp_ctrl_alt_cbs`
table as `U0 (**)(I64 sc)`, matching `Kernel/KernelA.HH`.
`DocGet` temporarily enables description
messages while the editor waits for ordinary keys. `DocPutKey`
describes the editor actions currently implemented and leaves the
document untouched during those requests.

`Kernel/SerialDev/Keyboard.UCPP` follows `KbdBuildSC` in the reference's
`Keyboard.HC`. It decodes Ctrl-Alt chords on packet receipt and again
when it drains the staged FIFO. `WinMgrSleep` in `Adam/WinMgr.UCPP` drains
the FIFO before sleeping, as `KbdMsHndlr` does in the reference's
`Adam/WinMgr.HC`. Task callbacks run with the window manager's interrupt
state restored so HolyC code can sleep or yield. Debugger polling still
drains the keyboard in the polling task, as in `GetKey` in
`Kernel/SerialDev/Message.HC`. The scheduler handles native message
routing and consumes staged input while the window manager is absent.
The decoder clears `SCF_NEW_KEY` in both halves of a consumed chord,
including a flag carried from the preceding interrupt. Ctrl-Alt-Delete
sets the scheduler request in either pass. `ScanBuildProbe.HC` checks
the direct `KbdBuildSC` and `KbdHndlr` calls with private queues, including
an extended key and the separate merged and raw Shift bits.
`make test-processor-services` runs these keyboard and callback probes
as source and compiled modules. `make test-mouse-state` also exercises
`KbdCmdFlush` and `KbdPktRead` with the emulated controller's output
buffer in `KeyboardPortProbe.HC`. The [PS/2 checks](PS2.md) cover
the command, packet and reset entries from `Keyboard.HC` and `Mouse.HC`.
The assembly adapters use fixed stack cleanup except for
`KbdMsCmdAck(...)`, which takes its arguments from the caller's frame.

Unshifted callbacks follow the registered interrupt flag. The reference's
shifted descriptor test
runs in both passes, so a shifted chord can invoke the callback twice.
`CtrlAltD` sets a breakpoint on the actual
interrupt return address, or on the window manager's saved instruction
pointer when the CPU is idle. The native PS/2 interrupt adapter exposes
the saved address during packet dispatch and preserves FPU state around
HolyC interrupt callbacks. `CtrlAltM` toggles mute and `CtrlAltV` requests
a VGA flush. `Adam/Training.UCPP::KeyMapKeyMStrPrint` builds the popup
link from the handler address in the target task's hash table.

`Adam/AutoComplete/ACTask.UCPP` follows `ACTask`, `ACTaskCtrl`, and
`ACTaskAlt` in `Adam/AutoComplete/ACTask.HC`. The task waits for the
reference keyboard and mouse idle interval, follows input filters to the
underlying task, and queries the focused task's descriptions through
`KeyMapFamily`. It renders registered Ctrl-Alt actions through
`KeyMapCtrlAltFamily`. The regular pane displays Terry A. Davis's
unchanged `Doc/StandBy.DD`. A task-end callback clears the shared task
pointer so `AutoComplete(ON)` can start another pane after shutdown.

`ACInit.UCPP` follows `ACMainFileLstTraverse`, `ACSingleFileAdd`, and
`ACHashAdd` in `ACInit.HC`. It walks the requested text-file mask in
cluster order, indexes case-sensitive words from expanded file contents,
and counts repeated words in the 32-byte `CHashAC` records.
The kernel publishes `ac` from `Kernel/KGlbls.UCPP`, following `KernelC.HH`.
Both the bootstrap compiler and the original `ACInit.HC` use that shared
state, including its hash table and the two 11-element fill-in lists.
The bootstrap namespace also supplies the `KernelA.HH` control character
definitions when an inherited task compiles `Doc/EdPullDown.DD`.
`HomeSys.UCPP` queues `Once` and calls `ACInit("/*;!*/Bible.TXT*")` even
on small boot images without `Doc/StandBy.DD.Z`. Only the idle pane
needs that page. The scanner computes a temporary index as it reads
each word. It compares the complete spelling on a hit and increments
both `use_cnt` and `hits`. On a fresh, empty table, a miss means the
word is new. Scans over existing words or chained tables still consult
`HashFind` on a miss. The index grows at three quarters full. The
scanner frees it after traversal or if an allocation fails. All entries
stay in the original 2,048 buckets in `HashAdd` order.

`Linux/Fixtures/ACLargeScan.HC` scans 65,537 distinct words twice.
Each pass checks a digest of the buckets, spelling, insertion order
and both counters against Terry A. Davis's `ACMainFileLstTraverse`.
The second pass keeps the first table and updates its entries.

`ACSingleFileAdd` tests the writable `char_bmp_alpha_numeric` table first.
If the caller sets the `CH_CURSOR` bit, the marker belongs to the word.
The scanner hashes an ordinary word in place. It starts moving bytes only
when the first cursor gap separates parts of a word.

In `ACInit.HC`, the same `try` covers `FilesFind` and every source read.
`ACScanFilesHC` gives that region one HolyC exception handler. On a bad
archive, `ACMainFileLstTraverse` frees the directory entries and keeps
the words it already read. A later failure in `ACDWordsLoad` reaches
the caller with the new hash table installed. Failure in `Move` leaves
the old table in place. Both leave `ACf_INIT_IN_PROGRESS` set and
`RLf_AUTO_COMPLETE` clear. The caller can inspect the prefix and choice
counts from before the reload. The entries themselves can belong to
the old table.

`ACPutChoices` scans the active DolDoc line, finds the prefix before
the cursor, and ranks up to ten matching words by hit count.
Terry A. Davis's `Adam/AutoComplete/ACTask.HC` scans the whole table,
including uppercase dictionary entries. Their block number occupies
the low half of `CHashGeneric.user_data0`. The high half overlaps
`CHashAC.hits`, so those entries normally rank below source words.
[ACCompletionProbe.HC](../Linux/Fixtures/ACCompletionProbe.HC) checks
that the dictionary entry remains selectable after the source word
is removed. It also checks how `ACFillIn` and `ACDFillin` pass a suffix
to `In` as its format string. A doubled percent sign inserts one
percent sign. A missing argument raises `StrPrint`.

`ACFill.UCPP` follows `ACFillIn` and `ACMan` in `ACFill.HC`.
`DocPutKey` uses Ctrl-F1 through Ctrl-F10 to insert the selected
suffix through the task input queue. Ctrl-Shift with those keys
looks up the selected symbol's source link.

Terry A. Davis's `Misc/Tour/Tour6.IN` sleeps for 500 ms after
`InGetKey` forwards Ctrl-F1. The terminal calls `TaskText` to post
the suffix. A pending key-up keeps `TaskWait` waiting on the tour's
input filter. A 1 ms tap left `BootHD` on the command line in both
the original DVD and UnholyOS. The tour test holds the keys for
200 ms and checks the completed `BootHDIns` command. Before pressing
Space, it checks that `TourPutTask` has focus and its document has
selected the button. The text can appear one refresh earlier.
[ACQueueProbe.HC](../Linux/Fixtures/ACQueueProbe.HC) checks both
orders by posting a key-down alone and a down-up pair. It runs in a
separate task so that terminal events cannot enter the filter's queue.
With only a key-down, the filter waits for the reader to collect the
three letters before posting `!`. A deadline lets a failed test exit.
With both events, it keeps the original 500 ms delay. The test requires
`Ins!` and `!Ins` respectively and reports the actual strings on failure.

The regular UnholyOS DVD and HDD image use the paired
`ACWords.DATA.Z` and `ACDefs.DATA.Z` archives from the pinned TempleOS DVD.
Terry A. Davis credits
Project Gutenberg for the Webster dictionary in [Credits](../Doc/Credits.DD).
The first two statements in `Adam/AutoComplete/ACInit.HC` check for the
word list and definitions as Adam loads the module. `StartOS.UCPP` calls
`ACDInit` at this point. `ACDWordsLoad` resets the word count before
reading. A failed read leaves the old list and its size intact. A
successful read replaces the list and adds uppercase names to the
existing hash table. Reloading the same file creates duplicate entries
that callers can select with the instance argument to `HashFind`.
`ACInit` rebuilds the table. Neither a missing marker nor a nonzero
high byte in the last block number ends the load early.

`ACDWordPtAt` in `ACFill.UCPP` searches the current word list, scanning
eight bytes at a time for the marker. It applies the same check as
`ACFill.HC` to distinguish a word marker from the same byte in a block index.
The lookup folds only ASCII lowercase letters, as `_STRICMP` does in
`Kernel/StrA.HC`. When it advances to the next record, it scans for NUL
from the first differing byte and skips the two index bytes. The scan
reads eight bytes at a time only when they fit inside the list.
The DVD includes Terry A. Davis's unmodified public-domain
`Demo/SuggestSpelling.HC`. Definition lookup reads
up to two 16 KiB blocks from the uncompressed definition file and clips
the final read to the file extent.

For a numbered definition, `ACDDefsPut` calls `ACDDefGet` for each
number through the first miss. Only the requested definition appears in
the document. Each lookup increments the dictionary entry's use count.
The editor uses those same readers. [EdPages.HC](../Linux/Fixtures/EdPages.HC)
compares a direct lookup with the document retained by `Ed` in a child
task. Each child selects the RAM drive because `Spawn` starts it in Home.
The HolyC entry points live beside the C++ implementations in
`ACInit.asm`, `ACFill.asm`, `ACTask.asm` and `ACDictGen.asm`.
The first three files use `AC_KERNEL` to separate the kernel entry
points from the adapters linked into the compiler.

The source checkout's word list has 1,238,691 bytes and lacks 15,199
record markers. Its word strings and definition offsets also differ.
The pinned DVD expands its word list to 1,253,930 bytes with all
95,293 records marked. The checkout's original data remains unchanged
for the fixed-layout dictionary installation and recovery fixtures.
Normal distribution media instead use the DVD's paired archives.
`Linux/Bootstrap/ExpandArchive.cpp` uses the shared compression implementation to
expand definitions at build time, preserving the live DVD's ability to
look up definitions. The reference test expands the original DVD archive
to a scratch RAM drive and sets that drive as the popup tasks' home.

The archives come from the pinned `TOS_Distro.ISO` (SHA-256
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`).
Their SHA-256 digests are:

| Archive | Stored | Expanded |
| --- | --- | --- |
| `ACWords.DATA.Z` | `649c61e15c401948ac72433cd81114f288222c36eb23c5ddced5a3f89eb4f10d` | `11b9b9e48333ba16db4af61126d218ae8db4f5373a445e29442c0808f575c7de` |
| `ACDefs.DATA.Z` | `6e50035565014cdf5bf451a8eb86a46793128f7e2d9295066731dab8c1f5e33a` | `9a3640279135d84068fe1b851073010ac082178b45d08e64f21f4b854346b702` |

`ACFill.UCPP` provides the HolyC definition and popup calls. A typed
`acd` global exposes the original packed 114-byte record. Ctrl-0 through Ctrl-9
insert the dictionary suffixes and Ctrl-Shift with those keys opens
definitions. `EdLinkCvt` and `Ed` handle `DN:` links with an optional
definition number. Writable-media preparation moves to the uncompressed
name as in TempleOS. `ACProgressTask` shows `Uncompressing Dictionary`
on writable drives other than RAM. It measures the change in
`blkdev.write_cnt` against the archive's expanded block count.
As in `Adam/AutoComplete/ACInit.HC`, the worker reads the archive header
on its own drive and sets the caller's Boolean flag after it initializes
the bar. A spawned task starts on the home drive. UnholyOS joins its own
worker after `Move` so the bar also clears if the write ends early.
Direct HolyC callers use their own flag and the block count alone.

`ACTaskNormal`, `ACTaskCtrl` and `ACTaskAlt` take both focus arguments
from `Adam/AutoComplete/ACTask.HC`. The Alt handler ignores the third
argument and uses the original focus task in the fourth. The button
callbacks in `Adam/Ctrls/CtrlsBttn.HC` use the same addresses for direct
calls and for the two function pointers in `CCtrl`. The HolyC entries
now live in `Adam/Ctrls/CtrlsBttn.asm`. The
`test-ac-callbacks` fixture checks those pointers, button pixels and
state changes, window visibility and dictionary progress. It advances
`blkdev.write_cnt` explicitly because RAM writes bypass `ATAWBlks`.

`ACDictGen.UCPP` follows the standalone `Adam/AutoComplete/ACDictGen.HC`
program. The HolyC command `ACDictGen` runs in the current directory so it
can use `DICTIONARY.DD` on a writable drive. The original script changes to
its own source directory first. Both stages retain the original tag lists,
case-insensitive duplicate handling, definition markers and little-endian
16 KiB block indexes. The port bounds each parsed entry before writing it.
`ACDPreprocess` uses `DocRead` and `DocWrite`. Both stages pass file
exceptions back to the caller. The generator prints each file size
only after the write succeeds.
The compiler exposes `CDoc.head`, `CDocEntryBase` queue fields, `LstMatch`
with its default flags, and `QSortI64` with its HolyC callback signature.
The DolDoc records expose the original cursor-offset aliases, link
strings, scroll length, dollar buffer fields, and `user_put_s` callback.
The unchanged script also runs in UnholyOS. See the paired small-fixture
and full-corpus results in [Boot.md](Boot.md#generating-the-webster-dictionary).

`ACTask.UCPP` follows the link activation in `Adam/AutoComplete/ACTask.HC`.
After the 333 ms sleep and the Escape check, the task sends a space to
the selected link and resets the document cursor to the entry-list head.
`Adam/WinMgr.UCPP` retries cursor placement for a press held inside the
document while preserving the button transitions used by window controls.
`Adam/DolDoc/DocRun.UCPP` dispatches the left and right macros through
`PopUp`, `InStr`, or `In`, following `Adam/DolDoc/DocRun.HC`.

The pane clears its document with `DocClear` and fits the content when shown.
TempleOS calls `DocRst` and handles minimum-window sizing during
every document recalculation.

## Popup tasks and document menus

`Adam/DolDoc/DocPopUp.UCPP` follows `PopUp1`, `PopUp2`, `PopUpOk`,
and `PopUpCancelOk` from `Adam/DolDoc/DocPopUp.HC`. The buttons and
optional header and footer are placed in a document passed to `PopUpMenu`.

`Adam/DolDoc/DocGr.UCPP` ports Terry A. Davis's palette, lighting, transform,
and dither dialogs from `Adam/DolDoc/DocGr.HC`. The implementation and six
HolyC adapters in `DocGr.asm` load with the compiler module. The sprite
editor's System V service table and accessor live in `Adam/Gr/SpriteEd.asm`.
Its 37 four-byte entries retain their field order and offsets, including
the `SpritePopUpTransform` adapter for `PopUpTransform`. Kernel pointers use
`IET_IMM_U32` imports. The palette reads the low byte of each optional
`Bool`, so 256 hides a choice and 258 shows it. The palettes keep their
DolDoc options, return values, and lighting flags. Adam reads the
72-byte `CTransformForm`, all nine field formats and `PU_SPACING`
from the original source. Standalone compiler tables supply the same
declarations from their native headers.

`DocGrExterns` keeps the four public declarations in `AExts.HC` open
through the graphics includes. `PrsFunJoin` reuses those records when
the definitions arrive. `MakeDocGr` compares the source bytes with
Terry A. Davis's [pinned file](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Adam/DolDoc/DocGr.HC)
embedded by `MakeAdam.asm`. For an exact match it binds the six
adapters and retains the HolyC line tables. An edit keeps the compiled
functions active. The native sprite tools forward their calls to the
four edited public functions. Failed startup restores the previous
entry points before freeing the compiled code.

`PopUpTransform` applies scale, Z/Y/X rotations, and translation to the
32.32 matrix. Cancel leaves the caller's matrix intact. As in the reference,
the form allocation stays on the caller's heap. The form, allocation
and rotation calls use the dialog's HolyC frame. The sprite and
mesh editors enter the same adapter as a HolyC caller.

The dither dialog draws a 17-by-17 grid in a popup task. `DrawIt` reads
`DitherFrame` for each swatch. This reads the current header offset and
increments the frame entry's use count 289 times. `DitherColor2` uses the
mouse release position to choose the two palette indices. On Escape it
waits for a nonzero key release before restoring the task settings and
removing the frame.

`DitherFrames.HC` checks both header offsets, all the pixels around and
inside the grid, and the calls that allocate the frame and form. It
exercises the dither and transform dialogs in `make test-doc-tree` and
`make run-vmware-doc`. `make test-doc-graphics` drives the dialogs
under QEMU. It also runs Terry A. Davis's original `Demo/Graphics/Doodle.HC`
from the pinned tree and draws with a color chosen through the palette.

`Adam/DolDoc/DocHighlight.UCPP` follows Terry A. Davis's `DocHighlight.HC`.
`DocRecalc.UCPP` enables highlighting for source filenames and honors the
DolDoc `HL` command. The highlighter looks up names in Adam's hash table,
alternates the colors of nested parentheses and braces, and carries quote
and block-comment state across entries. Hard and soft line breaks end a
line comment. `make test-doc-highlight` checks the colors in the guest's
character layer, including nested comments, multiline quotes, and both
values of `HL`. The HolyC `DocHighlight` entry point also returns the
null-terminated array of character and attribute words used by the
original `ToHtml.HC` demos. Its 17 writable `CColorROPU32` entries in
`highlight_hash_type_colors` use the hash type number as the index.
While finding the end of an identifier, `DocHighlight` computes the
same rotate, add and final carry as `Kernel/KHashA.HC::SYS_HASH_STR`.
The SysV adapter `HashFindPrehashedCpp` saves the table pointer and
enters `SYS_HASH_FIND` after its call to `SYS_HASH_STR`. The original
loop compares full names, follows parent tables and increments
`use_cnt` on a match.

The test changes the keyword entry, checks the result of highlighting
`if`, and restores the original color.

The C++ and NASM editor modes extend `Adam/DolDoc/DocHighlight.HC` for
the rewrite's own source files. `DocSource.UCPP` builds both indexes at
compile time and checks every spelling and color. Each slot stores five
color bits and an 11-bit offset into a pool of counted words. The lookup
compares the full spelling on collisions. The indexes and their lookup
code load with `Compiler.BIN`, leaving room for the DVD loader at
`0x96600`. `DocImportsBind` resolves the highlighter before `DocInit`.
HolyC highlighting stays in the kernel. Build the kernel and compiler
together.

In `Adam/DolDoc/DocRecalc.HC`, a text entry passes its ending comment,
quote, brace and parenthesis state to the next entry. The rewrite keeps
the HolyC hash lookups on every pass, including their `use_cnt` updates.
For C++ and NASM, `DocSourceHighlight` takes an optional output buffer.
Layout, cursor searches and rows outside the viewport need only the
ending state. They skip the color lookup and scan for delimiters. A C++
apostrophe needs the preceding token to distinguish `1'000` from `u8'x'`.
The drawing pass reuses a row of `TEXT_COLS` cells plus a terminator and
allocates a wider buffer for longer entries.

At `rc_skip` in `DocRecalc.HC`, a collapsed subtree or a line filter can
hide a long run of entries. The layout loop advances the cursor across
the run. On a full refresh it also copies the position, page line,
settings, color and layout flags to every hidden entry. The reference
updates `old_cur_entry` but assigns `old_cur_col` to itself. The next
`same_win` comparison still uses the saved column.
`DocSkipRun.HC` checks all 12,288 entries in a mixed run, a cursor
inside the run, and a hidden final entry.

`make test-doc-source-state` links the guest highlighter and compares
each entry's saved settings with and without a color buffer.
`DocSourceState.HC` scrolls past comments and quoted text in compressed
UnholyC++, assembly and both kinds of include file. It checks the cells
on full and partial refreshes, including a row wider than the screen.

`Adam/DolDoc/DocMacro.UCPP` follows Terry A. Davis's macro recorder and
editor menu. `Kernel/Job.UCPP` records key-down messages while recording is
enabled and excludes the macro popup task. The recorder groups printable
keystrokes into HolyC strings and emits `Msg` calls for other keys. F2 opens
the original menu and Shift-F2 removes its own scan code before playback.
The Shift press remains in the recording, as it does in TempleOS.
The macro menu uses the original `SM_` choices and the expression
`STR_LEN-1` for the name field. HolyC can call `Cmd2MT` on a single job.
The caller owns the resulting 168-byte `CMacroTmp`. Its buffer starts at
byte 24. `SysMacro2Str` frees each temporary after copying it, keeping
the previous character state locally so it never reads a freed node.
With heap logging or a debug heap, the caller chain goes through
`Cmd2MT` and `StrPrint`. The recorder checks for logging before
converting or releasing each entry. Otherwise it uses the same
`MPrintQ` and `StrPrintHex` bodies directly. The module imports both
from the kernel. Both paths allocate the same records and buffer.

For plain `%X`, `Kernel/StrPrint.UCPP` counts the significant nibbles
and calls `StrPrintHex`. A zero still takes one digit. If the field
crosses the buffer boundary, the writer passes the digits through
the usual growth path. Widths, flags and lowercase digits still go
through the general number formatter.

`PlaySysMacro` sends each repetition through `InStr` for the focused
caller or `XTalkStrWait` for another task. `EdInsCapturedMacro` sends
the quoted link through `XTalk`. The recorder releases its queue lock
before formatting, freeing records or invoking heap callbacks. For
the shared recording it copies one job at a time under the lock. If
a callback removes keys or clears the recording, the reader stops
before following a pointer into the old queue.

The 19 declarations point to the original lines of `DocMacro.HC` under
`::/Adam/DolDoc`. `captured_macro_name` carries `GVF_ARRAY`.
`sys_macro_repeat_n` has zero flags. `make test-doc-recalc-entries`
checks the declarations, command text, key removal and quoting.
`make test-doc-macro` records, plays, repeats and inserts a macro in the editor.

`Adam/DolDoc/DocPutKey.UCPP` dispatches F1 and Shift-F1 to `Ed` using
the same Help Index and About TempleOS paths as `DocPutKey.HC`.
`Ed` and `PopUpEd` live in `DocEd.UCPP`. Its initial full refresh is
temporary, following `DocEd.HC`. `DocLink.UCPP` resolves
file, plain-text, Bible verse, in-memory, and symbol-source links. It
silences file lookup and document read diagnostics when opening the editor,
then restores the caller's silent flag before editing. It restores the
caller's working directory when the editor returns. `DocFind.UCPP`
supplies the one-based line, tag search, and named-anchor operations. The
editor uses its original Find and Replace and Go to Line forms. F3 and
Shift-F3 search from the cursor in opposite directions. Replacement uses a
document marker to stop after one pass, and Escape clears a line filter
before leaving the editor. `GodBible.UCPP` uses the same tag search for verse
links, as in `Adam/God/GodBible.HC`. Run `make test-doc-find` for the
editor and HolyC checks in a 512 MiB PC VM with one `qemu64` CPU. Run
`build/Linux/TestBoot --doc-find-reference qemu-system-x86_64 /path/to/TOS_Distro.ISO`
to drive the same checks on TempleOS. `DocExports.inc` supplies the
kernel's remaining editor entries. All twelve functions in
`Adam/DolDoc/DocFind.HC` have their HolyC entries in `DocFind.asm` and
their C++ bodies in `DocFind.UCPP`. Both files build into `Compiler.BIN`.
`MN:DocGoToLine` opens the HolyC definition. The adapter link
`FF:::/Adam/DolDoc/DocFind.asm,DocGoToLineHC:2` opens its `HOLYC_COMMAND`
line after the global declaration.

`EdReplace` saves the whole `CEdFindText` record and clears the live
copy before reading the arguments. It copies the search string before
it measures the replacement. This order matters when either argument
points into the record. `DocFindStorage.HC` checks the returned count,
edited text, lock ownership and restored settings for twelve cases,
including 143-byte and 144-byte strings.

`Kernel/KernelADolDoc.UHPP` holds the document and editor records from
`Kernel/KernelA.HH`. `Kernel/KernelA.UHPP` includes them in their
original order, before the compiler records.

HolyC passes the low byte of each Boolean argument to the editor.
In `Adam/DolDoc/DocFind.HC`, `EdSelAll` uses `BEqu` to set only
`DOCET_SEL`. Passing 2 selects the entry and leaves the neighboring
attribute unchanged. `CEdFindText` also retains the original flag
bytes across `EdReplace`. The three visibility calls in
`DocRecalcLib.UCPP` use the locked bit operations from
`Kernel/KUtils.HC::_LBEQU` and return the previous visibility.
`DocShowFlagsProbe.HC` checks explicit and default documents, selection,
paired delimiters and replacement with nonzero flag bytes.

Ctrl+M in `DocPutKey.UCPP` reads `~/PersonalMenu.DD.Z` and opens it through
`DocMenu` in the current task. `WinMgr.UCPP` sends the same key message
when the title-bar MENU action is clicked. Ctrl+Shift+M opens
`~/PersonalNotes.DD.Z` through `Ed`. The boot media compress Terry A.
Davis's unchanged default payloads from the TempleOS CD at the root.
The pinned Git copy of `PersonalMenu.DD` contains the same markup but
has a truncated binary section. The CD copy includes all 28 graphics
records. The existing file search lets the home directory supply a
customized copy. [Boot.md](Boot.md#personal-menu-and-personal-notes)
records the guest checks.

`DocPutKeyDesc.UCPP` keeps the key descriptions from `DocPutKey.HC` in
the compiler module to fit the resident kernel below the DVD loader.
In `Kernel/KeyDev.HC`, `KeyDescSet` records the caller's address.
`DocKeyDesc` captures the address of a RIP-relative LEA at the matching
description. The source line is an input to the inline assembly so
the compiler keeps separate sites when two keys use the same text.
The native source map resolves that address for `KeyMap` and
`Home/Supplemental/Sup1Utils/PressKeyHelp.HC`. The internal
`DocKeyCommandCpp` call passes the document flags so Ctrl+P describes
the active script mode even when the document belongs to another task.

`KeySourceProbe.HC` scans the 256 codes in each of the six modifier
combinations from `Adam/Training.HC::KeyMap`. It compares the order and
text with the stock guest, then reads each of the 120 non-character
destinations and checks that the line contains its key description.
The test also opens the printable character handler. The separate
`test-supplemental-key-help` test uses the original utility to open
the Ctrl+B and Ctrl+U handlers.

Two calls to `KeyDescSet` can have identical text and different callers.
For example, Ctrl+[ and Ctrl+] search in opposite directions.
[KeyMapTargets.HC](../Linux/Fixtures/KeyMapTargets.HC) numbers the
callers in order of first use. Among 1,536 inputs, TempleOS produces
234 descriptions at 83 sites. Ctrl+P in superscript or subscript mode
uses the 84th. [KeyTargetLines.HC](../Linux/Fixtures/KeyTargetLines.HC)
formats each popup with `KeyMapKeyMStrPrint`, parses the DolDoc and
follows the entry's link to a separate `DocKeyDesc` line.

`DocPutKey.HC` tests the live printable bitmap before the command
switch. The 16 words cover 512 codes. If a caller enables 0x141 in both
the printable and displayable maps, `DocChar.HC::EdCharIns` passes
`&ch` to `DocEntryNewTag`. The new tag has bytes 0x41, 0x01, 0x00.
Insertion in an existing text run still stores one byte.

`DocPutKey.UCPP` routes Ctrl+T and Ctrl+Shift+T to `DocPlainFlags.UCPP`.
As in `DocPutKey.HC`, a direct `CH_CTRLT` also works without a Ctrl
scan flag. The Shift test for `CH_CTRLF` likewise selects the file
search wizard when HolyC supplies the character directly.
The document toggle saves and reloads DolDoc with the plain-text flag
flipped, and preserves the undo queue. The single-entry toggle follows
`DocPlain.HC::DocEntryToggle` and joins neighboring text across soft
line breaks before parsing the command under the cursor. The full
layout pass cleans up the empty text left by a restored command.
Both shortcuts leave forms alone.

`DocRecalc.UCPP` follows `DocRecalc.HC::DocRecalc` by pruning ordinary
text with zero display columns during a full layout pass. Held text,
skipped text, and the reference's protected entry types and payloads
survive. A caret or cursor-search result pointing to a removed entry
moves to the next unskipped entry and uses its minimum column.
`DocPruneProbe.HC` also checks that partial refresh leaves empty text
in place and that an untagged entry contributes no columns.

`DocRecalc.UCPP::DocWordWrapDel` joins adjacent editable text only when
both entries have the same type word and flags. It stops after the
first join that takes a run beyond twice the active margin width,
following `DocRecalc.HC::DocWordWrapDel`. It carries the resulting
tag length into layout and keeps the caret offset when a join removes
its entry. `DocWrapRunsProbe.HC` checks the color boundary, held text,
caret position, and two margin widths.

`DocRecalc.HC::DocWordWrapAdd` also splits editable text with flags such
as `DOCEF_HOLD`. The inserted soft newline carries layout flags in a base
entry, with flags for optional payload fields cleared. `DocRecalc`
rebuilds checkbox brackets, retains the reference foreground byte for
numeric color arguments, and lets the cursor search select the document
head when it is strictly closer than the best other entry. Empty
scrolling tags keep their cursor width and advance by zero columns.
Drawing a nonempty scrolling tag walks its bytes once per cycle after
computing the starting pixel offset.

Run `make test-doc-recalc-entries` for the UnholyOS check. Run the same
HolyC source in TempleOS with:

```sh
build/Linux/TestBoot --doc-recalc-entries-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/doc-recalc-entries-reference
```

Both runs use a QEMU PC with a qemu64 CPU, one vCPU, 512 MiB of RAM, and
DVD boot. The probe checks entry flags, rendered tag bytes, columns,
color attributes, and the cursor target.

`DocRecalc.UCPP` follows `DocRecalc.HC::DocRecalc` by taking document
minima before laying out each entry and maxima afterward. Empty and
fully skipped documents have zero bounds. Normal text, tabs, and line
fills outside the visible rows still participate in layout, but skip
the text draw calls. `DocLayoutBoundsProbe.HC` checks empty documents,
positive and negative coordinates, and filtered entries.

`DocRecalc.HC::DocRecalc` sets ordinary entry cursor widths and updates
collapsed tree descendants on full passes. Checkbox entries have two
cursor columns, and buttons, links, macros, menu values, and tree and
list entries have one. Partial passes still update widths when a live
tag or formatted data changes. `DocColumnRefreshProbe.HC` exercises
both pass types, including direct edits to text and hex entries.

`DocRecalc.HC::DocRecalc` gives each entry the layout settings from
the previous entry before calling a tag callback. Callback changes
carry through layout, and document commands record their settings on
the entries that apply them. The layout pass tracks the active text
color alongside the settings record. `DocTagSettingsProbe.HC`
checks the inherited fields, callback writes, coordinates, and draw
attributes.

`DocRecalc.UCPP` lays out runs of text, tabs, prompt markers, colors
and hard newlines together. A positioned heading, a link, a callback,
the current entry or a possible wrap split or join returns control to
the general loop. The next run inherits the resulting margins, position,
page line and text attributes. As in `DocRecalc.HC::DocRecalc`, the
prompt marker changes the current ink without changing the saved
`cur_text_attr`.

`DocOrdinaryLayoutProbe.HC` compares the two paths on paginated text,
mixed commands, repeated prompts, links, word wrap and direct tag edits.
Without a header or footer, a newline increments the row and wraps the
page-line counter at the configured page length. Within a run, the
first and last rows give the vertical bounds.
`DocPageRolloverProbe.HC` checks every entry and the document bounds
across page boundaries, including the default 66-row page. Partial
screen refreshes use the same loop above the visible rows and retain
each entry's stored coordinates and width. The general loop handles
visible entries and stops a partial pass at the first entry whose
stored row is below the screen, as in `DocRecalc.HC::DocRecalc`.
`DocOffscreenRefreshProbe.HC` covers drawing at the viewport boundary,
direct tag edits, and the stop on a stale stored row. Full screen
refreshes lay out the ordinary entries above the viewport in the same
loop. The general loop draws visible rows and handles cursor searches.
Each full pass counts the laid-out entries toward `DocMax` and applies
the 1,024-entry trim threshold in `DocRecalc.HC::DocRecalc`.
`DocFullScreenRefreshProbe.HC` checks the viewport, scrollbar cursor
search, entry limit, and retention of a held entry.

`Adam/DolDoc/DocRecalc.asm` scans tags in aligned eight-byte loads during
layout. It returns the same first NUL offset as the byte scan used by
`DocRecalc.HC::DocWordWrapDel`. Layout rereads each tag so direct HolyC
edits take effect on the next pass. `DocTagLengthProbe.HC` checks all eight
starting alignments, lengths from 0 through 32, and high-bit characters.

F5 and Shift+F5 follow `DocPutKey.HC`. They resolve the cursor's file
link, or save the open document and use its filename. A sibling
`Run.HC.Z` takes precedence. `DocPopUp.UCPP::PopUpFileCpp` runs the file
in a servant that enters `Kernel/KTask.UCPP::UserTaskCont`. Shift+F5
uses `AdamFileCpp` to include the file in Adam.
`DocPopUp.UCPP::PopUpRunFileCpp` loads the file in a synchronous servant,
calls `LastFun` with the caller's HolyC argument vector, and returns
the function result.

F4 and Shift+F4 in `DocPutKey.UCPP` insert the file or directory
returned by the picker. The picker functions from `DocPopUp.HC`
live with the other module-loaded popups in `DocPopUpGet.UCPP`.
`Adam/ABlkDev/FileMgr.UCPP` builds the drive and directory tree.
`FMRebuildDocDrv` moves to the document end after each drive heading.
An uninitialized ATAPI drive keeps the `DEF2_NOT_INITIALIZED` bit on
its root entry. The picker calls `Kernel/BlkDev/DskStrA.HC::Cd2DirEntry`
through the kernel's HolyC export to locate the current directory.
Escape accepts the selection and Shift+Escape cancels.
`FMRename`, `FMMkDir`, and `FMDelete`
reuse the filename and confirmation forms. `FMRebuildDoc` keeps the
open branches and restores the selection when its path still exists.
`Adam/ABlkDev/FileMgr.HC::FMCollectUncollapsedLst` copies each open
directory's full path. HolyC callers can free the old tree before
`FMMarkUncollapsed` restores the selection. `FMDelUncollapsedLst` frees
both the copies and the nodes. The native `FMRebuildDoc` keeps the old
tree until the replacement document exists, so a failed `DocNew` leaves
the original view intact. The HolyC entry point returns with the
document locked and installed as both task documents.

The compiler gives the file manager helpers, constants, list class and
drag variables their original help topics and definition lines. The two
variables have import and alias flags because C++ owns their storage.
`FMFinalScrnUpdate` uses the one-argument `GrPrint` adapter and chains
to `fp_old_final_scrn_update` in its own HolyC frame.
[FileMgrChain.HC](../Linux/Fixtures/FileMgrChain.HC) checks that the
previous screen callback can throw to the calling function. It checks
both caller addresses and the stack pointer after the catch.
The native drag handler clears
`fm_ms_str` on release so it cannot point into a discarded document.
The original leaves the last tag in that variable.
[FileMgrTreeProbe.HC](../Linux/Fixtures/FileMgrTreeProbe.HC) checks the
list, selection fallback, cursor column, callback and rendered pixels.

`FileMgr.HC::FMCopy` pastes the selected files and directory trees at the
current directory or beside the current file. It skips an entry when its
parent tree is already included. File Manager handles its own shortcuts
and passes regular keys through `Kernel/KeyDev.HC::PutKey`. A keyboard
device can consume a key or let it continue to DolDoc. This includes
Alt characters that would otherwise invoke file actions. Shift+arrow
selects entries. Ctrl+V and Shift+Insert paste and rebuild the tree.
`PopUpFMRight` opens on Enter or right-click and uses the two-column
button layout from `FileMgr.HC`. DolDoc evaluates the fourteen `FMR_`
expressions and `DOCM_CANCEL` each time the menu opens. The File Manager
test temporarily changes `FMR_HELP` from 13 to 73, clicks Help and checks
both the return value and the restored definition. `FMRightClick` posts
the key message for the selected action. The media actions reuse `DskChg`, `MountFile`,
`Unmount`, `Fmt`, and `RedSeaISO`. `FMFmtDrv` retains the confirmation
before formatting the selected drive.
Dragging a file or directory shows its tag beside the mouse pointer
through `FMFinalScrnUpdateCpp`. On press, File Manager saves the entry
the window manager already selected. On release it converts the message
coordinates back to screen pixels and calls `WinCursorPosSetCpp` once.
It accepts a target only in its own displayed document. In the drop path
from `FileMgr.HC::FileMgr`, `FMDrop` requires a source with a parent, rejects
moves into descendants, and removes a source directory only after `CopyTree`
reports a complete copy of its listed contents.
The distribution includes Terry A. Davis's original `Doc/FileMgr.DD`
and `Doc/FileMgrPullDown.DD`. Keyboard actions enter the same HolyC
functions as direct calls. The Burn ISO action walks up to the root
entry and calls `DVDImageWrite`. When that call raises `BlkDev`,
the caller list includes `FMBurnISO` and the task stays silent because
the exception skips `Silent(OFF)` in `FileMgr.HC`.

`Ctrl+L` opens `DocWidgetWiz.UCPP::PopUpWidgetTypeCpp`. The link choice
uses `PopUpLinkType`, `GetLink`, and `EdInsLink` from `DocWidgetWiz.HC`.
Direct HolyC insertion commands use the caller's `DocPut`. The keyboard
handler passes the open document to the same routines. The compiler
keeps the private definition of `EdSprite` at line 1107 when it reads
the forward declaration in `AExts.HC`. The menu entries keep their
symbolic expressions, including `WIZ_HIGHLIGHT_ON` and `EST_SPRITE_LINK`.

`ctrl_L_footer` is a writable pointer. The compiler adds import and alias
flags for the C++ storage. The menus pass its contents through `%s`, so
percent signs in a custom footer print literally. `GetLink` leaves the
tag and target untouched on cancel but returns the form's HTML link,
popup and quote values. An unknown type clears those three outputs.

The link forms share a byte layout and keep separate HolyC class names
and field metadata. The 27 private classes from `DocWidgetWiz.HC` carry
the `DolDoc/Misc` help index and the line of each original declaration.
`CEdProject` has the same nine members as `CEdFileLink`. It has a separate
class record even though the link menu does not use it.
[WidgetRecords.HC](../Linux/Fixtures/WidgetRecords.HC) follows those 27
links and `CEdLineGoTo` from `DocFind.HC`. It checks their sizes and visibility
and compares a checksum of the member names, offsets, sizes and form
formats in declaration order with the original DVD.

The wizard also inserts syntax highlighting markers.
`EdInsText`, `EdInsTree`, `EdInsHtml`, and `EdInsSong` use the reference
form fields to write their DolDoc commands. `EdInsTree` inserts the
branch, indentation, and placeholder together before recalculating.
`EdInsColor`, `EdInsPageSetting`, and `EdInsCursorMovement` use the
reference palette, page settings, and coordinate expressions.
`EdInsMacroMenu` and `EdInsBttn` preserve the click macro and expression
fields. `EdInsCheckBox`, `EdInsLst`, `EdInsData`, and `EdInsHexEd`
insert quoted source for use in HolyC. The data type chooser uses
`DocPopUpGet.UCPP::PopUpPickDefineSubCpp`, which uses the same list
alias handling as the reference `DocPopUp.HC`. The original help is
Terry A. Davis's `Doc/Widget.DD`.

The quoted Check Box, List, Data, and Hex Edit forms leave the caret
at the end of the inserted text. `DocRecalc.UCPP::DocRecalc` follows
`DocRecalc.HC` by inserting a cursor entry after that text. Processing
the entry moves the caret to the document head and adds a second cursor
entry there. `DocFile.UCPP::DocSave` writes both `CH_CURSOR` bytes and
removes the temporary entries.

`Ctrl+R` uses `DocWidgetWiz.HC::EdInsBin` for sprite pointers,
duplicates, and sizes. Local entries resolve the existing binary number
through `DocBin.UCPP::DocBinFindNum`. A file reference can use either a
binary number or a tag. Sprite macros, menu items, and links reuse the
DolDoc form and link pickers before opening the sprite editor. As in
`DocWidgetWiz.HC::EdSprite`, the wizard allocates the macro record even
for a plain sprite. It builds a complete command for `EdSpriteIns`, which
uses `DocPrint(doc,"%s",st)` so percent signs in labels, expressions
and URLs remain literal.

`Ctrl+Shift+L` opens the Code Tools menu from Terry A. Davis's
`Adam/DolDoc/DocCodeTools.HC`. The reindent command runs two HolyC lexer
cursors over the current function, preserves the reference's tab and
space rules, and takes an undo snapshot before editing. Assembler
renumbering uses temporary names to assign `@@05`, `@@10`, and later
labels without cascading replacements. Compile Check saves the document
and uses a servant task for the project, load script, or source file.
The key capture inserts a HolyC character and scan-code literal.
`Adam/Ctrls/CtrlsSlider.UCPP` supplies the reference's prompts and inserts
HolyC slider code.

HolyC can call all 15 functions in `Adam/DolDoc/DocCodeTools.HC` directly.
`EdReplaceTroubleOne` and `EdReplaceTroubleAll` honor the caller's selection
flag. The reindent command passes false so it can protect directives
throughout the document. `EdRemFunLeadingSpace` preserves a lock held by
its caller. `EdRACollect` recalculates the document after scanning labels,
before the renumbering passes start.

`EdChSC` inserts a literal line feed between single quotes for Enter.
With the default keyboard settings, the following text is `,0x1C0000001C`.
The high half of the scan code contains the raw key and the low half
contains the translated key, as in `Kernel/SerialDev/Keyboard.HC`.

`DocCodeTools.UHPP` describes the 50-byte `CRILex` and 160-byte `CRenum`.
The compiler registers the two records after `CCmpCtrl` so HolyC sees the
types of both lexer pointers. `DocCodeToolsLex.UCPP` advances those same
pointers when parsing nested statements. `make test-doc-find` runs
`CodeHelpersProbe.HC` and the interactive editor checks. The reference
driver accepts `--code-helpers-reference` with the original TempleOS DVD.

The editor constants in `DocCodeTools.HC`, `DocGr.HC` and `DocLink.HC`
carry their original definition text, help topics and source lines.
`LK_DOC` retains the space before its source comment. In the editor,
`MN:EdRIExp` opens the original HolyC. The native implementation is at
`FF:::/Adam/DolDoc/DocCodeToolsLex.UCPP,void EdRIExp(` and its adapter
is at `FF:::/Adam/DolDoc/DocCodeTools.asm,EdRIExpHC:2`.

The source version of Code Tools reads `CCmpCtrl.hash_entry`, the records
on its `CLexFile` stack, and the `CQueVectU8` used for per-line indent
depths. These records use the field order from `Kernel/KernelA.HH`.
`Compiler/PrsLib.HC::PrsKeyWord` is available to HolyC and uses the same
token lookup as the native parser. When the editor reattaches a document
to an existing lexer file, it frees the old filename first. The
attachment copies the new name, which the lexer frees when it closes.
Compile Check uses `Kernel/EdLite.HC::ToFileLine` to split the error link
at the last comma. Without a comma, the filename is empty and the text
after the prefix supplies the line number.

The host bootstrap packages Code Tools and the slider wizard in the
loaded compiler module. `DocCodeTools.asm` supplies the HolyC call
adapters, and the keyboard hook calls the same module through the
native import table. The kernel builds native export names with their
shared namespace prefix during registration. The boot image still
reserves the stock DVD loader address.

`PopUpEdFmt` and `PopUpSpriteEd` pass the five `EF_` and fifteen
`SPED_` action names to DolDoc. The sprite menu skips action 1, as in
`Adam/Gr/SpriteEd.HC`. When a definition changes, the next popup uses
its new value.

`make test-doc-find` changes `EF_CMP_CHK` and `SPED_EXIT` temporarily,
clicks Compile Check and Exit Sprite, then checks the return values
and restored definitions. It also checks the saved renumbering and
reindentation results. Use `--doc-renum-asm-reference` with the stock
DVD to run the same probe.

`DocTerm.UCPP` opens file links through the reference left-click
callback. The terminal's right-click callback runs the file menu from
`DocTerm.HC`. It resolves file links through `DocLinkFile`, edits
destination paths with the `CEdFileName` form, and calls the guest's file,
editor, and compiler services. `DocEd.UCPP` implements `Plain` and
`DocPopUp.UCPP` implements `AdamFile`. Run `make test-terminal-file-menu`
to drive the menu through the PS/2 mouse in a 512 MiB PC VM with one
`qemu64` CPU. The runner accepts `--terminal-file-menu-reference` and
the original `TOS_Distro.ISO` for the same input sequence on TempleOS.
The probe checks the file name, masks, buttons, and popup frame.
`DocRecalc.UCPP::DocRecalc` sizes documents with `DOCF_SIZE_MIN` from their
extents and the screen edges, including when a displayed document changes.
`Kernel/KTask.UCPP::TaskInitCpp` takes the initial border color from the
boot drive as in `Kernel/KTask.HC::TaskInit`.
`DocLink.UCPP` also evaluates the HolyC expression in an `AD:` link and
passes the address and byte count to `SrcEdLink`.

`DocFile.UCPP::DocTypeCpp` follows `Adam/DolDoc/DocFile.HC::DocType`
through `DocRead` and `DocInsDoc` for text or `DocGR` for a graphic.
Both paths print the trailing newlines with one `%h*c` call. `DocType`
passes the original text mask to `FilesFindMatch` and uses `DocNativeSource`
for native suffixes. A bad drive or archive raises `Drv` or `Compress`
before changing the destination. On a read-only disk, `FileWrite`
raises `BlkDev` before `DocWrite` frees its buffer or `DocLineWrite`
deletes the document. The current directory remains the destination
directory.

`DocFile.UCPP::DocCaptureUndo` checks `DOCF_ALLOW_UNDO` before taking
the document lock. It compares signed TSC timestamps, following
`Adam/DolDoc/DocFile.HC`, and captures the original cursor marker in each
snapshot. If autosave throws, the snapshot stays in the queue and the
task still owns the lock, as in the original call to `DocWrite` before
`DocUnlock`. [DocFileErrors.HC](../Linux/Fixtures/DocFileErrors.HC) tests
both lock states and the file errors on a disposable RAM drive.
Alt-Backspace restores from the document's undo queue, and
the file editor shows its count in the border. The HolyC entry to
`DocUndoRestore` restores the saved flags after `DocLoad`. The direct
C++ editor call keeps the break-lock bit from its current lock. As in
`Adam/DolDoc/DocNew.HC::DocUnlock`, releasing a document also delivers a
pending Break if the document took the task's break lock. The document
has already been unlocked when the guest catches Break. `DocBreakProbe.HC`
also verifies that an enclosing break lock stays held. `DocPutKey.UCPP` follows
`Adam/DolDoc/DocPutKey.HC` for Ctrl+A Save As, Ctrl+S Save, and
Ctrl+Shift+S Toggle AutoSave. After Save As, the editor resolves the
new filename before replacing its directory context. F5 uses that
context to resolve relative file links. In raw mode, `Ed` delegates to
`EdLiteCpp` in `Kernel/EdLite.UCPP`.

`DocUndoApiProbe.HC` calls the four undo routines from HolyC. The
`DocUndoDel` adapter consumes both arguments from `DocNew.HC` and passes
only the second one to C++. The first is an unused document pointer.
The probe also calls the six status callbacks from `DocEd.HC` and checks
the five addresses installed by `DocTerm.HC::DocBorderNew`.

As in `Adam/DolDoc/DocEd.HC`, `DocEd` recalculates the border and the
document while tag callbacks can still see the caller's documents.
Unless the caller supplies `DOF_DONT_HOME`, `DocTop` from
`Adam/DolDoc/DocRecalcLib.HC` recalculates the document again as it
moves to the top. The editor then installs the new documents on the task.

When `DocFileEd` opens a document already in memory, it stores the
directory context in `doc->filename.dirc`. On a normal exit it restores
the directory and releases the context. The field still holds the old
address. As in `Adam/DolDoc/DocLink.HC`, the next edit replaces it before
use. If the final action throws, `DocEntryRun` moves to the bottom of
the document. `DocFileEd` restores the silent flag and passes the
exception on. The caller can still see the action's directory and lock.
[DocLinkExit.HC](../Linux/Fixtures/DocLinkExit.HC) checks both exit keys
and a link callback that throws.

The formatting shortcuts in `Adam/DolDoc/DocPutKey.HC` go through
`DocPutKey.UCPP`, `DocPrint` and `DocPutS`. Ctrl+I inserts
indentation, while the Tab scan code keeps its own behavior. Ctrl+K,
Ctrl+U, Ctrl+W, and Ctrl+Z insert blink, underline, word-wrap, and
invert commands. Ctrl+P uses the original superscript and subscript
flag bits. Either variant clears an active script mode before it can
enter another one. Key descriptions use the mode of the supplied
document.

`DocPutKey.UCPP` uses the printable-character bitmap from
`Kernel/StrA.HC` to select ordinary keys for `EdCharIns`, following
`Adam/DolDoc/DocPutKey.HC`. `make test-doc-display` sends shift-space
and `0x7F` through `PutChars`. The former takes one column and the
latter takes none.

Ctrl+Y calls `DocChar.UCPP::EdLineDel`, following
`Adam/DolDoc/DocChar.HC`. It walks the current displayed row by its
layout coordinate and preserves entries marked by the line filter.
`DocRecalc.UCPP` records the position of skipped entries during a
full recalculation, following the skipped-entry loop in
`Adam/DolDoc/DocRecalc.HC`. Both layout loops copy the 24-byte
`CDocSettings` record in three quadwords. Ctrl+O expands all tree widgets and
Ctrl+Shift+O collapses them through `DocRecalcLib.UCPP::DocCollapseCpp`.
Tree layout follows `DOCEF_TREE`, including text entries marked as
tree branches.

Ctrl+B toggles the document window's border through `Adam/Win.UCPP`.
Ctrl+D releases the document lock and calls the file manager through
the existing `DocKeyCommandCpp` module import. It reacquires the lock
when `Adam/ABlkDev/FileMgr.UCPP` returns.
Both keys and their descriptions follow `Adam/DolDoc/DocPutKey.HC`.

Ctrl+Enter inserts a page-break entry through `DocChar.UCPP::EdCharIns`,
following `Adam/DolDoc/DocChar.HC`. Ctrl+Shift+Enter inserts a newline.
Overstrike mode advances by a displayed row, and the hex editor and
an unfinished DolDoc command keep their own input handling.
`DocRecalc.UCPP` applies the page length, header and footer rows, and
cursor offsets in `Adam/DolDoc/DocRecalc.HC`. Page length and right
margin support the window-relative flag. The guest compiler exposes
`CDocSettings` and entry page coordinates at their original offsets.
`RECALCF_TO_HTML` removes raw HTML tags from the column advance. The
final entry attribute records the cursor highlight on a selected non-text
entry, as it does in `DocRecalc.HC::DocTmpAttr`.
The DVD includes Terry A. Davis's original `HtmlGen.HC`, `TXTGen.HC` and
`ToHtml.HC` at `Demo/ToHtmlToTXTDemo/`.
`make test-doldoc-conversion` hashes the converted HTML and plain text
against the stock output after checking the generator tag and normalizing
the OS name and the date-dependent age of TempleOS.
The C++ layout rejects page lengths outside the 16-bit positive range
and skips header and footer adjustment when they leave no content rows.
`DocFile.UCPP::DocSave` follows the byte count in `Adam/DolDoc/DocFile.HC`,
which counts a page break as one byte and emits its full markup.
UnholyOS allocates for the full output. Length-based callers such as
`DocWrite` still use the shorter count. After `RECALCF_ADD_CURSOR`,
`DocSave` drops a cursor at the start of the document. It deletes each
remaining cursor as it writes that byte. A HolyC caller sees the
calls to `Doc2PlainText` in both passes, except that page breaks need
only the second call.
The two save passes process ordinary text in spans. For escaped text,
each span ends at the next dollar that needs to be doubled. The DVD's
original `MenuSprite.HC` and `NumBible.HC` exercise embedded sprite
selection and a multi-megabyte DolDoc save.

`Adam/AHash.UCPP` follows `Who`, `HashDepthRep`, `DocHelpIdx`, and
`PopUpHelpIndex` from `Adam/AHash.HC`. The host links the native routines
and their `Adam/AHash.asm` entry points into `Compiler.BIN`. The kernel
editor calls `DocHelpIdx` through the loaded module. Help reports use topics and help
files from the active symbol tables. They place the help file before the
symbols in each topic and link symbols to their source. `HelpComment`
opens a plain editor on the supplied task through `XTalkWait`. An indexed
`Who` report creates one hidden user task and reuses it for each entry.
UnholyOS updates the window depth buffer after hiding the task so the
new terminal cannot cover the report. `HI:` links open these reports
through `DocEd.UCPP`. As in `Adam/AHash.HC`, external and internal
functions stop at a semicolon. The report and CPU functions carry the
flags of their HolyC definitions, so the scan stops at the opening brace.
`HelpComment` copies the first tag with `StrNew`, joins each following
tag or tab with `MStrPrint` and closes the editor with Shift-Esc.
`MStrUtil` trims the text, collapses spaces and returns a copy sized
for the final string. `HelpIndexStr` temporarily replaces the selected
semicolon with a zero while `StrNew` copies the topic. In `Who`, each
row releases its topic string before advancing the progress counter.
With heap logging on, `Who` calls `QSort` so that the hook sees its
temporary record buffer. Only `User` and `DocPrint` leave arguments for
`Who` to pop. The hook in `Free` can overwrite RBX during a sort.
The media check follows `HDR_NUM` to its private definition and checks
the value 16.

`make test-help-symbols` checks the descriptions of `CPURep` and `Who`
on the distribution DVD.
It also checks the private `CWho` record, the three sort callbacks and
the cursor that `HelpIndexStr` advances through a semicolon-separated list.

Terry A. Davis's `Compiler/Lex.HC` adds a public `HTT_HELP_FILE` entry
for each `#help_file`. `Kernel/KHashB.HC::HashSrcFileSet` copies the
current help index and records the line after the directive. The
distribution build writes the 33 directives from four native startup
headers and five Adam sources to `Doc/Source/HelpFiles.TXT.Z`.
`Adam/DolDoc/MakeDocHelp.UCPP` registers them in the current task's
hash table. All 33 registrations point to the installed HolyC sources.
The other ten registrations come from the guest lexer and Adam modules.
Small boot images without the index keep their existing registrations.

`HI:DolDoc/Task` includes `StdOutTask.DD` before the symbol list.
`StdIn` and `StdOut` each have a separate registration for `Streams.DD`.
[HelpFiles.TXT](../Linux/Fixtures/HelpFiles.TXT) lists the 43 document
paths and topic strings from the TempleOS 5.03 DVD, sorted without
the drive letter. [HelpFilesProbe.HC](../Linux/Fixtures/HelpFilesProbe.HC)
walks the public entries, opens each document and checks the two
directives immediately before the editor's line. The DolDoc, Ctrls and
God registrations point to line 5 of the archived HolyC include files.
Profiler points to line 3 of the installed `Profiler.HC`. Use
`MN:DolDocHelpInit`, `MN:MakeCtrlsHelp`, `MN:MakeGodHelp` and
`MN:MakeUtils` to open the corresponding C++ code.

`RegExe` publishes the two install definitions with the temporary
document as their source. The name and line in the hash table stay
unchanged. When that file is absent, `Who` uses the same definition as
`MN:` for the displayed link. The two rows in `HI:Registry` then open
the separate `#define` strings in `Adam/InsReg.UCPP`. A real temporary
file takes precedence.

[HelpTopicsProbe.HC](../Linux/Fixtures/HelpTopicsProbe.HC) checks the
58 distinct help topics used on the distribution DVD. A public symbol
can appear more than once when topics overlap. The three older names
`Circular Queue`, `Doc` and `Math/CMathODE` open 74 source links between
them. The stock DVD reports `No Match` for these names. The native File
and Snd sections also list five public functions from the optional
`DskISO9660.HC`, `SndMath.HC` and `SndFile.HC` files. UnholyOS loads
the native versions of these functions at startup.

[BibleLinks.TXT](../Linux/Fixtures/BibleLinks.TXT) records the book's
first line, the search text, the line reached and the column for each
Bible link. These positions come from `EdLinkCvt` and `DocFind` on
Terry A. Davis's TempleOS 5.03 DVD in VMware. The test takes the links
from the distribution, including the supplemental files. It checks all
97 distinct links against the same plain text document. For a
verse range, the editor searches for the first verse.

When the live index has no matching entries, DolDoc can link to the matching
help sections in Terry A. Davis's original source. Unresolved `MN:` links can
use an unambiguous definition or declaration from that source.

The original navigation targets in `Linux/Fixtures/DocLinkSources` are
unmodified files by Terry A. Davis from the pinned [TempleOS source tree](https://github.com/cia-foundation/TempleOS/tree/c26482bb6ad3f80106d28504ec5db3c6a360732c).
The changelog link to `Profanity` opens the original
`Demo/AcctExample/TOS/TOSMisc.HC` from [TempleOS 5.02](https://github.com/cia-foundation/TempleOS/blob/4b32f058d593619fc898a0827f9ce582002905b2/Demo/AcctExample/TOS/TOSMisc.HC).
The pinned release had removed that function. The historical file is
packaged for this link and stays out of the live symbol and topic indexes.

The distribution installs all 111 HolyC sources, headers and project files
from Terry A. Davis's `Kernel` and `Compiler` trees at their original paths
with a `.Z` suffix. This includes the five headers used by `StartOS.HC`
and the two projects that include them. `Sup1Utils/SortHeaders.HC` opens
`Kernel/KExts.HC.Z`, `Compiler/CExts.HC.Z` and `Adam/AExts.HC.Z` by name.
`make test-supplemental-media` compares the expanded project files and
their copies under `/Doc/Source` with the pinned inputs, then compares
the RedSea and FAT32 files. It also checks the target files, search
occurrences and line numbers of literal `FI`, `FF` and `FL` links into
these two trees. This checks source text on disk. The editor tests open
selected links on both media.

The distribution also installs all 132 HolyC sources and headers from
`Adam`. The startup and optional projects already supplied 58. The
distribution adds the other 74 as compressed files, including the
declarations from `God/GodExt.HC` and `DolDoc/DocExt.HC`. The original
startup profiles keep their own copies of Adam. `make test-reference-files`
checks the installed files against the pinned tree or the reference DVD.
`make test-supplemental-media` also compares all 87 archived Adam sources
with their installed copies, including the bytes after a DolDoc terminator.

The compiler's live records, `#help_file` entries and both module maps
point to installed project files. `MN:DocSave` opens line 56 in
`Adam/DolDoc/DocFile.HC.Z`. Clearing a live link lets the symbol index
locate the translated body in `Adam/DolDoc/DocFile.UCPP`. An explicit
`FI:::/Doc/Source/Adam/DolDoc/DocFile.HC` still opens the original archive.

`make test-doldoc-help` passes file links from the DVD to `DocLinkChk`.
It keeps plain tags separate from `FI:` arguments and resolves relative
links from the directory of the document that contains them. For a line
link, this checks that the file exists. The test uses `Ed` for searches
and reads selected source lines after `EdLinkCvt` resolves them.
It also reads fixed targets inside quoted HolyC and C++ strings. For
each distinct `MN:` target the test requires a positive line number and
a file on the DVD. As in `DocLink.HC::DocLinkChk`, the search includes
parent directories for the factory copies of Home files.

Two printed links need special handling. In `Adam/ABlkDev/DskPrt.HC`
the second quoted string follows the label without an `A=` flag.
`DocPlain.HC::PrsDollarCmd` has already consumed the tag, so the stock
DVD tries to open a file called `BootMHDZero`. The native warning adds
`A=` and keeps the visible text. Its manual link opens the HolyC
definition in `Adam/Opt/Boot/BootMHDIns.HC`. `MN:BootMHDZeroCpp` opens
the corresponding native body. The test captures the warning on the
boot DVD, where the device type rules out partitioning.

The first link in `Demo/DolDoc/TextDemo.HC` uses the same older syntax.
`DocEntryLink` still returns the bare tag `Genesis,1:1`. In this case
`EdLinkCvt` can recover the destination. It accepts a name from
`ST_BIBLE_BOOKS`, a comma and two positive decimal numbers separated by
a colon. It leaves explicit link types and valid filenames alone.
The demo's second link already supplies `BF:Genesis,1:1`. The test
runs the original demo and checks that both links select the same
book and verse. Both original HolyC files remain unchanged.

On the stock DVD, both spellings of the link to `~/Registry.HC` fail.
`RegDft` in `Adam/ARegistry.HC` creates the registry on writable media.
The DVD test checks that DolDoc still looks for it in the boot drive's
`Home` directory.

An explicit archive link still opens its copy. The index resolves native
definitions before sending remaining HolyC links to the installed files.
For example, the link in `Kernel/KStart16.HC` opens the `KStart16` include
in `Kernel/Kernel.PRJ`. The original `Kernel/KLoad.HC` names drive D in
its link to `CPatchTableAbsAddr`. When reading the installed project on
another boot drive, DolDoc tries that project's `Kernel/KStart32.HC` if
the file on D is missing.

`make test-compiler-headers` builds two projects on a RedSea RAM drive.
Both include the five startup headers with the import options from
`Compiler/Compiler.PRJ`. The second project includes `Adam/AExts.HC`,
`Adam/Gr/Gr.HH`, `Adam/Gr/GrExt.HC`, `Adam/God/GodExt.HC` and
`Adam/DolDoc/DocExt.HC` in the order used by `MakeAdam.HC` and its includes.
The test rejects missing include diagnostics even if `Cmp` returns zero.
After loading the module it checks a sprite record, a matrix copy, two
independent FIFOs, line selection and a DolDoc save and reload. A local
macro renames the module's `god` instance so the test can release its
two queues without touching Adam's queues. The native desktop continues
to initialize its own declarations at startup.

`Linux/Bootstrap/DocLinkIndex.cpp` builds the lookup indexes.
For compiler functions that take a `CCmpCaller` reference, the HolyC
name opens the translated body in the corresponding source file.
For example, `MN:PrsType` opens `PrsTypeLinked` in `Compiler/PrsVar.UCPP`.
`MN:PrsTypeCpp` opens the C++ entry point and `MN:PrsTypeHC` opens
the assembly adapter in `Compiler/PrsVar.asm`.
The index also follows a C++ adapter that calls a single function of
the same base name in the same file, optionally after an argument check.
For example, `MN:DocBinPtrRst` opens the body in `Adam/DolDoc/DocBin.UCPP`
and `MN:DocBinPtrRstCpp` opens its adapter. The index leaves adapters
with additional statements in place.

When a global has a live HolyC source link, `EdLinkCvt` follows it first.
For example, `MN:winmgr` opens Terry A. Davis's `Adam/Win.HC`. With the
live link cleared, the same name opens the aligned definition in
`Adam/Win.UCPP`. The index reads global names from native declarations,
including arrays and lists such as `efi_stretch,efi_dim` in
`Kernel/KeyDev.UCPP`. It skips anonymous namespaces and uninitialized
external declarations. `Linux/DocLinkAnchors.tsv` supplies the remaining
explicit targets. The builder checks each anchor against its source file.

The DVD and hard drive also carry the boot loader, EFI entry and the two
build tools under `Compiler/Native`. These sources sit outside the kernel
and compiler link maps. Both image builders read the same ordered list of
uncompressed sources. `make test-supplemental-media` compares each file
with the checkout and compares the two installed copies.

The FAT32 reader in Terry A. Davis's `Kernel/BlkDev/FileSysFAT.HC`
reads 13 characters from the first long-name slot and 12 from the next.
To fit that limit, `MN:NativeKernelImageFileCpp` opens
`Compiler/Native/NativeKernelImageIO.UCPP`. The guest installer copies
this file with the same name as the DVD.

`MN:DefineLoadCpp` and `MN:DefineLstLoadCpp` open the function names in
`Kernel/KDefine.UCPP`, where each return type occupies the preceding
line. The `HC` suffix selects the assembly entry in `Kernel/KDefine.asm`.
`MakeBoot` publishes 29 live labels from the four BIOS loaders. Their
`MN:` links open the corresponding `::` declarations in the installed
`BootDVD.HC`, `BootHD.HC`, `BootMHD.HC` and `BootMHD2.HC`. TempleOS
sometimes records the following line as the lexer advances. UnholyOS
records the line that declares the label. Names private to the NASM
implementation, such as `MN:BDVD_READ_MSG`, still open the assembly.

Terry A. Davis's `EdLinkCvt` in `Adam/DolDoc/DocLink.HC` follows the
source link on a live symbol. UnholyOS also indexes native assembly
names that have no HolyC declaration. For example, `MN:FMFilesFind`
opens the `SPRITE_DRAW_IMPORT` call in `Adam/ABlkDev/FileMgr.asm`.
When an import and a C++ function share a name, the function takes
precedence. This keeps `MN:MemberMetaDataCpp` in `Compiler/LexLib.UCPP`.
The numbered entry and return helpers open their respective labels
in `Kernel/KernelA.inc`. The DVD test compares the path and line from
`EdLinkCvt` with 141 import calls, 39 frame entries and 236 other
assembly definitions on the disc.

Terry A. Davis's `Kernel/Sched.HC` jumps to `RESTORE_RSI_TASK` from
several branches. `MN:RESTORE_RSI_TASK` opens the label in
`Kernel/Sched.asm`. This also works for an assembly entry created by
a macro, such as `GrPeekWindowHC`, and for field offsets and boot
defaults such as `CTask_WIN_LEFT` and `KCFG_MEM_INIT`. These names
are editor destinations only. The index leaves out dot labels, macro
parameters, register-relative aliases and names with multiple local
definitions such as `CDC_WIDTH`.

The index matches a HolyC header macro to a constant in the corresponding
`.UHPP` when the name and value agree and the declaration is unique.
A local constant in a `.UCPP` file cannot replace a header macro.
The DVD index points `ACD_WORD_FILENAME` to `Kernel/KernelA.UHPP`.
A live HolyC source link still takes precedence when its file exists.
An explicit `FF:::/Kernel/KernelA.HH,ACD_WORD_FILENAME` opens the
original declaration.

The index uses native header constants before local assembly definitions.
For example, `MN:BOOT_DVD_RELOC_BASE` opens the second declarator in
`Kernel/KStart16.UHPP`. `MN:BOOT_RAM_BASE` still opens the HolyC definition
in `Kernel/KernelA.HH`. A comma inside a quoted string or nested expression
does not start a new declaration. The linker names `kernel_exports` and
`kernel_native_exports` open their table definitions in
`Kernel/KLoadExports.UCPP`.

Terry A. Davis's `Kernel/KCfg.HC` defines the ten configuration options
and their count. Their `MN:` links open the enum in `Kernel/KCfgImage.UHPP`.
`CFG_HELP` shares the value 10 with `CFG_OPTIONS_NUM` but has no entry
in that enum, so it opens its own definition in `Kernel/KCfg.HC`.
The directory sort keys `SK_NAME` and `SK_CLUS` open the enum beside
`DirFilesSortKey` in `Kernel/BlkDev/DskDirA.UCPP`.

`Kernel/KMathB.asm` uses `LIN_CONGRUE_A` and `LIN_CONGRUE_C` from
`Kernel/KernelA.inc`. The index selects a file-wide NASM definition
only when the name is unique and the value matches `Kernel/KMathB.HC`.
An explicit link to the original HolyC file still opens that file.

`make test-doldoc-help` extracts literal `FF:::/`, `FA:::/` and `PF:::/`
targets from the DVD documents, sources and project files. It calls
`Ed(link,EDF_BAIL)` in the guest. This lets the editor find escaped text
and anchors in parsed entries. For example, the link in
`Demo/Graphics/SpritePutExt.HC` searches for `BP=""` in
`Doc/DolDocOverview.DD`. The DVD and hard-drive tests also compare the
boot drive and complete path returned by `DocLinkFile` for each expected
source. These comparisons run in batches alongside interactive link checks.

Terry A. Davis's `Adam/DolDoc/DocLink.HC` uses the calling task's heap
for ordinary file links. Only the Bible lookup in `DocLinkFile` passes
`mem_task` to `StrNew`. The guest test
[LinkHeapProbe.HC](../Linux/Fixtures/LinkHeapProbe.HC) passes an empty
heap to both forms. It checks that the file path still belongs to the
caller and that the Bible lookup raises `OutMem`.

The probe also requests an existing line, the current directory, a source
filename, an editor link and all six editor status strings on that heap.
It installs a known source location on its own function for the two
address lookups and restores the original metadata afterwards.
`make test-storage-services` checks all eleven exception tags and the
final heap and pool locks.

`Adam/DolDoc/DocLink.HC::DocEntryLink` selects the auxiliary string
before the tag. When the selected field is null, `StrNew` still allocates
an empty string on the document heap. A link with neither field flag
returns null. `DocEntryLinkProbe.HC` checks those cases, copy ownership
and the two `OutMem` paths on an empty block pool.

An allocation failure in `DocEntryLink` leaves the caller holding the
document lock in both `DocPutKey` (F5) and `LinkChkDoc`. The catch in
`DocEntryLockProbe.HC` checks the owner before the probe unlocks the
document. `LinkNameFrames.HC` checks the strings, their release order
and live callers through a nested manual link, `DocOptEntry` and
`LinkChkDoc`. The fixtures run on the boot image and in the paired
VMware document test.

The `KW_INCLUDE` branch of `Compiler/Lex.HC::Lex` applies `ExtDft` and
`FileNameAbs` before attaching a document. At that point in `Lex.UCPP`,
`LexIncludeFile` also checks for the [old supplemental paths](Supplemental.md).
`DocSupplementalSource` in `Adam/DolDoc/MakeDocHelp.UCPP` shares these
destinations with the editor. It accepts only the six known names on the
boot drive, with no extension, `.HC` or `.HC.Z`. The installed file must
exist. File searches, writes and directory listings keep the actual disk
layout.

The index covers the pinned Adam, Compiler and Kernel HolyC sources.
The RedSea and FAT32 image builders use the same lists of compressed
project files. The index prefers a function body over its
prototype. Where two versions exist, it follows `Adam/MakeAdam.HC` for
`ASnd.HC` and `Kernel/Kernel.PRJ` for `KMain.HC`. The disk helpers and
partition constants follow `MakeABlkDev.HC` to `DskChk.HC` and `DskPrt.HC`.
`GR2MV` and `MV_FILE_MAX` follow `MakeGr.HC` to `ScrnCast.HC`. Names unique
to the older files, such as `ChkDsk` and `PrtDsk`, open those files in
`Adam/ABlkDev`. The index omits ambiguous names of equal priority unless a
documented anchor resolves them.

For a routine in a translated HolyC implementation, the index looks for its
definition in the corresponding `.UCPP` file. It prefers an `extern "C"`
entry point with the original name or a `Cpp` suffix. For example,
`ICU8` points to `ICU8Cpp` in `Compiler/BackLib.UCPP`, which also has a
private `ICU8` helper. Without an entry point, a unique C++ definition
such as `SysGrInit` in `Kernel/KMain.UCPP` supplies the target. The index
ignores forward declarations and keeps the original source when two
definitions have equal priority. When the corresponding C++ file has no
definition, a unique exported label in the matching `.asm` file supplies
the target. This covers assembly routines such as `BIOSTotalMem` and
data such as `CMP_TEMPLATES`. The index also checks the `HC` suffix on
exported labels. `LexDocRead` opens the body in `Compiler/Lex.UCPP`,
while `LexDocReadHC` opens the adapter in `Compiler/Lex.asm`.

Some C++ helpers return failure where the HolyC entry raises an exception.
For example, `Kernel/KUtils.asm` calls `FBlkReadGuestCpp` from `FBlkReadHC`.
When the live `FBlkRead` declaration is unavailable, the index follows
that call to `Kernel/BlkDev/DskCFile.UCPP`. It requires a unique exported
`HOLYC_CPP` wrapper and a matching guest definition in the translation of
the original HolyC file. The exact names `FBlkReadCpp`, `FBlkReadGuestCpp`
and `FBlkReadHC` still have separate destinations.

When Adam loads the HolyC file, the unsuffixed name stays with the
program. For example, [ODECashKarp](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Adam/AMathODE.HC#L488)
has three source links. `MN:ODECashKarp` opens the HolyC function.
`MN:ODECashKarpHC` opens the assembly entry.
`MN:ODECashKarpCpp` opens the definition in `Adam/AMathODE.UCPP`.
The earlier `ODEOneStepCpp` and `ODERK4OneStepCpp` links now open their
loops in `Adam/AMathODE.asm`. The `ODEAdvance` and `ODEMPDerive` aliases
lead to the update and worker code that replaced the private adapters.
The index follows `HOLYC_CPP`, `HOLYC_COMMAND` and `MESH_ENTRY` when the callee has
a unique C++ definition in the corresponding source. A real symbol
with the `Cpp` suffix keeps its own entry. The guest checks all three
spellings for this function, `GrPlot1` and `MeshInit`. It also shadows
`GrPlot1Cpp` in the task hash table and checks the local source link.

The nine `HEAP_ALLOC_HOLYC` wrappers in `Kernel/Mem/MAllocFree.asm`
pass the original frame and a two-argument call site to the function
named by their second argument. The six direct callers enter `_MALLOC`
with the requested size and the original task or heap. `ACAlloc`,
`AMAllocIdent` and `AStrNew` call `CAlloc`, `MAllocIdent` and `StrNew`
with `adam_task`. A heap hook sees each intermediate call and can read
the arguments from the stack. `HeapFrames.HC` checks eleven requests,
including two null strings and the extra space for aligned allocations.

The index follows the C++ function in the translation of Terry A. Davis's
`Kernel/Mem/MAllocFree.HC`. For example, the fallback for `CAlloc` opens
`CAllocOrThrowCpp`. A direct link to `CAllocCpp` opens the native helper
and `CAllocHC` opens the assembly wrapper.

`make test-supplemental-media` checks the destinations for 20 disk
functions, `DocWrite` and the nine heap wrappers on the installed media.
`make test-doldoc-help` follows the live HolyC links and temporarily
clears the source links of `FBlkRead` and `CAlloc` to check each fallback
file and line in the editor.

`OriginalSource` groups split implementations by the file they translate.
For example, `MenuNewSub` belongs to `Adam/Menu.HC` and now opens
`Adam/MenuParse.UCPP`. This also keeps private records such as `CRILex`
in the same source group as the HolyC declaration. Explicit anchors
select the overload of `FMRebuildDoc` that updates the caller's document
and the branch writers `DocTreeWriteJoin` and `DocTreeAppendJoin` in
`Adam/DolDoc/DocTree.UCPP`. The corresponding `HC` symbols point to the
six-argument adapters in `Kernel/KUtils.asm`.
`ISO1FilesFind` opens the recursive directory search in
`Kernel/BlkDev/FileSysISO.UCPP`. The other overload supplies the initial
parent and depth.

For numeric `#define` lines in archived implementations, the index checks
the matching native file and header. It follows a unique integer constant
or anonymous enum member only when the name and value agree. This includes
the three job results in `Kernel/Job.UCPP` and the `size_t` constants in
`Kernel/StrPrint.UCPP`, `Kernel/KDbg.UCPP` and `Adam/Opt/Utils/FileBMP.UHPP`.
The index also compares signed decimal values, plain filename strings
and offsets such as `DOCT_ERROR+1`. A different base name or offset,
an escaped string or an expression such as a bit shift keeps the original
link. The shared declarations in
`Compiler/CompilerB.UHPP` include the 23 `SLASH_OP_` encodings in the
order used by `Compiler/BackLib.HC`. The nine `MODR_` values stay next
to `ICModr1` in `Compiler/BackLib.UCPP`. Explicit file links still open
the original HolyC definitions.

The media test checks 42 Adam constants in the native index. These
include the File Manager actions, sprite and highlighting choices,
DolDoc hash types, waveforms, registration actions, hash report limit
and the Bible and registry filenames. With the live `FMR_HELP` link
cleared, `EdLinkCvt` finds the action in `Adam/ABlkDev/FileMgr.UCPP`.
Restoring the link takes the editor back to Terry A. Davis's
`Adam/ABlkDev/FileMgr.HC`.

The editor follows a live symbol's valid source link first. For example,
`MN:LexGetChar` opens the adapter in `Compiler/Lex.asm` while the index
records the body in `Compiler/Lex.UCPP`. File links to `Kernel/KMain.HC`
still open the original. An installed HolyC file keeps its own symbols,
including classes such as `CMusicGlbls` in `Adam/ASnd.HC`. Explicit
anchors take priority in the index.

In an installed program, `Compiler/Asm.HC` exports a double-colon
label even inside an `asm` block. The source index points `MN:_BEEPS`
to the label on line 14 of `Demo/Asm/AsmAndC1.HC` and `MN:Beeps` to
its `_extern` declaration on line 38. The binding must name a label
in that file. Single-colon labels such as `S1_DAP_BUF` in `NewOS.HC`
stay private. The HolyC scan follows the nested comment rule at
`lex_check_comment` in `Compiler/Lex.HC`.

In `Kernel/Mem/MAllocFree.asm`, `_MSIZE`, `_MSIZE2` and `_MHEAP_CTRL`
each start at a different `HEAP_QUERY` call. The symbol index and the
kernel address map use those three lines. The live `MN:MSize2` link
keeps its HolyC declaration in `Kernel/Mem/MAllocFree.HC`.

In `Kernel/KMathB.asm`, each `RAND_ENTRY` emits two labels at one
address. The symbol index and address map both point to the macro call.
`MN:RandI16HC` and `MN:RandI16Cpp` open that line. The live `MN:RandI16`
link and the explicit file link `FI:::/Kernel/KMathB.HC` still open the
archived HolyC source.

`Linux/Bootstrap/AssemblyEntry.hpp` identifies NASM macros whose first
argument names the entry point. The symbol index and the native address
map use the same list. For example, `_FLOOR` opens the `F64_ROUND` call
with the floor rounding mode. The other three rounding modes each open
their own call. The media test compares all 29 such targets for rounding,
exponentials, logarithms, memory fills, port transfers, exchanges and
hexadecimal output with the kernel map on the DVD.

The four progress records in `Kernel/KStart32.asm` have separate labels
for all 20 fields, as in `Kernel/KStart32.HC`. Their offsets and total
size stay the same. `SYS_PROGRESS3_DESC` opens the third description
buffer, while `progress3_desc` retains its HolyC declaration. The index
reads `_extern` data declarations in headers, including array names on
the line after the exported label in `Kernel/KernelB.HH`. The page
table and block pool labels from the same original file open their
storage in `Kernel/Mem/PageTables.asm`. The task, CPU and semaphore
aliases open `Kernel/KGlbls.UCPP`.

For a HolyC class or union with one matching native definition, the index
points to its `.UHPP` record. Forward declarations do not count. The
`CCodeCtrl` and `CIntermediateCode` links open the ABI records in
`Kernel/KernelACompiler.UHPP`. The optimizer uses different structures
with the original names. The link for `intermediate_code_table` opens the
table in `Compiler/CInit.UCPP`.

The native index also accepts C++ class definitions and records with
a single named base. For example, `MN:CCodeOut` and `MN:CStoreOperand`
open their definitions in `Compiler/CompilerB.UHPP`. The latter derives
from `CIntOperand`. Both definitions have separate entries.

The index also records named enums and types defined only in an
implementation file. `MN:CAsm` opens the class in `Compiler/AsmNative.UCPP`
and skips its two forward declarations. `MN:CLoadError` opens the enum
in `Kernel/KLoad.UCPP`. A private type needs a unique name to get a new
link. `MN:CExtent` still opens `Kernel/BlkDev/DskAHCIImage.UHPP`. Use
`FF:::/Adam/Opt/Boot/BootEFI.UCPP,CExtent` for the packed EFI record.

As in `Adam/DolDoc/DocLink.HC`, `EdLinkCvt` returns the converted target
of an `MN:` link without parsing its type a second time. A live source
location takes precedence. When a kernel export points at the exact
file and line indexed for its `HC` adapter, `EdLinkCvt` looks up the
function name separately. For example, `MN:ISO1FilesFind` opens the
directory walk in `Kernel/BlkDev/FileSysISO.UCPP`. The debugger and
`MN:ISO1FilesFindHC` still use `Kernel/BlkDev/FileSysISO.asm`.
`DocLinkSymbolModule` also searches the sorted index by name when the
live source file is missing.

`Linux/Bootstrap/DocBindings.hpp` reads the compiler bindings and the
kernel exports. For an exported command without a HolyC declaration,
the index follows `HOLYC_CPP NameHC,NameCpp` to the unique C++ body.
For example, `MN:ACDictGen` opens `ACDictGen.UCPP` and
`MN:ACDictGenHC` still opens the assembly wrapper.

A module name such as `__unholyos_holyc.CAddGuest` can share its
first machine instruction with other entries in a NASM macro.
`DocManualSource` uses the indexed definition when the live debug
map names the same file. This opens `CAddGuestHC:` in
`Adam/AMath.asm` for the manual link. An `AD:` link still uses the
instruction line from the running image.

`make test-supplemental-media` checks the installed symbol and topic
destinations against their source lines and looks up literal `A="MN:…"`
identifiers in the text sections of HolyC and DolDoc files. This scan
does not evaluate generated links or run the editor.

The DVD index follows indented defines and the instance at the end of
a class declaration. In `Adam/Gr/GrGlbls.HC`, `MN:GR_SCRN_ZOOM_MAX`
opens line 36 and `MN:gr` opens line 43. The native definitions of
`god` and `doldoc` live in `Adam/God/GodExt.UCPP` and
`Adam/DolDoc/MakeDoc.UCPP`. For `DefineLoad`, `DefineLstLoad` and `DefinePrint`,
the index uses the line containing the literal first argument, even
when the name starts on the next line. A generated name still needs
the caller address recorded by `Kernel/KDefine.HC`.

`Kernel/KernelA.inc::HC_DEFINE_LISTS` emits one call per
`CDefineListInit` row. A local label at the return address lets
`Linux/Bootstrap/MakeBIN.cpp` map the call and its return address to
that row in the corresponding `.UCPP` file. The four top-level
calls in `GrPalette.UCPP`, `InsReg.UCPP` and `GodSong.UCPP` keep the
line of the direct `DefineLstLoadCpp` call at the saved address.
`DocIndexProbe.HC` opens all 37 lists through both `MN:` and the
stored `AD:` link. Both must reach the same file and line.

`Adam/InsReg.HC` writes the registration definitions into the registry
and runs them from a document. If the temporary source is missing,
`MN:INS_REG_MACHINE_NUM` and `MN:INS_REG_PERSONAL_INITIALS` open the
corresponding format strings in `Adam/InsReg.UCPP`. The account demo
has separate copies of these names.

`Linux/Bootstrap/MakeBIN.cpp` matches an exported assembly label by
section, offset and name. `MN:PUT_CHARS` and `MN:PUT_STR` now open
separate labels in `Kernel/StrA.asm` even though NASM attributes both
first instructions to a shared macro. The instruction rows remain
available for address lookups and stack traces.

For globals declared in Terry A. Davis's `Kernel/KernelC.HH`, the live
symbol carries the header's help category and visibility. Its source
link opens the definition in `Kernel/KGlbls.HC`. For example,
`MN:rev_bits_table` opens line 12 and `MN:set_bits_table` opens line 13
of the same declaration. The DVD index covers all 31 names in that
file, including the internal `pow10_I64` table. It points to
`Kernel/KGlbls.UCPP` except for `keydev`, which lives in `Kernel/KeyDev.UCPP`.

[DocGlobalLinksProbe.HC](../Linux/Fixtures/DocGlobalLinksProbe.HC)
opens 20 of these links with `EdLinkCvt` and reads each definition with
`DocLineRead`. The original DVD and both native builds printed
`Global links FFFFF DONE` under QEMU. Both native builds also printed
that result on VMware Workstation with one CPU and 1 GiB of RAM.
Run `make test-doc-callbacks` for the guest checks and
`build/Linux/TestBoot --doc-global-links-reference qemu-system-x86_64 TOS_Distro.ISO`
for the original DVD.

`Compiler/PrsStmt.HC` calls `HashSrcFileSet` in `PrsFunJoin` while
the current token is `(`. If the next character is a newline,
`Compiler/Lex.HC` has already counted it. For example, `MN:Bsf`
selects line 10 of `Kernel/KernelB.HH`, where its argument starts.
`MN:StrLen` selects line 61, where the whole declaration fits on one line.

The first lookup that needs `::/Doc/Source/Symbols.TXT.Z` can keep the
expanded text in Adam's heap. A reader takes ownership until it has
copied the destination. Concurrent readers can load their own copies.
Only one copy survives after they finish.

On a read-only ATAPI boot the index belongs to a device and a disk
cache revision. `DskCacheInit` and `DskCacheInvalidate2` advance the
revision even when sector caching is off. After `DskChg`, the next
lookup reads the mounted disc. Live HolyC links still take precedence.

On writable media `FileReadStored` follows the resident, alternate name
and parent searches in Terry A. Davis's `Kernel/BlkDev/DskFile.HC`.
`DocSymbolIndex` compares the entire stored archive before it reuses
the text. An edit can keep the same cluster, timestamp and length.
`FileExpandStored` passes the actual byte count to the kernel decoder
on a miss. A missing file or damaged archive yields no destination.
Plain text uses the bytes just read.

`MapFileLoad` in `Adam/AHash.UCPP` loads binary maps under the owning
task's symbol table and relocates nonzero entries against the loaded
module's payload. It preserves an existing line table when another map
updates the symbol's source link. It rejects binary records whose line
range would extend beyond the allocated data. `Kernel/FunSeg.UCPP`
exports `SrcLineNum`, `SrcFileName`, and `SrcEdLink`. Native maps add an
address-ordered table after the compatible `CDbgInfo` record so repeated
and reordered source lines resolve at the instruction address. A NASM
wrapper resolves to its macro call in the assembly file. For NASM paths
that repeat the source directory, the map builder resolves the path
against the project root. Native rows use the export address as their
origin because `MapFileLoad` leaves the zero offset at `SYS_KERNEL`
unchanged.

Terry A. Davis's `Adam/AHash.HC::MapFileLoad` replaces the drive in a
tagged source link. When the native map supplies an assembly entry for
an existing `_extern` or `_internal` declaration, the loader resolves
the drive in the HolyC link it keeps. The assembly label retains its own
source. In both guests, `&MAlloc` and offsets 1 and 0x100 name line 387
of `Kernel/Mem/MAllocFree.HC.Z`. The line for `MemSetI64` in
`Kernel/KernelB.HH` is the end of its two-line declaration.
[DocNativeLinks.HC](../Linux/Fixtures/DocNativeLinks.HC) checks the
installed link, the address lookup and the text that the editor opens.

`SrcEdLink` resolves the filename and line with one `FunSegFind` search.
The two queries have different bounds in Terry A. Davis's `Kernel/FunSeg.HC`.
`SrcFileName` needs a mapped address at or below the requested byte within
the given count. `SrcLineNum` advances through gaps to the next mapped
line and then tests the count against that address. A zero count can
therefore yield a line number and no filename. The line check compares
the signed sum of the row address and count. The chained comparison in
`SrcFileName` uses that same sum as an unsigned bound. At `I64_MAX`
the original DVD can return a filename with no line. `SrcEdLink` then
uses line 1. [SourceRangeProbe.HC](../Linux/Fixtures/SourceRangeProbe.HC)
checks these bounds, duplicate addresses, a filename with a comma and
the fallback to a source link when a function has no line table. In that
case `SrcLineNum` copies the link twice and uses `StrLastRem` to extract
the number after the last comma. `SrcEdLink` copies the result into the
requested task's heap even when the caller uses the default task.

A map can end at a lower address than it starts. The first guess in
`SrcLineNum` uses the signed distance from the first row, the number of
rows and the signed distance between the endpoints plus one. The x87
sequence in [FunSeg.asm](../Kernel/FunSeg.asm) keeps the intermediate
values on the stack and converts the result with `FISTTP`, as in
`Compiler/BackFA.HC::ICFCvt`. The C++ code clamps the guess and walks
the line table in both directions. [SourceMapProbe.HC](../Linux/Fixtures/SourceMapProbe.HC)
checks descending addresses, a zero divisor and two `AD:` links that
land on different lines of the same function.

`FunSegFind` searches the current task's symbol tables in normal mode.
In debugger mode it searches each active CPU's task list, as in
`Kernel/FunSeg.HC`. It starts with a maximum offset of `0xFFFF`.
`HashFunSegFind` takes an unsigned bound from its caller. A bound of
`U64_MAX` admits a wrapped offset from a label above the requested address.
When offsets tie, the search uses the caller's lowercase flag and symbol
type. It takes the function's entry address for kernel and compiler PCs.
For code on the guest heap it also checks the original HolyC body retained
behind a native adapter. The scan prefetches a bucket eight slots ahead
and the next record in each chain. For a single kernel or compiler address
it can discard a distant entry before reading the function flags. A guest
heap address can still match a body far from its adapter.
The single-address search stops when a function whose name contains
lowercase letters wins at offset zero.
No later label or function can win that tie. An uppercase name, an
export or a nonzero offset still needs the remaining records. The two
addresses in a disassembly row share a complete walk.

The scan uses the two type bits to select the byte offset of `exe_addr`
or `val`. In [Kernel/FunSeg.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Kernel/FunSeg.HC#L10-L52),
a record with both bits takes the function address and follows the
export rule on a tie. A record with neither bit supplies no address.
Its offset of zero reads the existing chain link inside `CHash`. The
search discards that word even if it equals the target. Only the offsets
are constant. Each search reads the current names, flags and addresses.

After `HashTablePurge` the typed `FF` has no competing loader entry.
`%,p` prints `&FF`. [UtilityCallers.HC](../Linux/Fixtures/UtilityCallers.HC)
checks `FF`, `SU`, `S2T`, `GR2MV` and `U` at entry and one byte later.
It adds its own competing exports on the task's code heap and at `&FF`.
The order and spelling of the two records decide the winner in both cases.

Eight kernel labels have no function declaration in `KernelB.HH` or
`KernelC.HH`. These are `Bcd2Bin`, `NowDateTimeStruct`, `CFileNameTo`,
`DirEntryCompareClus`, `DirEntryCompareName`, `DirFilesFlatten`,
`DirFilesSort` and `RedSeaValidate`. Each name opens the HolyC definition.
The address opens its adapter in `Kernel/KUtils.asm`. The name with
`Cpp` appended and the target of the adapter's call both lead to the
native implementation. [DocNativeLinks.HC](../Linux/Fixtures/DocNativeLinks.HC)
checks all four destinations for each label.

`StrPrintFunSeg` writes numeric addresses, exports and `SYS_IDLE_PT` into
the caller's buffer. The short form `%,p` copies an unpadded name or
the fallback `.` directly when the destination has room. A function
still gets a temporary copy with an initial `&`. `OutStr` applies the
outer field width. In `Kernel/StrPrint.UCPP`, `OutPointer` uses local
buffers for `%p` and the `%P` DolDoc link. The native profiler receives
an owned string. [SegPrintProbe.HC](../Linux/Fixtures/SegPrintProbe.HC) checks
these formats, clipping and the two paths that raise `OutMem` on an empty
heap. The HolyC adapters for this group live in `Kernel/FunSeg.asm`.
The DolDoc index recognizes functions such as `OutPointer` with a
compiler attribute before their return type.

`SysGlblsInit` in `Kernel/KMain.UCPP` allocates the 256-entry function
segment cache. `FunSegCacheFind` in `Kernel/FunSeg.HC` compares
`time_stamp>tS+8.0`. The original DVD also accepts unordered x87
comparisons, including a signaling NaN. [SegEntryProbe.HC](../Linux/Fixtures/SegEntryProbe.HC)
checks ten timestamps, both ends of a range, the order of overlapping
entries and competing names across two hash tables.
The direct `FunSegCacheAdd` entry extends the debug range to include
the supplied address. Native lookup keeps a separate dispatch stub
outside that range. A cache miss leaves the caller's offset untouched.
`Compiler/KernelRecords.UCPP` exposes the packed `CDbgGlbls`, `CMPCrash`,
and `CFunSegCache` records through the typed `dbg` global. The HolyC
cache record declares a one-character name and reserves the remaining
bytes. The native record uses that same space as a 40-byte character
array.

`Kernel/KDbg.UCPP` follows `Kernel/KDbg.HC` for `ChkCodePtr`,
`ChkOnStk`, `UnusedStk`, `Caller`, `TaskCaller`, `StkRep`, and
`CallerRep`. NASM adapters in `Kernel/KDbg.asm` pass the HolyC frame
before entering C++. The compiler supplies `GetRBP` and `GetRSP` as
register reads and exposes `CTaskStk.stk_base` at byte 24. For a task
paused in `Yield`, `Kernel/Sched.asm` saves the shared `_RET` address
from `Kernel/KUtils.asm`. `TaskCaller` uses the return address at the
saved stack pointer in that case. The caller routines check the frame
address against both inclusive stack bounds. They can read a mapped
return slot above the limit. `StkRep` copies 32 words starting at the
stack pointer and uses a strict upper bound to highlight frame addresses.
If the snapshot crosses unmapped memory, UnholyOS leaves the unreadable
suffix zeroed. The reference assumes the full span is readable.

`Kernel/KTask.UCPP::TaskStkNew` follows `Kernel/KTask.HC::TaskStkNew`.
New tasks and calls that grow the stack use the task's ordinary data
heap. The stack takes all the usable bytes after the 24-byte `CTaskStk`
record. As in `Kernel/Mem/MemPag.HC::MemPagAlloc`, a matching free
block takes precedence over a fresh allocation even when its end falls
inside a 4 KiB page. Skipping that block consumed contiguous memory
that the later calls in `Demo/StkGrow.HC` could need.

In Terry A. Davis's `Kernel/KTask.HC`, allocation can raise `OutMem`
before `TaskInit` assigns the result to a task field. The HolyC entries
for `TaskInit` and `TaskStkNew` preserve that behavior. If the bucket
allocation fails, the table header stays on the task heap. On success
`TaskInit` looks up the home drive in `blkdev.let_to_drv` even if the
task already holds a different drive with the same letter.
`Kernel/KStart64.asm` calls `TaskInitBoot` for Adam before it sets FS.
That entry returns null on failure so startup can still reach
`TaskInitFailed` without an exception handler.

The HolyC entry for `Spawn` passes the caller's frame to its C++ body
after the seven arguments and the native calling convention flag.
`TaskInit` passes the task itself to the allocators, as in
`Kernel/KTask.HC`. A heap hook can read that argument even when the
task's code and data heaps are the same. `Kernel/KernelACompiler.UHPP`
converts the arguments after the first to 64-bit words before calling
`CExeFrame::InvokeWords`. Calls with the same number of arguments can
share the conversion to the HolyC stack layout. Each assembly entry
keeps its own return address for `Caller`.

`Linux/Fixtures/TaskHeapProbe.HC` calls both HolyC entries on a detached
task. It limits the block pool to fail each allocation in turn, then
checks the exception, task fields, heap usage and lock bits. It also
checks the home drive and stack on successful calls.

`ICAdd` in [PrsLib.UCPP](../Compiler/PrsLib.UCPP) records the lexer
line on each instruction. `COCCompileLinked` runs the passes in
[Terry A. Davis's order](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/PrsLib.HC).
The final pass in [OptPass789A.UCPP](../Compiler/OptPass789A.UCPP)
records the first address emitted for each source line. Folded
operands can leave empty slots. JIT functions keep the map in memory
and AOT modules save it on disk. The separate indexed emitter records
child expressions in `BackCNative.UCPP` and `CompilerB.UHPP`.

Direct `OptPass` calls keep the HolyC entry frame. When a parser
calls a pass through C++, `CCmpCaller` supplies the corresponding
HolyC names. The shared checks for leftover operands and missing
instruction handlers report the pass that found the error.
[OptimizerCallerProbe.HC](../Linux/Fixtures/OptimizerCallerProbe.HC)
checks both the printed chain and the saved exception addresses.
The JIT and AOT paths through `IC_ASM` copy the block and update its
addresses before they patch the operands. Out-of-range displacements
report `CmpFixUpJITAsm` or `CmpFixUpAOTAsm` followed by `OptPass789A`,
as in [CMain.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/CMain.HC#L174)
and [OptPass789A.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/OptPass789A.HC#L307).

### HolyC definitions and native addresses

`Linux/Fixtures/ReferenceMaps/Kernel.MAP` and `Compiler.MAP` are the
unchanged maps from Terry A. Davis's [TempleOS kernel](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Kernel/Kernel.MAP)
and [compiler](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/Compiler.MAP).
Their SHA-256 digests are `e991bcabad4bde3ce9825be54bc2236574920b55c418affa7f06a22e3c9379ce`
and `ac881d550a8f5bfe08880c2f4afb9d2d330505b47451c0a987873ebab0f96659`.

`Compiler/CHash.HC::MapFileWrite` associates a function's name and
definition with a binary line table. The host reads the 599 kernel
and 269 compiler function links up to the first zero in each fixture.
It matches the names across both modules because the native kernel
exports `HashEntrySize` and the compiler module exports `DVDImageRead`,
`DVDImageWrite` and `DVDImageWriteTask`. The build generates fresh line
tables and address ranges from the linked objects.

After `MakeHome` loads both maps, `Ed("MN:JobRunOne")` opens the original
`::/Kernel/Job.HC.Z` at line 269.
`Ed("MN:JobRunOneHC")` opens the NASM adapter. The native source rows
retain the assembly and C++ positions that `SrcFileName` and `SrcLineNum`
use for machine addresses. The classic table gives the starting HolyC
line for these exports. It cannot describe every instruction in HolyC.

The native ISO includes `Kernel/Kernel.MAP.Z`, `Compiler/Compiler.MAP.Z`,
and their source files. `Linux/Bootstrap/MakeBIN.cpp` produces the same DolDoc map
format used by `Compiler/CHash.HC`. For the kernel it reads the ELF export
descriptions that also supply the boot patch table. For the compiler it
uses the TOSB payload layout and export bindings. `Linux/Bootstrap/SourceMap.hpp` reads the
outermost DWARF source positions through binutils. The native rows can
name multiple files within one export.

`Adam/AHash.HC` installs the link from a tagged DolDoc entry even when
it has no binary attachment. The maps use these plain links for data
labels. Each link names the definition in `Doc/Source/Symbols.TXT.Z`.
For example, `cmp_templates` opens its declaration in `Compiler/CompilerB.UHPP`
and `CMP_TEMPLATES` opens the table in `Compiler/Templates.asm`.
`KbdTableLinks` sets the five scan table links before Adam starts. The
kernel map leaves them pointing into the original `Keyboard.HC`.

The ten DolDoc adapters in `Adam/DolDoc/MakeDoc.UCPP` also have instruction
rows. Only the map includes them at build time. `KMain` publishes the
exports after loading the compiler, as required by `Compiler/CExts.HC`.
`HomeExports` gives each immediate label its own copy of the source link.
In `Adam/Opt/Boot/BootRAM.HC`, the two `_HI_` labels open the assembly
and the two typed calls open their `_extern` declarations.

Private C++ functions and generated assembly adapters have no entry in
the HolyC export table. Their addresses used to pick up the nearest
export's name. An exception in `FileReadGuestCpp` could name a write
routine, and `CallHolyC1` could appear as `InSetMs`. The kernel map now
stores the private ranges in the binary attachment for `SYS_KERNEL`.
The compiler map uses `__unholyos_sysv.ExePutS`. Both keep the original
`CDbgInfo` and the export's native rows at the front. An `NSB1` footer
locates the sorted directory and its module offsets. The loader still
relocates only the classic line array.

`Kernel/FunSeg.UCPP` finds the live attachment in the calling task's
hash chain. It subtracts the module base and searches the directory
for an exact range before printing a private name or following an
address link. `Ui` reuses both matches while it prints one instruction.
An alias at a public entry retains the public map. Neither the directory
nor a source lookup adds entries to `HashFind` or increments an export's
use count. Without these maps, `FunSegFind` still supplies the names.

The address example in `Doc/DolDocOverview.DD` uses `AD:0x11000`.
Terry A. Davis's `Adam/DolDoc/DocLink.HC::EdLinkCvt` evaluates the
expression and passes the result to `Kernel/FunSeg.HC::SrcEdLink`.
The 5.03 DVD opens `Kernel/KHashB.HC`. The native instruction at that
address changes as the kernel grows. [DocNativeLinks.HC](../Linux/Fixtures/DocNativeLinks.HC)
checks the loaded address and reads the line the editor opens.
The assembly ranges for `FileGuard` and `FileCleanup` include the
exception handlers at the ends of both routines. Both kernel exports
open `Kernel/BlkDev/DskCFile.asm`.

`ClusNumNext`, `ClusBlkRead` and `ClusBlkWrite` in
`Kernel/BlkDev/DskClus.asm` include the catch, unlock and callback code
after the main call. When the guide address landed on the return from
the `ClusBlkWrite` handler, an unsized label left that instruction
outside the source map. The map test checks both ends of each routine.

The adapter for `LexExcept` keeps its print callback and the call to
`ThrowHC` in its public range. The probe opens the push at offset 120,
the call at 127 and the last byte of `UD2` at 133 in
`Compiler/CExcept.asm`. Offset 134 starts the private `LexBootDbg`.
The same probe checks the final instructions in `BlkRead`, `BlkWrite`,
`StrPrintJoin` and the idle loop before `SYS_IDLE_PT`. A leading
`HC_FRAME_SETUP` can point to `Kernel/KernelA.inc` in the assembler's
line table. For both public and private functions the map uses the
entry label until the first instruction in the assembly file.

Clang gives some local callbacks names such as
`DocEntryRun::$_1::__invoke`. A dollar sign starts a DolDoc command.
The private directory stores the containing function's name and the
callback's own addresses and source lines. Clang also emits shared
instruction sequences with no line number. Those have no single source
location to put in the map.

When Adam compiles a function such as `KeyMap`, `BindNativeEntry`
redirects calls to the assembly adapter. `HashTablePurge` can then
remove the loader export. A link to the function name, its entry point
or the retained HolyC body still opens `Adam/Training.HC`. An address
inside the adapter opens the corresponding macro in `Adam/Training.asm`.
The module map keeps a second, address-ordered set of rows for public
macros. Its optional `NSA1` prefix precedes the private functions.
The lookup checks the live entry address against the start of the
range. A zero line marks a gap. The compiled function keeps its
original `CDbgInfo` allocation and line numbers.

An adapter with a different export name can survive the purge.
`Kernel/FunSeg.UCPP` retains that export while applying the tie rules
from `Kernel/FunSeg.HC::HashFunSegFind`. A lookup inside the adapter
can then read its instruction rows without searching the tables again.
The addresses of `GrInit1`, `GrInit3` and `GrInit4` still open the HolyC
definitions. The calls inside them open the individual sprite lists.

`make test-native-bodies` checks these ranges against the individual
export maps after relocation. The guest test follows every interior
byte of the three adapters for `KeyMapFamily`, `KeyMap` and `TipOfDay`.

The graphics and text loops, mesh callbacks, shared HolyC frames and
imports carry ELF function sizes. NASM places `DCScale` and
`Mat4x4ScaleFactor` in the instruction section. Each preceding function
ends before the constant. A local `.import_end` label identifies the
module that called the import macro. For example, the kernel jumps
through `Kernel/KExts.asm` to reach `ExePutS` in `Compiler/CMain.UCPP`.
The compiler calls `DocPutCpp` through `Adam/DolDoc/DocDblBufOps.asm`,
and the kernel implements it in `Adam/DolDoc/DocDblBuf.UCPP`. Each
address opens the code that runs there.

`Kernel/KExcept.HC` walks return addresses inside the caller. In
`Kernel/KTask.asm` and `Kernel/MultiProc.asm`, the public return labels
inside the `Spawn`, `SpawnQue` and `JobQue` adapters precede a five-byte
jump. Each ELF range includes the jump and the 12-byte callback that
follows it. The callback ends in a second jump. The address probe follows both
ends of each jump to the macro call in the correct file. The native body
test also checks the boundaries of the startup, scheduler, heap,
input, sound, graphics and ODE routines. It excludes the message after
`SYS_NO_BOOT_MEMORY` and the scale factor after `SpriteAngleBlend`.

`Kernel/KExcept.HC` records the return addresses from `Caller`. A
nonreturning C++ call can end on the last byte of its function. The
inlined `RaiseHolyC` in `Kernel/KernelB.UHPP` leaves a two-byte `UD2`
after the call into `Kernel/KExcept.asm`. Its address lies inside the
caller. The exception path never executes it. The exported entry still
points directly at the assembly routine. `ACInit.UCPP` keeps its frame
pointer so the walk reaches both the scan adapter and its caller.

The build requests DWARF 4. With GCC 13 and DWARF 5, binutils 2.42
reported the line of `FloatOp` in `Compiler/CompilerB.UHPP` against
`Compiler/BackFA.UCPP`. `test-native-bodies` checks each mapped line
against the files installed on the guest and both ends of each range
after relocation.

`MakeHome.UCPP` loads both maps before starting the user tasks, following
`MakeHome.HC`. It attaches them to the table that owns the boot exports.
A typed HolyC header can use the original export's source information if
their names and entry addresses match. For assembly wrappers generated
by a macro, the map uses the invocation that names the entry point.
For a hand-written adapter, NASM can attribute the first instructions
to `HC_FRAME_ENTER` in `Kernel/KernelA.inc`. The map uses the adapter's
label for that opening sequence and keeps the following instruction
rows. Only unambiguous names with a matching ELF symbol qualify.
DolDoc opens the native source extensions in plain-text mode so the
editor preserves dollar signs in C++ and assembly.

`Kernel/Job.UCPP` follows `Kernel/Job.HC` for `PopUp` and `PopUpPrint`.
The servant enters `SrvCmdLine` and runs the standard execute job.
The `PopUpPrint` link goes to `PopUpPrintGuest`, where the HolyC
caller waits for `PopUp` and releases the formatted command.
HolyC calls to `PopUp`, `PopUpPrint` and `Adam` propagate `OutMem` from
task creation or job allocation. A failed spawn leaves the caller's
popup pointer unchanged. Native startup and diagnostic callers can
still handle a failed allocation locally.
A modal call records its child in `popup_task` and suspends the caller
until the servant returns the job result. The asynchronous form exits
the servant when the job completes. `HomeSys.UCPP` establishes the
servant's viewport before the window manager draws it.

`Adam/DolDoc/DocForm.UCPP` runs the document editor, returns the
selected entry's action result, and restarts the menu when an accepted
entry has no action. It follows `DocMenu`, `PopUpMenu` and `PopUpForm`
in `DocForm.HC`. Cancelling a menu preserves a lock already held by the
caller. A task-end callback brings the window forward and throws zero.
With `DOF_INTERCEPT_TASK_END` the menu catches it and restores the break
flag, border source and previous callback. A named exception propagates
before those assignments. After `PopUpMenu`, the document still names
the popup task and its parent document. These addresses can outlive the
servant. The test compares their values without following either pointer.

`PrsDollarCmd` uses the HolyC lexer for each field. Button actions
can use the calling task's defines.
`Adam/ARegistry.UCPP` uses the original checkbox and OKAY button text.
`OneTimePopUp` creates a document before testing the flag. As in
`Adam/ARegistry.HC`, a suppressed message leaves that document on the
calling task's heap until the task exits. `RegOneTimePopUp` saves the
system flags when the user checks the box and accepts the message.

## Install registration

`Adam/InsReg.UCPP` follows `Adam/InsReg.HC`. The three registration calls
use the original form, drive override, and `Adam/InsReg` registry branch.
`Kernel/KernelA.UHPP` preserves the packed `CInsReg` layout from
`Kernel/KernelA.HH`. The compiler's native class registration supplies
the same four DolDoc format strings. `Kernel/KHashB.UCPP` marks the
generated defines public and updates their help metadata when the
registry code invokes `HashPublic`.

`StartOS.UCPP::AdamServices` calls `InsRegInit` after the controls
initialize and before `ACDInit`. This loads the two choice lists from
`Adam/InsReg.HC`. After `RegInit` runs the Adam branch, `StartOS` calls
`InsUnreg` only if the record is still unregistered. The form writes
through `RegWrite`, restores the drive letter and runs `RegExe`.

## Adam memory inspection

`MAlloc`, `CAlloc`, `AMAlloc`, and `ACAlloc` raise `'OutMem'` from
their HolyC entry points when the backing heap cannot satisfy a
request. The native allocator releases its locks before the bridge
raises the exception. C++ callers can still check the native return
value to unwind a partial allocation.

The HolyC entries for `LinkedLstCopy`, `QueCopy`, `FifoU8New`, `FifoI64New`
and `HashTableNew` propagate the same exception as the calls to
`MAllocIdent`, `MAlloc` and `CAlloc` in Terry A. Davis's `Kernel/KDataTypes.HC`
and `Kernel/KHashB.HC`. A null linked list needs no allocation. Both FIFO
constructors accept zero and return a record with a buffer, zero read and
write positions and a mask of -1.

In `Kernel/Compress.HC`, `ExpandBuf` uses `mem_task` for the result.
`ArcCtrlNew` uses the calling task's heap for the dictionary and stack.
[CollectionExhaustProbe.HC](../Linux/Fixtures/CollectionExhaustProbe.HC)
checks seven `OutMem` exceptions against an empty pool, then adds 32 pages
to that pool and expands a three-byte string into it. The probe checks
the returned bytes and their owning heap.

When a second allocation fails, the HolyC caller can still see the
first allocation in `hc->used_u8s`. The probe gives five calls one shared
16 KiB pool. After copying a list node, copying a queue head, and allocating
two FIFO records and a hash table, the original DVD reported 24, 56, 104,
152 and 200 bytes respectively. Each call raised `OutMem` on the next
64 KiB request. The probe checks these totals before deleting the heap.
Native FIFO and hash table constructors free their partial allocations
and return null. `make test-processor-services` runs the probe as source
and as a compiled module.

[HashHeapProbe.HC](../Linux/Fixtures/HashHeapProbe.HC) checks the
`Kernel/KHashB.HC` insertion paths. `HashGenericAdd` and `FramePtrAdd`
allocate both the entry and its name on the target task's heap.
A failed name copy leaves 64 bytes on that heap and publishes no entry.
`HashLstAdd` and `HashDefineLstAdd` keep earlier names in the table and
raise `OutMem` when a later name cannot fit. The probe also checks that
a failed definition never becomes visible.

`Kernel/KHashB.HC::HashSrcFileSet` frees the old source link before
formatting the new file and line number. It sets `HTF_PRIVATE` when
requested, then replaces the help index. If the index copy raises
`OutMem`, the symbol keeps its new link and private flag.
[SourceHeapProbe.HC](../Linux/Fixtures/SourceHeapProbe.HC) tracks the two
old strings on a separate heap. It tries an empty pool for the link,
then a 16 KiB pool for a short link and a 64 KiB index. It retries with
a short index and checks that an empty index clears the field.

The C++ routine clears each freed pointer before replacing it so that
`HashDel` can clean up after an exception. The original leaves the old
address in the field until assignment. The probe checks the release
through the heap counters and never reads a freed string.

`Kernel/Mem/MAllocFree.HC::_MALLOC` passes `TRUE` for the second argument
of `throw`. Native allocation failures keep the serial diagnostic and skip
`AdamLog`, which would allocate a string on the exhausted heap. An explicit
HolyC `throw` still uses the caller's logging option.

[PrintHeapProbe.HC](../Linux/Fixtures/PrintHeapProbe.HC) checks the
allocation size at 143, 144, 500 and 600 output bytes. It also checks the
storage retained after a missing value, a missing width and a failed
buffer expansion. Both probes run under `make test-processor-services`
as source and as compiled modules.

`Compiler/CMisc.HC::StreamPrint` formats its arguments before checking
for an active `#exe` block. With no block, a missing value still raises
`StrPrint`. A successful append uses `MStrPrint("%s%s",...)` to make a
copy sized for the joined text. The startup test checks the heap after
each compiler error. A syntax error retains nothing. The direct and
nested `StreamPrint` failures each retain 144 bytes plus a 16-byte
allocation header. Recovery and range formatting leave both heap
totals unchanged.

`Kernel/Mem/MAllocFree.UCPP` exposes `AMAlloc`, `AMAllocIdent`,
`MAllocIdent`, `MAllocAligned` and `CAllocAligned` under their HolyC
signatures. The Adam wrappers use Adam's data heap. Both aligned calls
enter `_MALLOC` and store a negative displacement before the returned
pointer. The native loader uses the same layout. `MSize` and `MSize2`
report the backing allocation sizes. The allocator requires a nonzero
power of two and rejects offsets that would place the displacement
outside the allocated payload.

`Kernel/Mem/MAllocFree.asm` follows `_MSIZE`, `_MSIZE2` and `_MHEAP_CTRL`
in `Kernel/Mem/MAllocFree.HC`. Each entry follows a negative displacement
back to the allocation and leaves that base in RBX. A null argument clears
both RAX and RBX. The C++ callers use the same non-debug header layout.
The C++ allocator reads and writes the displacement with fixed-size
copies so the compiler can use a single unaligned eight-byte access.

`Compiler/RuntimeMemory.inc` supplies the memory signatures from
`Kernel/KernelB.HH` and `Kernel/KernelC.HH`. Adam links the byte and word
operations to the header and the heap and page routines to their definitions
under `Kernel/Mem`. The two block pool aliases are public. The initialization
flags and memory limits remain private aliases of the kernel's storage.

`Adam/AMem.HC` is preserved from the pinned reference. `CmpHeapData`
registers the selected `CMemUnused`, `CMemUsed`, `CMemBlk`, `CBlkPool`
and complete `CHeapCtrl` layouts, including the zero-width aliases and
typed free-list arrays. `Adam/AMem.UCPP` implements the seven desktop
functions on the native allocator's queues and counters. Shared heaps
count once. Block membership includes the first byte and excludes the
end address. `HeapCtrlWalk` checks free-list entries with the lock
already held. `IsInHeapCtrl` preserves a caller's lock when its third
argument is false.

`HeapRep` locks the code heap before a separate data heap. It prints the
combined bucket totals, then the code and data free lists. On success
the HolyC function falls through after a newline. `Adam/AMem.asm` lets
the final `PutChars` call return directly to the caller after both locks
and the interrupt state have been restored. `test-adam-heap` checks
the native path. `test-adam-mem` compiles the original HolyC in JIT
and AOT probes at 512 and 3072 MiB.

The [debug build](KernelConfiguration.md#trace-heap-allocations) selects
the other declarations at lines 2776 and 2783 of `Kernel/KernelA.HH`.
Both allocators append each 48-byte `CMemUsed` record to the heap's live
list. `HeapCtrlWalk` checks those links under the same lock as its free
list traversal. The HolyC entries in `Kernel/Mem/MAllocFree.asm` follow
the return addresses in `_MALLOC` and `_FREE` and apply the reference's
`mem_heap_limit` checks. Native C++ callers can omit the parent frame.
The allocator records zero for the second address unless the parent
lies higher in the current task's stack and both addresses pass the limit.

Two assertions in the pinned source assume the default layout.
`Kernel/Mem/MemPag.HC` requires the free link at offset zero, and
`_FREE` in `Kernel/Mem/MAllocFree.HC` requires identical size offsets.
In the debug declarations, `CMemUnused.next` starts at byte 24.
The 40-byte free record stores its size at byte 32, where a live record
has its back link. Both free paths unlink the record before copying
the size from byte 40 to byte 32.

`HeapDebugProbe.HC` checks the callers, removes a middle block, reuses
it and tests a bad link on a private heap. `HeapWorkersProbe.HC` first
leaves one block per CPU in a shared heap. The next pass mixes small and
page allocations while each worker checks its own data. The serial
report separates payload and list checks from the byte counter. The
original DVD provides a comparison for the default layout only.

`Kernel/Mem/BlkPool.UCPP` exposes `BlkPoolInit` and `BlkPoolAdd` from
Terry A. Davis's `Kernel/Mem/BlkPool.HC`. The pool reserves enough whole
pages to reach the first aligned free block. The HolyC calls honor
`sys_mem_init_flag` and `sys_mem_init_val` across the supplied block.
During BIOS startup, the native initializer limits the fill to RAM
reported by E820 or E801. The native pool guards reject page counts that
leave no usable block or exceed the 32-bit block field.

`Kernel/Mem/MemPag.UCPP` exposes `MemPagAlloc` and `MemPagFree` from
`Kernel/Mem/MemPag.HC`. Both default to `sys_code_bp` and use the
pool's locked free lists. Direct page allocations charge the pool.
`MemPagTaskAlloc` and `MemPagTaskFree` expect the caller to lock the heap.
They link and unlink blocks and update the heap's allocated byte count.
Allocation moves small free entries into the heap hash in successive
passes while more than eight entries remain and the threshold fits.
On a bad block signature, `MemPagTaskFree` calls `SysBadFree` and leaves
the block linked if the debugger resumes. As in Terry A. Davis's
`Kernel/Mem/HeapCtrl.HC`, `HeapCtrlDel` saves the next block before each
free. The bad heap paths in `Kernel/Mem/MAllocFree.HC` call `SysBadMAlloc`
or `SysBadFree` and then halt. Both diagnostics pass the address to `Panic`.

`make test-processor-services` runs `TaskPageProbe.HC` and `TaskLinkProbe.HC`
as source and compiled modules. They check heap and pool accounting,
hash thresholds, sibling order, interrupt state and the arguments and
caller frames of the focus callback.
`make test-debugger` checks each diagnostic's address and resumes with G.

The shared native allocator rejects nonpositive requests.
`CMemLock` in `Kernel/KernelB.UHPP` uses the carry flag from the locked
bit test to retry, pausing only on contention. It saves and restores
flags as in `Kernel/Mem/MemPag.HC`. The HolyC entries in `MemPag.asm` save the
registers and align the stack at the call site. A page hit takes the
head of the requested bucket. Only the native 4 KiB allocation needs
to search that bucket for an aligned end. The fallback checks the
unbucketed list before it tries larger sizes.

[PagePoolProbe.HC](../Linux/Fixtures/PagePoolProbe.HC) fills a private
2,887-page pool. Requests for 256 and 257 pages both take 258 pages.
A request for 258 takes 514. Once the unbucketed list is empty, a
two-page request skips buckets 8 and 9 and takes all 1,026 pages in
bucket 10. A 256-page request can take the 514-page blocks in bucket 9
after it uses both entries in bucket 8. The probe also returns the
same 61-page block to the pool 64 times through `MAlloc` and `Free`,
checking the task links, size and byte counts on every pass.

`Kernel/Mem/HeapCtrl.UCPP` follows `HeapCtrlInit` and `HeapCtrlDel` in
`Kernel/Mem/HeapCtrl.HC`. Initialization preserves unrelated fields in
a supplied header. The HolyC entry uses a zeroed allocation when the
header is omitted. A nil heap pool stays nil in the header. Task-owned
page allocations and frees then use `sys_code_bp`, as when
`Adam/Opt/Utils/HeapLog.HC` passes a nil `sys_data_bp`.

`Kernel/Mem/MAllocFree.asm` implements the HolyC entries `_MALLOC` and
`_FREE` from Terry A. Davis's `Kernel/Mem/MAllocFree.HC`. The default
build uses the 16-byte header from `_CFG_HEAP_DBG=FALSE`. The size
calculation adds 23, rounds down to eight bytes and keeps at least
16 bytes. Requests from −23 through zero therefore return a block
with zero payload. On a hash hit, `_MALLOC` leaves the next free block
in RCX and the heap in RDX. `_FREE` leaves the previous head in RBX.

The native C++ callers in `MAllocFree.UCPP` share the page allocator,
heap records and free lists. They can return a null pointer on failure.
The HolyC path throws `OutMem` after restoring the lock and interrupt
state. Both paths use `PAUSE` only while waiting for the heap lock.
The original `_FREE` decrements `used_u8s` before taking that lock.
UnholyOS keeps the subtraction inside it so two CPUs freeing blocks
on the same heap cannot lose an update.

With `SEMA_HEAPLOG_ACTIVE` set, both paths call
the HolyC entries in `ext[EXT_HEAPLOG_MALLOC]` and
`ext[EXT_HEAPLOG_FREE]`. The allocation callback sees initialized
block metadata before the payload fill. The free callback runs before
the block returns to the heap. It receives the base of an aligned
allocation or nil for `Free(NULL)`.

The adapters in `Kernel/Mem/MAllocFree.asm` keep the HolyC caller
and convenience-function return sites in the chain read by `Caller`.
Allocations originating in native C++ use the native callback bridge.
Their deeper frames depend on the host compiler's frame layout.

`Adam/Opt/Utils/HeapLog.HC` and `Doc/HeapDbg.DD` are unchanged from
the pinned TempleOS source by Terry A. Davis. The default
`MakeHome` calls `Adam/Opt/Utils/MakeUtils.UCPP` where the original
includes `Adam/Opt/Utils/MakeUtils.HC`.
`HeapLog.UCPP` checks the two class layouts, the three pointer variables
and the calling conventions of all five functions. It binds the
entries in `HeapLog.asm` and uses the original variables for the watched
heap, private heap and 4,096 queue heads. The HolyC bodies keep their
source line tables. Both callbacks use the live extension table.

`HeapLogMAllocGuestHC` passes the callback frame to `CallerCpp`.
Depth one in this frame corresponds to `Caller(2)` in the HolyC body,
which has an extra frame for `Caller` itself. The address report walks
the buckets in order. The size report groups blocks by their actual
allocation size and all five saved return addresses. The native
callbacks hold the heap log lock while allocating or freeing a record
so shutdown cannot release the private heap mid-operation. Reports
clear the active bit and wait for pending changes before reading the
queues. They leave interrupts enabled for printing when the caller did.

The kernel exports `sys_semas` at the start of the semaphore array.
The compiler module imports it as `SYS_SEMAS`. This also fixes the
`SEMA_FIX` lock in `Adam/DolDoc/DocCodeTools.UCPP`, where the old
pointer declaration treated the first semaphore's flags as an address.

## Memory usage report

`Adam/Opt/Utils/MemRep.HC` retains Terry A. Davis's source from the
pinned TempleOS tree (blob `d63ea62edbfb0444fb6a7ebcc9fafe216edaded1`).
The default `MakeUtils` loads it after `HeapLog`. When the file is present,
`Adam/Opt/Utils/MemRep.UCPP` checks all nine argument counts and calling
conventions before binding the entries in `MemRep.asm`. The declarations
keep their original help index,
argument defaults, visibility and source maps. A custom `~/MakeHome.HC`
still controls its own includes.

`TaskQueSize` counts waiting and completed jobs, including their auxiliary
strings. It holds the job lock with interrupts masked, then restores the
previous flags. `MemRepTask` counts a shared output and display document
once. It follows the reference's separate-heap branch, which counts the
code heap control twice. The report reads the live drive, cache and
task allocations, so their totals depend on the boot configuration.
As in `Adam/Opt/Utils/MemRep.HC`, a task can supply its own
`AutoCompleteSize`. The lookup goes through `CallExtStr` with no
arguments. The callback sees `MemRepTask` as the caller of
`CallExtStr`, including when `MemRep` started the report.
HolyC reads `CTask.fpu_mmx` at byte `0x1B0` to count the task's live FPU
save area. The compiler also declares the native `DocSize` and
`DocEntrySize` entries. The latter counts the entry allocation and
its owned payloads, leaving binary allocations to the document total.

`Compiler/Lex.UCPP` follows `Compiler/Lex.HC::CmpCtrlNew` and
`CmpCtrlSize`. The active JIT, AOT, DolDoc and menu compiler controls
allocate the 472-byte `Kernel/KernelA.HH::CCmpCtrl` record and a separate
root lexer file. The size report counts included sources, names and token
text. It skips a borrowed root buffer or document when `CCF_DONT_FREE_BUF`
is set. `error_cnt` and `warning_cnt` use the reference's 64-bit fields at
offsets 344 and 352. JIT exceptions, pending parse diagnostics, assembler
context and retained-code ownership pass through stack-scoped C++ state.
Recursive `#exe` processing shares the parent operation's state. The
kernel and its packaged bootstrap compiler use that state in their private
SysV calls. HolyC adapters accept the original compiler control pointer.

The prompt path follows `Compiler/Lex.HC::CmpCtrlNew`, `LexGetChar`
and `LexFilePop`. The root file starts with eight zero bytes and
replaces that buffer on each read. Deletion honors
`CCF_DONT_FREE_BUF` for the root. `pmt_line` occupies byte 464 of
the HolyC compiler control. `Kernel/KTask.UCPP` enables
`CCF_QUESTION_HELP` in the user terminal, and `LexGetChar` expands
a bare `?` on the first nonempty line to `Help;;\n`. Successful
commands reset the line count. The native lexer clears the root
pointers when it frees the old input, before the read can block.
`Compiler/CMisc.UCPP::CmdLinePmt` redraws the register pane before
reading input in raw debugger mode. It sets and clears
`TASKf_CMD_LINE_PMT` with locked operations around the read. It
allocates from the original input length, trims bytes selected in
`char_bmp_white_space`, then duplicates a trailing semicolon and
appends the newline used by the lexer.

`Compiler/Lex.UCPP` starts an identifier from the character ranges in
Terry A. Davis's `Compiler/Lex.HC`. Subsequent bytes use the compiler
control's bitmap. The lexer copies buffered identifier bytes as it
scans them and uses the line comment bitmap to skip buffered comments.
`LexGetChar` handles control bytes, echo and transitions between buffers.
If the lexer has already read the next character, `LexEnd` leaves it
pending. Decimal tails, fractions and exponents use `char_bmp_dec_numeric`.
Hex numbers and both kinds of quoted escapes use `char_bmp_hex_numeric`
after converting letters to uppercase.

In `Compiler/Lex.HC::Lex`, an operator starting with `$` takes
precedence over the default DolDoc handling when the first operator
table has an entry for it. With `CCF_KEEP_AT_SIGN`, `@` always
stands alone. A pair can produce the value `#` without starting a
directive. `LexToken` returns a private marker for an actual directive
so the HolyC entry only needs a parser context for those tokens.

The `LexGetChar` entry and the token loop use `LexNextChar`.
It consumes saved lookahead first, then returns buffered bytes 32
through 255 directly when echo is off. `LexGetCharSlow` handles the
cursor, shifted spaces, line counts and transitions between inputs.
Both paths update `last_U16`. For prompts, echo and heap tracing,
the token loop calls `LexGetChar` on the guest stack at a buffer boundary.
This includes the lookahead at the end of a token and calls from
`LexInStr` and `LexSkipEol`. A file ending in a closing brace can
therefore reach `LexFilePop` before `Lex` returns that brace.

`LexDigits` in [Lex.UCPP](../Compiler/Lex.UCPP) consumes buffered
digits up to the first control byte or delimiter. Decimal and hex
literals consult the same writable character maps as Terry A. Davis's
[lexer](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/Lex.HC#L11).
Only the first character after the leading digit and the hexadecimal
test use uppercase. A rejected letter keeps its original case in
`last_U16`. Echo, a cursor or a change of input returns control to
`LexGetChar`. [LexNumbers.HC](../Linux/Fixtures/LexNumbers.HC) checks
these rules and restores the operator tables and character maps.

`Compiler/AsmInit.UCPP` exports `TK_CHAR_CONST` with the value from
`Kernel/KernelA.HH` so HolyC programs can name the token returned by
`Lex`. The DVD includes Terry A. Davis's original
`Demo/Templates/Lex1.HC` and `Demo/Templates/Registry1.HC`.

`Compiler/Lex.UCPP` follows `Compiler/Lex.HC` for the include stack and
quoted strings. `LexFilePush` links an empty record. `LexIncludeStr`
saves the parent's lookahead with `LexBackupLastChar` before pushing
the source. `LexFilePop` returns the parent, and `LexGetChar` restores
the position and pending character when it reaches the end of an include.
`LexDocRead` reads a source document. Inside quotes, `LexDollar` builds
the escaped text and the document reader sets the source position.

As in Terry A. Davis's `Compiler/Lex.HC`, `#help_index` uses
`LexExtStr` with `lex_next` clear. A single title takes ownership of
the token buffer. A backslash joins another literal while a space leaves
the next string for the parser. The HolyC entry in `Compiler/LexLib.UCPP`
propagates a compiler error while reading the next token before writing
the caller's length. `LexIndexProbe.HC` checks the continued index from
`Adam/DolDoc/DocFile.HC`, a supplemental sound title, empty and embedded
zero bytes, and the error after two joined strings.

Between literals, `#exe` can run while `LexExtStr` still owns the partial
string. The lexer keeps the caller's length pointer and `lex_next` flag on
the HolyC stack. Each additional literal takes a new allocation with
room for one terminator. The lexer copies both strings and frees the
left buffer before the right, as in
[`LexExtStr`](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/LexLib.HC#L248-L275).
For ordinary scans the parser can read separators and strings directly.
It guards calls that can run a directive so it can release the partial
string on a throw. With heap logging on, the lexer calls the HolyC entry
directly to keep the extra exception record out of the trace.

[LexHeap.HC](../Linux/Fixtures/LexHeap.HC) records the caller, size, token,
length and quote flag at each allocation and release. Its seven token
cases include an embedded zero, a continued string and a literal that
spans three buffers. Ten more cases check compiler creation and teardown,
include files, saved positions and copies of unequal list nodes.
`make test-doc-tree` runs both lexer and initializer probes in the guest.
`make run-vmware-doc` checks the same results against TempleOS.

`LexInStr` reserves the last byte of each buffer and counts the terminator
only in the final chunk. Ordinary bytes go straight into the buffer.
As in `Lex.HC`, each chunk grows the temporary string by the number of
bytes returned. The lexer frees the previous token before allocating the
final string or identifier. `LexTokenProbe.HC` checks pointer reuse,
embedded zeros, character table edits, and the cursor on either side of
the 143-byte identifier limit. A character constant ending with an escaped
eighth quote leaves the following quote in the stream, as in `Lex.HC`.
`Linux/Fixtures/LexStreamProbe.HC` checks these cases and the include
stack in `make test-function-records-source`. The stock DVD test uses
`TestBoot --lex-stream-reference`.

`Adam/MakeAdam.UCPP` imports `TaskMemAlloced` and `TaskMemUsed` from
`Adam/AMem.HC` along with `LowPass1` and the 27 solver routines
from `Adam/AMathODE.HC`.
Compiled projects declare the Adam functions they use. The loader
resolves the imports to Adam's native entries. In particular,
`Adam/Opt/Utils/MemRep.HC` calls
`ODESize` when counting memory used by an active solver.

## Adam CPU report and server loop

After saving the interrupted task, `IRQ_TIMER` in `Kernel/KInts.asm`
reads the CPU pointer from `GS:CCPU.addr`. It uses that record for
`total_jiffies`, `idle_pt_hits`, the profiler callback and the CPU
number, as in Terry A. Davis's `Kernel/KInts.HC`. The callback at
offset `0x58` receives the interrupted `CTask *` on the HolyC stack.
The handler saves both pointers across the call, disables interrupts
and then acknowledges the timer.

`Adam/Opt/Utils/Profiler.UCPP` follows Terry A. Davis's `Profiler.HC`.
`Prof` samples the selected CPU at timer interrupts and can record
saved callers as well as the interrupted instruction. `ProfRep`
sorts the samples by address, applies the hit filter, and prints the
individual and per-routine counts. The HolyC stack adapters are in
`Profiler.asm`. The C++ report takes a snapshot so a task can start a
new run while an output callback yields. Only the current report can
reenable its timer hook after printing. For each distinct address,
`ProfRep` takes ownership of the string from the kernel's `%p` formatter
and removes the offset in place. The `%P` links still use the full address.

Only `Prof` and `ProfRep` are public. The two helpers, seven globals and
`PF_ARRAY_CNT` share their source file and help index. `MakeUtils`
registers the original `Doc/Profiler.DD` when the profiler source is
present. `Linux/Fixtures/ProfilerReportProbe.HC` supplies fixed addresses
and tick counts to check routine totals, hit filters, links and the
one-tick minimum for samples taken in the same tick.

`Adam/CPURep.UCPP` follows `CCPURep`, `MPCPURep` and `CPURep` in
Terry A. Davis's `Adam/CPURep.HC`. The short report reads the calibrated
TSC frequency. The detailed report starts a worker for each initialized
CPU, samples yields and TSC cycles while the caller sleeps for two
seconds, and calculates rates and averages from those samples.
`Adam/CPURep.asm` adapts the public Boolean argument and the worker
entry to the HolyC stack ABI. Both entries load with the compiler module,
alongside the Adam task reports. The worker imports `Kernel/KMisc.UCPP`'s
`GetTSC` to read the cycle counter. This keeps the report out of the
BIOS kernel below the DVD loader.

The report uses the reference's packed completion record. It explicitly
parents the workers to the reporting task so task teardown stops the
workers before their caller's stack and heap are reclaimed. The reference
uses the scheduler's default parent. The completion word holds 64 worker
bits. The native report returns early above 64 CPUs.

`Adam/CPURep.UHPP` shares the packed 26-byte record with the compiler.
The HolyC members `swaps` and `cycles` keep the original `I64 **` types.
The native worker accesses each array as one 64-bit word per CPU.
`CCPURep` and `MPCPURep` are private. Their source links and the public
`CPURep` link open the installed `Adam/CPURep.HC.Z` in the help index.
`make test-cpu-rep` checks the single-core report and profiler, then
starts a four-core guest. It looks up the worker, starts one instance
on each CPU, checks both arrays and reads the four rows of the full report.

`Kernel/KMain.UCPP` enters `SrvTaskContCpp` after starting the terminals
and sets `RLF_ADAM_SERVER` at the point corresponding to `KMain` in
`Kernel/KMain.HC`. Adam can now accept execution jobs and lets
`Kernel/Sched.asm` decide when no runnable task needs the CPU. Earlier
boot exits still use the fallback halt loop.
The compiler publishes the typed `adam_task` pointer as declared in
`Kernel/KernelC.HH`, using the existing kernel address.

## Adam device reports

`Adam/DevInfo.UCPP` follows the active `PCILookUpSingle`,
`PCILookUpDevs`, `PCIRep`, `MemBIOSRep` and `MemPageRep` functions
in Terry A. Davis's `Adam/DevInfo.HC`. The database conversion
utility is commented out in the reference.

HolyC can call both private lookup functions before including the source.
`PCILookUpSingle` takes a document, two signed 64-bit IDs and two string
output pointers. The returned strings belong to Adam's heap, including
each copy of `Unknown`. The C++ reader checks the first four bytes of a
text entry and stops at the first nonhex digit, as `Str2I64` does after
the original routine adds a `0x` prefix. A short entry cannot match.
The caller's IDs retain all 64 bits, so an out-of-range ID cannot match
the low 16 bits of a real device.

The device reports and `PCI_DEV_FILE` link to the installed
`Adam/DevInfo.HC`. The seven configuration calls, `FarCall32`, its
registers and `sys_pci_services` link to `Kernel/PCIBIOS.HC.Z`.
`sys_PCIBIOS_service_dir` points to its declaration in `Kernel/KernelC.HH`.
The registers alias the same storage as their assembly labels.
[PCILookupProbe.HC](../Linux/Fixtures/PCILookupProbe.HC) checks the
field parser, vendor boundaries, the installed database and queue reuse.
The DolDoc test also opens the two lookup implementations in
`Adam/DevInfo.UCPP`, the word reader in `Kernel/PCIBIOS.UCPP` and
the register storage in `Kernel/PCIBIOS.asm`.

The distribution also carries Terry A. Davis's original `Adam/DevInfo.HC`
from TempleOS commit `c26482bb6ad3f80106d28504ec5db3c6a360732c`.
Its 5,457 bytes have SHA-256 `362aff99e1e7513bf7113e7cb482a9e0d7e334762a680babdd54e92e47d39052`.
Including it in a terminal compiles the two lookup functions and the three
public reports. The compiler describes `CPCIDev`, `CMemRange` and
`CDevGlbls` at their kernel offsets. Both padding fields in `CPCIDev`
retain the HolyC name `pad`. The six-byte field is `reserved` in C++.
The HolyC globals `dev`, `mem_heap_base`, `mem_heap_limit`,
`mem_mapped_space` and `mem_page_size` refer to the running kernel's data.

PCI enumeration uses the BIOS bus count and the byte and word calls
from `Kernel/PCIBIOS.HC`. The report reads the pinned
`Misc/PCIDevices.DD` as plain DolDoc, with tab entries preserved.
The reference identifies pcidatabase.com as the database source.
The reference inserts records as it finds them. UnholyOS allocates the
records and names in Adam's data heap and publishes the queue after the
scan succeeds. The host ISO tool compresses the unchanged database to
the reference disc path `::/Misc/PCIDevices.DD.Z`.

`PCILookUpDevs` reads the document through the same error path as the
HolyC `DocRead` entry. A broken archive raises `Compress` before the first
device enters the queue. A later call can read a replacement database.
Consecutive devices with the same vendor start at the same first matching
row. The pointer lasts only for this scan of the private document. Each
device still owns separate strings. `PCIRep` checks for the database on
every call, even when it can reuse a populated queue.

`MemBIOSRep` reads the 32-bit device range queue and the BIOS E801 and
E820 handoff records. `MemPageRep` reads the mapping size, page counts,
table bases and heap bounds recorded by the kernel. HolyC sees the live
E801 and E820 arrays from `Kernel/KStart16.HC` and the six 64-bit page
count and base slots from `Kernel/KStart32.HC`. The bootstrap writes
the low dword of each base slot and uses 2 MiB pages. The
five report and lookup adapters live in `Adam/DevInfo.asm` and load
with `Adam/DevInfo.UCPP` in `Compiler.BIN`. The module imports the
BIOS records and live `mem_page_size` word. `PCIReportErrors.HC` checks
the 1 GiB and 2 MiB report strings by temporarily changing this word.
The test leaves the page tables in place.

## File comparison and merge

`Adam/Opt/Utils/Diff.UCPP` and `Merge.UCPP` follow Terry A. Davis's
`Adam/Opt/Utils/Diff.HC` and `Merge.HC`. The Diff menu offers both
versions for each change, a choice for the rest of the file, and two
ways to abort. The comparison sorts DolDoc text entries and matches the
longest contiguous run within each interval. The port keeps removed
entries alive until the comparison finishes because later intervals
still traverse the original sorted index.

`DiffSub` accepts the caller's four line arrays and both interval bounds.
It keeps the first match on ties, skips candidates too short to improve
the score and stops when the match spans the shorter interval. `DiffSel`
also accepts the original ten arguments when called directly. `DiffBins`
checks the last attachment numbers, then stops at the end of the first
document. Matching last numbers can hide extra copies in the second
document when two attachments share a number.

`Compiler/RuntimeFileUtils.inc` declares the private file helpers for
HolyC. The two popup menus read the original `DS_*` and `FND_*` constants.
`FindFile` checks the caller's cancel bit before searching the first line.
`CursorRemFile` and `CollapseFile` take a filename and write normally.
Their batch callers preserve the directory timestamp. The
`test-utility-commands` probe exercises the direct calls on RAM files
and checks the changed text, flags and attachment comparisons.

`Merge` matches names within the two directory trees and reports
missing files and timestamps more than two seconds apart. With `+d`
it offers Diff for matching text files. The compiler exposes the
`FUf_DIFF` bit index from `Kernel/KernelA.HH` for `Merge.HC::Merge2`.
`NewFiles` uses the kernel
compile date when its date argument is omitted. `ZipRep` uses the
native compression header to report the compressed size as a percentage
of the expanded size.

## Windows bitmap files

`Adam/Opt/Utils/FileBMP.UCPP` follows Terry A. Davis's
`Adam/Opt/Utils/FileBMP.HC`. The NASM entry points expose the three
encoders and the file, sprite, capture, and movie conversion functions
with the HolyC calling convention. `CFileBMP` has a 54-byte header and
16 four-byte palette entries. `Kernel/KernelA.UHPP` includes the palette
records from `Kernel/KernelA.HH` through `Kernel/KernelAGraphics.UHPP`.

The encoders read the backing bitmap directly, even when the DC has
`DCF_SCRN_BITMAP` set. `BMP24To` writes 32-bit BGR pixels. `BMP4To` packs
two pixels per byte and writes rows back to front without alignment
padding. `BMPRLE4To` forms a pair before deciding how many pixels to
encode. After a 255-pixel run, the low nibble of a one-pixel pair may
come from the next row in memory. At the end of the allocation the
rewrite uses zero to avoid reading outside the bitmap.

`BMPRead` uses the data offset and bit depth without requiring the
two-byte signature. Terry A. Davis's `Adam/Opt/Utils/FileBMP.HC::BMPRead`
accepts heights from 1 through `I32_MAX-1`. Both `BMPRead` and `DocBMP`
report `Invalid BMP File` for a negative height. Only `DocPhoto` also
reads uncompressed top-down BMPs from earlier PhotoBooth captures.

`DocBMP` and `Adam/Gr/GrDC.HC::DocGR` pass the result of the read to
`Adam/Gr/SpriteNew.HC::DC2Sprite` even when it is null. After a missing
file diagnostic the reference reads the dimensions from low memory
and the sprite allocation raises `OutMem`. The C++ entry raises the same
exception directly for a null context. `GRScrnCaptureRead` checks the
result of `GRRead` and returns false in this case. A corrupt archive
raises `Compress` in the reader before either path reaches the sprite.

The reader checks that the header, requested palette and pixel data fit
in the file. This rejects short unpadded rows. A new
DC starts with an empty bitmap and the EQU raster operation, so the
reader can fill rows directly. It clips RLE runs at the right edge
and preserves the last drawing color even when that pixel fell outside
the row. The palette and dither helpers share the implementation used
by `BMPRead`. `DocPhoto` adds the ordered VGA color blending from
`Adam/Gr/GrScrnEFI.UHPP::CGrVideoVGA` for still images. The color mapping
in Terry A. Davis's `Adam/Opt/Utils/FileBMP.HC::DocBMP` stays available
through `DocBMP`. `RuntimeBMP.inc` describes their HolyC argument and return
types. The mutable `ms_paint_palette` array has 16 byte entries.

The stock DVD needs the optional utility loaded before these symbols
exist. UnholyOS installs them at startup. `GR2BMPLst` uses the same
frame timestamps and applies the optional deletion flag to source frames.

## Remaining structural work

`Kernel/KMain.UCPP` contains `SysGlblsInit`, `SysGrInit`, `TimersInit`
and `KMainCpp`. `Kernel/KMain.asm` supplies the HolyC call frames. The
boot jump still goes through `Kernel/KStart64.asm::KMain`, which sets
up Adam's stack and handles a return from the C++ entry.

Following Terry A. Davis's `Kernel/KMain.HC`, `SysGlblsInit` sets the
default filenames and drive letters, calls `KeyDevInit` and initializes
the disk cache before allocating the decimal table. It calls
`ProgressBarsRst` after setting up screen capture. Once the boot
drive mounts, `KMainCpp` calls `DskChg` and `HomeSet` before assigning
the idle task's drive. The native code skips these calls when mounting
fails so it can report the failure through the boot console.

At `RLf_RAW`, `KMainCpp` follows `Kernel/KMain.HC::KMain` through
the banner, `TimersInit`, the warning below 95 percent of 512 MiB,
`IntsInit`, `SetRFlags(RFLAGG_NORMAL)`, `Busy(2000)` and `IntInit2`.
The native APIC uses vector 255, so startup installs its spurious
interrupt handler before enabling interrupts. The remaining vectors
still point to `IntNop` during the wait. `DrvRep` follows assignment
of the idle drive. The multicore and compiler notices go through
`PutS`, which also updates the saved raw VGA image.

The distribution DVD and hard-drive kernels build `KMain.UCPP` and
`StartOS.UCPP` without guest fixture hooks, following the startup paths in
`Kernel/KMain.HC` and `StartOS.HC`. The test kernels enable those hooks and
link `Linux/BootProbe.cpp` and its companion files. The reports cover
kernel state before compiler loading, the loaded compiler and its opcode
resource, and fixture execution after the window manager starts.
[The TempleOS boot guide](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Doc/Boot.DD)
describes the BIOS size limit and the handoff from the kernel to Adam.
[Source structure verification](SourceStructureVerification.md) records
the earlier layout review. [Boot.md](Boot.md) describes the current tests.

`StartOS.UCPP` follows `StartOS.HC` by checking the current drive after
wallpaper setup and creating `/Tmp` on writable media before `MakeHome`.
The call uses the existing `DrvIsWritable` and `DirMk` implementations.
The distribution includes Terry A. Davis's unchanged `Misc/DoDistro.HC`
as `/Misc/DoDistro.HC.Z` and includes the `/Tmp/ScrnShots` directory
created by `MakeMyISO`. As in Terry A. Davis's `Adam/Opt/Boot/MakeBoot.HC`,
the boot tools load together. The compiler module carries the DVD, hard
drive, master record and RAM installers. `MakeHome` calls `MakeBoot` to
publish the HolyC paths and bind the BIOS labels to the writable
templates in that module. `BootHDIns.asm` and `BootMHDIns.asm` use the
module's inline HolyC frames. The distribution script uses those paths
to stage the DVD kernel and remove the installed kernel from its output
tree.

`Adam/Opt/Utils/TOS.UCPP` keeps `TOSStaffIns` and `TOSStdIns` in the
compiler module. The HolyC declarations preserve the `Misc/TOS` help
index and the visibility of each command. `TOSStdIns` copies Terry A.
Davis's unchanged account example from `Demo/AcctExample`, including
the Home startup files and the `TOS/` sources. [Post-installation checks](Boot.md#post-installation-commands)

After `SysGrInit`, `Kernel/KMain.UCPP` sets Adam's name, title and right
edge and updates its window geometry, following `Kernel/KMain.HC::KMain`.
Once the compiler is ready, `StartOS.UCPP` creates Adam's terminal document,
sets the window to rows 2 through 10, and starts the window manager. It
sets the display and input flags before home startup. The hosted fixture
reads the task and its screen geometry after both user terminals start.

Following `Kernel/KMain.HC`, the production kernel calls `ExeFile` on
`::/StartOS` when the boot volume supplies a plain or compressed script.
`StartOS.UCPP::StartOSFile` returns the checked execution result to
`KMainCpp`. The separate throw flag preserves a zero exception tag.
`ExeRethrow` applies the `Compiler` and `Break` rules from
`Compiler/CMain.HC::ExePutS`. For other exceptions, `KMainCpp` restores
console output and calls `PutExcept` and `Dbg` before setting
`RLf_ADAM_SERVER`. `Kernel/KExcept.UCPP` can print the symbolic report
as soon as the compiler is ready.

`Kernel/KExcept.HC::throw` also calls `Kernel/Job.HC::AdamLog` unless
the caller requests `no_log`. Adam can write to its own console while
running `StartOS.HC`. A child that calls Adam needs it to process the
job. The native kernel keeps a serial trace of all eight saved callers.
The guest log prints the first six, as in the original format string.
A HolyC drive or block error enters `throw` from its own check. The heap
logger can follow `AdamLog` through `StrPrintJoin`, `StrPrintFunSeg` and
`MStrPrint`. When `BreakUnlock` delivers a break in the current task, the
caller list starts with `Break` and `BreakUnlock`. `PutExcept` prints the
tag and caller links in two calls to `Print` before setting `catch_except`.

The original startup images use the same kernel as the standard images.
Their `StartOS.HC` includes
`Adam/MakeAdam.HC` and the Home startup sources. `StartOS.UCPP` creates an
Adam symbol table and binds the HolyC `gr` declaration in
`Adam/Gr/GrGlbls.HC` to the kernel's graphics record. It also binds
`doldoc` in `Adam/DolDoc/MakeDoc.HC` to the 588-byte record used by
the native document reader. After `Adam/DolDoc/DocInit.HC` initializes
the command flags, `Compiler/Lex.UCPP` can read the two references
to the same embedded sprite in `Adam/WallPaper.HC`. Without the shared
defaults the reader skipped the tag and binary number, so the lexer
returned an empty argument to `Sprite3`. On this path, the
kernel withdraws its `DocTop` export after the compiler module resolves
its import. `Adam/DolDoc/DocRecalcLib.HC` then supplies the public HolyC
definition. [Boot.md](Boot.md) records the build and boot checks.

The host-linked image retains parts of Adam and the boot probes in low
memory. The compiler objects, including the native Home startup code
and its HolyC entry adapters, form the separate TOSB module.
`make` enables Clang's machine outliner for the low-memory kernel
objects, including the boot probes. Clang builds `KMain.UCPP`,
`KDbg.UCPP`, `EdLite.UCPP`, `DocPlain.UCPP` and `DocLink.UCPP`
without jump tables to keep the image below the DVD loader. The
compiler module uses its own build flags.
`Kernel/Kernel.ld` keeps the kernel file below the reference DVD loader
at `0x96600`. The temporary stack keeps the address used by
`Kernel/KStart32.HC::CORE0_32BIT_INIT`. The native linker places the
zero-initialized data at `0x102000`, just after the fixed bootstrap
records. `Kernel/KStart32.asm` checks the BIOS conventional extended
memory count before clearing that data. `Kernel/Mem/PageTables.asm`
starts PML2 at the next page boundary and clears the fixed records and
page tables separately. This changes the addresses of native BSS symbols,
the page tables and the initial free heap. The boot image still stores
only the loadable kernel bytes. The host linker discards unreferenced
sections and groups constants, initialized data and BSS inputs by
alignment to reduce padding. The existing kernel linker in
`Compiler/Native/NativeLink.UCPP` follows the same order for data
sections. This keeps each input section intact.
The kernel adapters in `Kernel/KernelA.inc::HC_ENTRY_TABLE` also share
the six register loads for calls with six through twelve arguments.
Each wider entry pushes its remaining arguments first and jumps to
`HC_ENTRY_6.registers` with the original frame pointer and return address.
[TempleOS memory map](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Doc/MemOverview.DD)

As in `Kernel/KStart32.HC::SYS_SEMAS`, the semaphore array has static
storage and a 128-byte record stride. The native kernel clears it with
the rest of BSS. `Kernel/KMain.UCPP` sets `sys_semas` to the aligned
`SYS_SEMAS` array in `Kernel/KGlbls.UCPP` before interrupts start.

The native compiler starts with the nine DolDoc functions declared in
`Compiler/CExts.HC` unresolved. [Host modules](HostModules.md#doldoc-imports-during-startup)
describes when the two `DocWrite` calling conventions and eight other
entries become available. Generic `LoadPass2` runs entries with pending
imports and on repeated calls.

`Adam/DolDoc/DocPutS.UCPP::DocPutLine` sends each tag as a series
of strings separated by doubled dollar signs. Adjacent dollar signs and
a final dollar sign produce empty strings. Tabs and the final newline
use `PutChars`. [DocLineOutput.HC](../Linux/Fixtures/DocLineOutput.HC)
checks the callback order, caller's lock, restored tag and next entry.
The adapter in `DocPutS.asm` stays in `Compiler.BIN` and passes the
live frame to the shared body. Compiler diagnostics can call that
body through the two-argument `DocPutLineCpp` entry. `DocDump` uses
`Print` for the line and `PutChars` for its terminator. A device that
registers both hooks sees the newline as a key.

`Linux/BootModuleProbe.cpp::BootCompileModule` builds the HolyC `Cmp`
command from the source and output paths. The scheduler and job probes
check the returned error count before loading the module. They share
the command format with the other DVD probes to save boot image space.

During Adam startup, `GrGlbls.HC` declares `gr` and `AdamGrBind` binds
it to the live export. `GrPalette.HC` owns `gr_palette_std`,
`gr_palette_gray` and `gr_rainbow_10`. After `MakeGr`, `CmpAdamGlobals`
looks up the exports for `music`, `sys_cur_submenu_entry` and `winmgr`
in the order of `ASnd.HC`, `Menu.HC` and `Win.HC`. The public window
manager definition then precedes the private `AExts.HC` declaration
in the hash chain. `WinRegistryInit` binds the declaration to the same
storage. Standalone compiler tables install all three definitions
when they build their headers.

Splitting Adam into a separate module still requires work. Native
compiler code imports `gr`, `music` and `winmgr` directly. The loader's
`CompilerDocImports` allows only the pending DolDoc imports.
`CmpRuntimeHeaders` skips unavailable function exports and
`CmpLoadHeaders` returns once it finds `I64`. Loading another module
later cannot supply the missing typed headers yet.

Kernel line input now uses the `fp_getstr2` slot from
`Kernel/SerialDev/Message.HC`. Kernel startup installs
`SysGetStr2`. `Adam/DolDoc/MakeDoc.UCPP` binds `DocGetStr2` from the loaded
compiler module and installs it and `DocPut` after the DolDoc keyboard
device. The split keeps the kernel below the relocated DVD loader.
`Kernel/StrB.UCPP::GetOutOfDollar` calls `fp_doc_put` for document
output. The debugger temporarily installs `SysGetStr2` and restores
the prior callback on exit, as in `Kernel/KDbg.HC`.
`Dbg2` also releases single-user mode while it yields for the first
mouse installation attempt. As `Kernel/KDbg.HC::Fault2` warns, a task
switch can overwrite the interrupted context. When a wait is needed,
`DbgWaitForMouse` saves the registers and FPU image that `_YIELD` reuses
in `CTask`. It restores them before the prompt so register edits and
`G` apply to the interrupted code.

The slots contain HolyC stack-call addresses. The compiler's aliases
retain the pointer signatures and zero defaults from `Kernel/KernelC.HH`.
Raw mode changes where the echo goes. With a valid document,
`Adam/DolDoc/DocGet.HC::DocGetStr2` still scans the line in that
document. For example, typing `xy` and Enter over an empty document
returns the prompt default. A line that already contains `pinned`
returns `pinned`. Enter releases a lock held on entry. Shift+Esc leaves
that lock with the caller. The native adapter still uses `SysGetStr2`
when the task has no valid document. The original assumes it has one
when it scans the line.

The debugger's `SysGetStr2` calls `GetS` with a 512-byte buffer and
extensions off, then copies the line with `StrNew`. Both calls share
its HolyC frame. [PromptInput.HC](../Linux/Fixtures/PromptInput.HC)
checks the key and allocation callers both directly and through `GetStr`.

`Kernel/Job.UCPP` follows `Kernel/Job.HC::AdamLog` and `AdamErr`. Both
format their output in the caller and dispatch it through Adam's own
output chain. In single-user mode only Adam itself prints. Once the
compiler is ready a child calls `TaskWait`, queues its command with
`JOBf_WAKE_MASTER` and waits for the result. The call can happen
before `RLf_ADAM_SERVER`. The child remains blocked until Adam
accepts the job.

[StartOS.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/StartOS.HC)
continues after spawning the window manager. `StartOS.UCPP` waits
for the graphics tables so it can undo a failed initialization.
During this wait `WinMgrInit` marks Adam idle and handles jobs
between yields. Otherwise an exception in `GrSetUpTables` would
leave Adam waiting for a child that needs it to print the error.

`Kernel/KExcept.HC::throw` supplies eight callers to a format string
with six `%p` fields. `PrepareException` uses that format before the
catch runs. A missing format argument calls `throw` from the guest's
`StrPrintJoin` or `StrScan` frame. On a failed lookup, `UndefinedDefine`
calls `Print` before throwing `UndefDef` as in `Kernel/KDefine.HC`.
The separate serial trace retains all eight addresses.
Native frames can name C++ or assembly adapters where the HolyC image
would name a compiled function. `no_log` skips both traces.

`Kernel/KTask.UCPP::UserTaskCont` uses the task's own output document and
the `DocUnlock` import from `Kernel/KExts.HC` during exception recovery.
`Adam/DolDoc/MakeDoc.UCPP` binds the HolyC entries when DolDoc starts.
The providers live in the linked bootstrap image.

`Linux/Bootstrap/MakeBIN.cpp` supplies a C++20 host producer for the native TOSB
module format. It converts explicitly bound ELF64 objects and retains
the patch semantics from `Compiler/CMain.HC` and `Kernel/KLoad.HC`.
The compiler build now uses this producer and its explicit binding
manifest. Its freestanding C++/NASM fixtures provide earlier runtime
evidence for relocation and ABI behavior. The separate compiler's
startup results are recorded independently in [Boot.md](Boot.md).
A guest C++ compiler and the complete native build workflow remain
pending. [Host modules](HostModules.md)
records the ABI choices, supported relocations, rejected inputs,
and reproduced native-import coverage.

The [development milestones](Development.md) define completion in the required order: full rewrite, full compatibility, bootstrap, then self-hosting. Host GCC or Clang and NASM support the current development builds.

The guest's `RedSeaISO` follows the sizing and directory-copy steps from
`Adam/Opt/Boot/DskISORedSea.HC` and `Adam/ABlkDev/ADskA.HC`, using
`BDT_ISO_FILE_WRITE` and the general `CopyTree` path. It rounds the boot
area, bitmap and content up to a DVD sector. `BootDVD.HC` asks for an
extra sector when the load starts partway through a sector. The file
must fit in the volume, even when the final read extends past the end.
An empty file copied into the tree has cluster zero and a zero load
count. Only images that would exceed the BIOS load area at the maximum
shift reserve another sector to align the kernel on a DVD boundary.
The first 465 bytes of the template in `DskISORedSea.asm` reproduce
`Adam/Opt/Boot/BootDVD.HC`. Through 285 sectors, `BDVD_MAIN` copies a
full DVD sector on each shift iteration. The host and guest writers
zero the remaining sector padding. For sector 286 or a high debug
image they keep a second read loop past `BDVD_END` and redirect the
relocation jump to it. This loop handles the last partial sector below
the relocated loader. `BootDVD.UHPP` identifies the extent in either
layout and in earlier UnholyOS images for the writers and EFI reader.

The native compiler, runtime, desktop, and device subsystems remain incomplete. Source correspondence is a review aid. [Boot.md](Boot.md) records the implemented scope and runtime comparisons; new changes need their own validation before those claims expand.

## String flags and confirmation prompts

`Kernel/StrB.UCPP` translates `StrPrintFlags`, `AreYouSure` and
`GetOutOfDollar` from Terry A. Davis's `Kernel/StrB.HC`.
`StrPrintFlags` clears its destination and appends each selected list
entry in ascending bit order with `CatPrint`. `Fmt` calls `AreYouSure`
when the caller requests confirmation. `PrintErr` and `PrintWarn` call
`GetOutOfDollar` before printing the caller addresses. Raw output checks
`text.raw_flags`. DolDoc output uses the current task's output document
through `DocPut`, the C++ entry for the reference's `fp_doc_put` call.

Each diagnostic reaches a keyboard device in one string, including
the caller names, the blinking red label and the formatted message.
`UndefinedDefine` uses the same error label without a caller list.
The serial log retains the DolDoc commands. The text comparisons read
the visible labels, and [DiagOutputProbe.HC](../Linux/Fixtures/DiagOutputProbe.HC)
checks the commands and callback counts directly. It also checks the
callers of `LexWarn` and `LexExcept`, literal percent signs, exception
tags and the pending key that `LexExcept` discards before throwing.

The compiler adapters in `Compiler/CExcept.asm` keep the return from
`RaiseHolyC` in `LexExcept` or `UndefinedExtern`. `Kernel/KExcept.HC`
saves eight caller addresses, while `StrPrint.HC` prints four diagnostic
callers. When the parser calls C++ functions directly, `CCmpCaller`
supplies up to seven parser frames after the throw site. A call from
HolyC resumes the walk on the caller's stack. The test checks the first
three saved addresses on a lexer error, a direct call to `UndefinedExtern`
and a call to a declared function with no definition.

The HolyC adapters for `PrintErr` and `PrintWarn` pass their own frames
to the formatter. Depths 0 through 3 there correspond to `Caller(1)`
through `Caller(4)` in Terry A. Davis's `Kernel/StrPrint.HC`. When
`LexAttachDoc` opens a file, it calls `LexDocRead` on the guest stack.
`DocNew`, `FileRead` and `DocLoad` see that caller. A missing file
identifies `FileRead`, `LexDocRead`, `LexAttachDoc` and its caller.

`FileReadAtCpp` passes the translated callers to the reader. On error
`CDiagnosticCaller::Frames` supplies the missing entries and continues
at the HolyC adapter's frame. The same code handles compiler diagnostics.
[FileReadCallers.HC](../Linux/Fixtures/FileReadCallers.HC) captures the
four names, color commands, paths and newlines on fourteen reads through
the file, document, compiler and graphics routines. Internal reads with
no caller information still show dots for unknown callers.

[BootRead.HC](../Linux/Fixtures/BootRead.HC) checks direct directory
calls and reads through `BootRAM` and `BootMHDOldWrite` on temporary
RedSea and FAT32 drives. For a missing subdirectory `FileRead` tries
both spellings locally, then both again for the parent search. Each
attempt prints the filesystem lookup, `Cd`, `DirContextNew` and
`FileRead`, in that order. The fifth message gives the whole filename.
Run this test before `Sup1CodeScraps/Rezip.HC`. That program defines
its own `FileRead` with a single directory lookup. Both VMware guests
reported one lookup on each filesystem when I reversed that order.

`Adam/Opt/Boot/BootRAM.HC` returns on a missing file. The reader has
already printed the error. Both the native RAM boot and master boot
restore paths preserve read exceptions before touching the destination.
The test uses a RAM disk with an empty `0000Boot` directory for the
restore request. It also checks `Drv` and `Compress` from `BootRAM`.

The plain `RedSeaCd`, `FAT32Cd` and `ISO1Cd` links open the routines
that look up the directory and report errors. Each `Cpp` link opens the
adapter that supplies the caller for a direct HolyC invocation.

In `Compiler/CMain.HC::Cmp`, the return value from `FileWrite` is a
cluster number. The compiler ignores it and prints the error count
from compilation. A rejected filename can therefore produce an
`Invalid FileName` message followed by `Errs:0`. A thrown exception
skips that summary. `CmpCpp` frees its temporary module before raising
the exception returned by `FileWriteAtCpp`. The existing six-argument
`FileWriteChecked` import keeps its calling convention.

[BootWrite.HC](../Linux/Fixtures/BootWrite.HC) gets the function address
from the guest hash table. On the small test DVD this avoids the
`ProbeProject.HC` macro that adds a project wrapper around `Cmp`.
The fixture checks the caller for an invalid leaf and all four messages
for a bad directory component. It also checks `Drv`, `BlkDev` and
`StrPrint`. Each case ends with a fresh compile and a read of its
first code byte. The same ten checks run on RedSea and FAT32.

`BlkDevInit` prints both image mount errors in
`Kernel/BlkDev/DskBlkDev.HC`. The read-only mount calls `PrintErr` from
the `BlkDevInit` frame with the device locks released. In the
[VMware test](../Linux/TestVMwareDoc.cpp) both guests must identify
`BlkDevInit &BlkDevAdd &MountFile &ImageMountErrors`.

Terry A. Davis's `Compiler/PrsLib.HC::COCDel` walks labels in creation
order. It warns for each defined label with no uses, then reports the
last undefined name and calls `LexExcept`. The linked compiler does this
after pass 10. The indexed compiler checks the same counts after pass 4,
before layout replaces them with code addresses. It returns through
the C++ cleanup code so the failed function can release its locals and
restore a previous declaration. A branch can target a label through
another label, so the source alone cannot tell which labels are unused.

`Compiler/PrsStmt.UCPP` and `PrsStmtNative.UCPP` retain the enclosing
statement and control structure for a diagnostic inside a branch.
The final caller can depend on code placement when a command runs
outside a named function. The label test uses named HolyC callers
throughout the four frames it compares.

The string probe checks an empty mask, the destination return pointer,
and bits 0, 7 and 63. The guest compiled and ran the probe from source
and from its compiled module. The source probe also ran on TempleOS V5.03.
Both systems printed `SF empty 1 0` and `SF set 1 +A+H+L`.
In the terminal, both systems returned 0 for No and 1 for Yes.
A separate check emitted a dollar character and read the raw or DolDoc
mode bit before and after `GetOutOfDollar`. Both guests returned 1 before
the call and 0 afterward for each output path.
