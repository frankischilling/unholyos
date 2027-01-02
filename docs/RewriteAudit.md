# Rewrite audit

Run `make test-reference-files` with the two reference paths described
below. The check walks a clean extraction of the [pinned TempleOS tree](https://github.com/cia-foundation/TempleOS/tree/c26482bb6ad3f80106d28504ec5db3c6a360732c)
and compares case-sensitive paths with the UnholyOS source tree.
For `.HC` and `.HH`, an exact path or a same-directory, same-basename
`.UCPP`, `.UHPP`, `.asm`, or `.mk` counts as a correspondence. Other files
require the exact tracked path. See [Booting from DVD](Boot.md) for
build and runtime evidence.

| Reference area | Reference files | Corresponding paths | Other paths |
| --- | ---: | ---: | ---: |
| Root files | 10 | 9 | 1 |
| `0000Boot` | 1 | 0 | 1 |
| `Kernel` | 78 | 74 | 4 |
| `Compiler` | 37 | 34 | 3 |
| `Adam` outside DolDoc | 108 | 105 | 3 |
| `Adam/DolDoc` | 28 | 28 | 0 |
| `Apps` | 73 | 73 | 0 |
| `Demo` | 224 | 224 | 0 |
| `Doc` | 97 | 97 | 0 |
| `Misc` | 18 | 18 | 0 |
| `Downloads` | 5 | 2 | 3 |
| `Linux` | 7 | 1 | 6 |
| **Total** | **686** | **665** | **21** |

The [other paths](#other-reference-paths) include five older HolyC
implementations. A path match alone says nothing about how much of a
function the guest implements.

## Native routines and source links

`make test-reference-routines` runs as part of `test-reference-files`.
It reads the pinned Kernel, Compiler and Adam sources and skips the
five older implementations listed below. It excludes prototypes, data
declarations, comments, string literals and DolDoc attachments. For
example, the slider template contains a quoted program. Its functions
only exist after the guest writes and compiles that program.

| Pinned source | HolyC function bodies |
| --- | ---: |
| Kernel | 611 |
| Compiler | 269 |
| Adam | 963 |
| Total in 196 files | 1,843 |

[TestReferenceCode.cpp](../Linux/Bootstrap/TestReferenceCode.cpp) checks
the 1,819 names and 130 assembly declarations against executable symbols
in `Kernel.elf`, `KCfg.o` and `Compiler.o`. The declarations refer to 106
distinct labels. A local assembly label or a data symbol cannot stand in
for a missing entry. GCC and Clang inline three private helpers in
`ACDictGen.UCPP`. The check requires their definitions and the linked
`ACDictGenCpp` entry. Eight drawing and text routines have native SysV
names. Adam binds their original labels when it loads the HolyC files.

The same check follows the exported `HC` and `Cpp` names to their
source lines. In the January 1 DVD builds, both compilers produced 3,616
distinct `HC` and `Cpp` names. The check rejects an absent
link, a different assembly label, a prototype or an empty C++ body.
It also checks a second entry for each of the 459 names that open
installed HolyC programs. For example, `MPDrawIt` opens
`Adam/Gr/SpriteMesh.HC` and `MeshMPDrawItCpp` opens the native entry
in `Adam/Gr/SpriteMesh.UCPP`.

For each of the 1,843 original bodies, the checker follows the selected
source link through to the native definition. Both toolchains found
1,693 C++ definitions and 150 assembly entries. The links for `DocD` and
`DocDm` lead to `Adam/DolDoc/DocPutSExtras.UCPP`. The native `StrPrint`
entry opens in `Kernel/StrPrint.asm`. These three checks now follow the
original source paths without a separate lookup rule. A default argument
with braces cannot turn a declaration into a definition. The assembly
entry must be a linked label or a macro call that defines that label.
A reference in a comment or a `GLOBAL` directive fails the check.

`ExeCmdLine` opens the loop that calls the loaded compiler and runs each
statement. The file and formatted execution links open the assembly
calls in `Compiler/CMain.asm`. The C++ helpers that build the include
string and check the stream context have their own `Cpp` links.
[CommandFrames.HC](../Linux/Fixtures/CommandFrames.HC) checks the saved
arguments, callers and return values of those commands.
[StreamCallers.HC](../Linux/Fixtures/StreamCallers.HC) follows the
active statements, functions and control structures when a `#exe`
block runs during parsing.
[InitCallers.HC](../Linux/Fixtures/InitCallers.HC) checks 38 paths
through declarations and expressions. It compares stack arguments,
return addresses and saved exception locations while the compiler
evaluates a value or reads a token from a stream block.

For 83 Adam functions, the original HolyC and the translated C++ use
the same name. The assembly entry calls the C++ function directly.
The checker follows that call to a second definition, requires executable
code under the callee's name and rejects prototypes and empty bodies.
The DVD check reads the two macro arguments again from the installed
assembly. Both `HOLYC_CPP` and `HOLYC_COMMAND` call their second
argument. For example, `KeyMapFamily` opens the original HolyC body,
`KeyMapFamilyHC` opens the command adapter and `KeyMapFamilyCpp` opens
its C++ callee. The drawing routines follow the same rule.

The Euler, RK4 and RK5 steps run in `Adam/AMathODE.asm`. Their earlier
`Cpp` links follow the loops there. Cash–Karp still has a C++ body.
Its assembly entry calls it with the HolyC frame and a routine for the
five intermediate slopes. [ODEFrames.HC](../Linux/Fixtures/ODEFrames.HC)
checks a six-level call chain from the slope to the task that requested
a window update. It also checks the five intermediate callbacks after a
buffer change and compares 480 adaptive steps against the stock DVD.

| Manual name | File | Line |
| --- | --- | ---: |
| `MN:GrPlot1` | `Adam/Gr/GrPrimatives.HC` | 81 |
| `MN:GrPlot1HC` | `Adam/Gr/GrPrimatives.asm` | 38 |
| `MN:GrPlot1Cpp` | `Adam/Gr/GrPrimatives.UCPP` | 88 |

The last spelling is an editor lookup. It adds no global to the
compiler. The mesh wrappers have a `GuestHC` suffix. For example,
`MN:MeshInitGuestHC` opens the assembly and `MN:MeshInitCpp` opens
the C++ definition. A user's live definition takes precedence over an
indexed name. These checks verify the source locations. The runtime
comparisons below exercise particular paths through the code.

The block transfer names illustrate the two calling conventions.
When the active HolyC source link is unavailable, `MN:BlkRead` opens
`BlkReadGuestCpp` in `Kernel/BlkDev/DskBlk.UCPP`. `MN:BlkReadCpp`
opens the native helper. `MN:BlkReadHC` opens the `BLK_TRANSFER` call
in `Kernel/KUtils.asm`. `make test-doldoc-help` checks this fallback for
both block transfers after temporarily clearing the live source link.

The check also opens the indexed source line for each name. It checks
both private `DrawIt` callbacks and both `MakeAll` commands separately.
For the 22 sound names shared with `Adam/Snd`, the link follows the
`ASnd` include in Terry A. Davis's `Adam/MakeAdam.HC`. These checks can
catch a lost entry or a misdirected link. They cannot establish calling
conventions, behavior or the completeness of a function body.

The [VMware symbol comparison](VMware.md#compare-live-symbols-after-makehome)
reads both running systems after `MakeHome`. It compares 14,106 visible
records, including callback signatures, frames for 1,562 functions,
1,043 instruction forms and the source lines for 42 help files. The
native DVD has 987 additional records, including 719 loader exports.

Of the functions present on both DVDs, 555 have a different local
frame or argument register assignment and 534 omit local registers
from the used mask. All of these entries resolve to assembly on the
native DVD. Their argument lists and clobber masks agree. The probe
checks the absence of HolyC locals at those entries. A HolyC body
must match the stock frame, argument registers and used mask.

The same probe asks [EdLinkCvt](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Adam/DolDoc/DocLink.HC#L197)
for every visible manual name. On Workstation it then calls
`Ed(link,EDF_BAIL)` to load the requested document and find the line.
The native DVD opened 5,702 links in 384 installed files. Of those,
3,339 matched indexed definitions and 2,342 matched stock HolyC locations.
The other 21 were declarations in the installed DVD and sound sources.
The stock Home table lacks those names. Of 4,928 names on the stock DVD,
four failed lookup and ten pointed to missing temporary documents.

`make test-doldoc-help` opens the 692 manual destinations found on the
DVD and checks 971 file links. It calls the editor on the 969 present
files or locations, including 485 numbered links in 167 files. The
other two refer to Home's registry. The test checks that both paths
are unresolved on the DVD. `make test-distro-boot` opens both on a
writable installation. The scan includes raw `A=` fields and escaped
strings. In a separate Workstation check the stock DVD opened the 440
numbered links for which it has files.

## Distribution files

Set `TEMPLEOS_REFERENCE_DIR` to a clean extraction of revision
`c26482bb6ad3f80106d28504ec5db3c6a360732c` with the original line
endings. Set `TEMPLEOS_REFERENCE_ISO` to Terry A. Davis's TempleOS V5.03
DVD. The image used for this audit has SHA-256
`5d0fc944e5d89c155c0fc17c148646715bc1db6fa5750c0b913772cfec19ba26`.

[VerifyReferenceFiles.hpp](../Linux/Bootstrap/VerifyReferenceFiles.hpp)
compares the 686 Git paths and 652 DVD paths with the built RedSea DVD.
It expands compressed files and checks every byte, including attachments
after the DolDoc text. Of 687 distinct paths, 616 match the Git copy and
55 match the DVD copy. Two originals come from `Doc/Source` alone.
The native startup path replaces `StartOS.HC`, and the desktop uses a
local `PersonalMenu.DD`. The installer, `Once.HC`, all five Home files
and the Kernel, Compiler and Adam projects are available at their
original paths. Where both originals match, the count includes the
file once under Git.

The four edited documents retain the reference bytes around the changes
described below. The build generates the two binaries and two maps. Eight
files belong to the host distribution, including the top-level
`ReadMe.TXT` and the seven files in `Linux`.

The DVD and FAT32 disk include all six V5.03 downloads. The source tree
has five of them. The DVD also has
`Downloads/TemplarLetters/TSheikhs/171207SerialPort.DD.Z`. The
[host tools](TOSZ.md) explain how the build keeps the original
downloads separate from the programs it runs.

## Applications and demos

The DVD carries all 73 files under `Apps` and 224 under `Demo`.
[ProgramFiles.LST](../Linux/Fixtures/ProgramFiles.LST) gives each path,
the original source of its bytes and a 64-bit FNV-1a checksum of the
expanded file. Of these, 247 match Terry A. Davis's pinned Git tree.
The other 50 match his V5.03 DVD. The check includes attachments after
the first zero byte. `make test-supplemental-media` reads the installed
files from the DVD and checks the hard disk copy.

For a byte comparison, set `TEMPLEOS_REFERENCE_DIR` to an extraction
of the pinned Git archive without line ending conversion. Set
`TEMPLEOS_REFERENCE_ISO` to the unmodified V5.03 DVD and run
`make test-program-originals`. A match establishes the contents of the
media. Runtime tests cover individual programs. For example,
`make test-core-language-demos` loads the original `Demo/CompileDemo.HC`,
checks seven expression results and reads all ten iterations of the
loop that `ExePrint` compiled.

The same check runs `Demo/Directives.HC` and reads both links in the
saved DolDoc output. The displayed addresses point 11 bytes ahead of
the numeric values on their lines. The two targets lie at offsets
`0x87` and `0xAD` in `Directives`. The [account test](Boot.md)
loads `TOSNIST`, `TOSToHtml`, `TOSBlog`, `TOSHolySpirit` and `TOSIns`
from the original account example. Its [VMware comparison](VMware.md#check-the-first-x-caliber-tip-and-supplemental-drafts)
checks eleven results on the two live DVDs. The same run tests the
two `Install.HC` files that Span and ToTheFront leave out of `Run.HC`.
The suite opens `Demo/Graphics/LightTable.HC`. The account test opens
the separate `Demo/AcctExample/LightTable.HC` and checks the line,
spline, canvas reset and restored task settings.

## DolDoc

### Runtime files

All rows refer to `Adam/DolDoc/`. [DocExt.UHPP](../Adam/DolDoc/DocExt.UHPP)
holds the native counterparts of the reference forward declarations.

| TempleOS file | UnholyOS path |
| --- | --- |
| `DocBin.HC` | [DocBin.UCPP](../Adam/DolDoc/DocBin.UCPP), [DocBin.asm](../Adam/DolDoc/DocBin.asm) |
| `DocChar.HC` | [DocChar.UCPP](../Adam/DolDoc/DocChar.UCPP), [DocChar.asm](../Adam/DolDoc/DocChar.asm) |
| `DocClipBoard.HC` | [DocClipBoard.UCPP](../Adam/DolDoc/DocClipBoard.UCPP) |
| `DocCodeTools.HC` | [DocCodeTools.UCPP](../Adam/DolDoc/DocCodeTools.UCPP), [DocCodeToolsLex.UCPP](../Adam/DolDoc/DocCodeToolsLex.UCPP), [DocCodeTools.UHPP](../Adam/DolDoc/DocCodeTools.UHPP), [DocCodeTools.asm](../Adam/DolDoc/DocCodeTools.asm) |
| `DocDblBuf.HC` | [DocDblBuf.UCPP](../Adam/DolDoc/DocDblBuf.UCPP), [DocDblBuf.asm](../Adam/DolDoc/DocDblBuf.asm) |
| `DocEd.HC` | [DocEd.UCPP](../Adam/DolDoc/DocEd.UCPP), [DocEd.asm](../Adam/DolDoc/DocEd.asm) |
| `DocExt.HC` | [DocExt.UHPP](../Adam/DolDoc/DocExt.UHPP) |
| `DocFile.HC` | [DocFile.UCPP](../Adam/DolDoc/DocFile.UCPP), [DocFile.asm](../Adam/DolDoc/DocFile.asm) |
| `DocFind.HC` | [DocFind.UCPP](../Adam/DolDoc/DocFind.UCPP), [DocFind.asm](../Adam/DolDoc/DocFind.asm) |
| `DocForm.HC` | [DocForm.UCPP](../Adam/DolDoc/DocForm.UCPP), [DocForm.asm](../Adam/DolDoc/DocForm.asm) |
| `DocGet.HC` | [DocGet.UCPP](../Adam/DolDoc/DocGet.UCPP), [DocGet.asm](../Adam/DolDoc/DocGet.asm) |
| `DocGr.HC` | [DocGr.UCPP](../Adam/DolDoc/DocGr.UCPP), [DocGr.UHPP](../Adam/DolDoc/DocGr.UHPP), [DocGr.asm](../Adam/DolDoc/DocGr.asm) |
| `DocHighlight.HC` | [DocHighlight.UCPP](../Adam/DolDoc/DocHighlight.UCPP) |
| `DocInit.HC` | [DocInit.UCPP](../Adam/DolDoc/DocInit.UCPP), [DocInit.asm](../Adam/DolDoc/DocInit.asm) |
| `DocLink.HC` | [DocLink.UCPP](../Adam/DolDoc/DocLink.UCPP), [DocLink.asm](../Adam/DolDoc/DocLink.asm) |
| `DocMacro.HC` | [DocMacro.UCPP](../Adam/DolDoc/DocMacro.UCPP) |
| `DocNew.HC` | [DocNew.UCPP](../Adam/DolDoc/DocNew.UCPP), [DocNew.asm](../Adam/DolDoc/DocNew.asm) |
| `DocPlain.HC` | [DocPlain.UCPP](../Adam/DolDoc/DocPlain.UCPP), [DocPlain.asm](../Adam/DolDoc/DocPlain.asm), [DocPlainFlags.UCPP](../Adam/DolDoc/DocPlainFlags.UCPP), [DocPlainFlags.asm](../Adam/DolDoc/DocPlainFlags.asm) |
| `DocPopUp.HC` | [DocPopUp.UCPP](../Adam/DolDoc/DocPopUp.UCPP), [DocPopUp.asm](../Adam/DolDoc/DocPopUp.asm), [DocPopUpGet.UCPP](../Adam/DolDoc/DocPopUpGet.UCPP), [DocPopUpGet.asm](../Adam/DolDoc/DocPopUpGet.asm) |
| `DocPutKey.HC` | [DocPutKey.UCPP](../Adam/DolDoc/DocPutKey.UCPP), [DocPutKey.UHPP](../Adam/DolDoc/DocPutKey.UHPP), [DocPutKey.asm](../Adam/DolDoc/DocPutKey.asm) |
| `DocPutS.HC` | [DocPutS.UCPP](../Adam/DolDoc/DocPutS.UCPP), [DocPutS.asm](../Adam/DolDoc/DocPutS.asm) |
| `DocRecalc.HC` | [DocRecalc.UCPP](../Adam/DolDoc/DocRecalc.UCPP), [DocRecalc.asm](../Adam/DolDoc/DocRecalc.asm) |
| `DocRecalcLib.HC` | [DocRecalcLib.UCPP](../Adam/DolDoc/DocRecalcLib.UCPP), [DocRecalcLib.asm](../Adam/DolDoc/DocRecalcLib.asm) |
| `DocRun.HC` | [DocRun.UCPP](../Adam/DolDoc/DocRun.UCPP) |
| `DocTerm.HC` | [DocTerm.UCPP](../Adam/DolDoc/DocTerm.UCPP), [DocTerm.asm](../Adam/DolDoc/DocTerm.asm) |
| `DocTree.HC` | [DocTree.UCPP](../Adam/DolDoc/DocTree.UCPP) |
| `DocWidgetWiz.HC` | [DocWidgetWiz.UCPP](../Adam/DolDoc/DocWidgetWiz.UCPP), [DocWidgetWiz.UHPP](../Adam/DolDoc/DocWidgetWiz.UHPP), [DocWidgetWiz.asm](../Adam/DolDoc/DocWidgetWiz.asm) |
| `MakeDoc.HC` | [MakeDoc.UCPP](../Adam/DolDoc/MakeDoc.UCPP), [MakeDocHelp.UCPP](../Adam/DolDoc/MakeDocHelp.UCPP) |

The [terminal link probe](../Linux/Fixtures/DocTermLinksProbe.HC) follows
the ten function names in Terry A. Davis's `DocTerm.HC` and `DocLink.HC`.
It reads the definition at each destination, checks the help index and
visibility, and compares the click handlers installed by `DocNew` and
`DocTermNew` with their HolyC addresses. The editor opens the installed
files under `::/Adam/DolDoc`. The original archive links remain available.

[DocTermFrames.HC](../Linux/Fixtures/DocTermFrames.HC) checks both border
layouts with a full task title, empty and nested menus, and a path lookup.
It splits a number, a string and a line comment across two inputs. The
case for a closing brace checks the lookahead that pops the include.
Each check compares the saved callers, the result and the stack pointer.

The boot test checks the 28 functions in `DocNew.HC` and `DocFile.HC`
and checks that all 1,566 named definitions in `KernelA.HH` appear in
the startup dictionary. It checks the replacement text, source line and
help topic for 222 of those definitions in addition to the existing
keyboard and block pool checks. The name check alone says nothing about
how the remaining definitions expand. [KernelHeaderProbe.HC](../Linux/Fixtures/KernelHeaderProbe.HC)
uses the stack offsets and register macros in assembly, reads both FAT32
directory layouts as bytes and writes the integer and floating-point
views of the task answer.
The [entry test](../Linux/Fixtures/DocNewEntryProbe.HC) changes the
defaults for new entries, copies a sprite attachment and removes soft
line breaks. The [insertion test](../Linux/Fixtures/DocInsertProbe.HC)
checks the text and cursor at three column boundaries. The
[keyboard test](../Linux/Fixtures/DocScanCodeProbe.HC) checks the
scan codes, bit masks and expression text that HolyC programs read.

Two more checks run under `make test-doc-callbacks`.
The [task title test](../Linux/Fixtures/TaskTitleProbe.HC) reads all 144 bytes
of `CTask.task_title`. In `Kernel/KTask.HC`, `ExeCmdLine` copies 143 bytes
from a text buffer. A document supplies text entries and dots for tabs and
line breaks. The loop adds a terminator only if space remains in those
143 bytes. `DocEd` also leaves byte 143 alone when it copies the filename.
For a short string at the edge of mapped guest memory, the native command
loop stops at the terminator if the full range is unavailable.

The [editor path test](../Linux/Fixtures/DocEditPathProbe.HC) follows
file, symbol and address links to inherited files on a RAM drive.
TempleOS reads defaults from the parent directory. UnholyOS also looks
in `/Doc/Source` for archived defaults. When `EdLinkCvt` follows a symbol
or address, `DocFileEd` still needs the requested Home name for the title
and for `DocWrite`. The test checks the saved character and cursor in each
Home copy and verifies that all three originals stayed intact.

[DocIndexProbe.HC](../Linux/Fixtures/DocIndexProbe.HC) reads the installed
symbol table and follows every manual link on the DVD. It compares
`EdLinkCvt` and `DocLinkFile`, checks that the file exists and verifies
the line against the index or a live HolyC definition. It also shadows
a document value with a different source and checks the original after
removing the local entry. On writable media it samples the table and
checks all the boot, registration and system definitions and exported
assembly labels. The archive can change between calls on that drive.

In `Adam/DolDoc/DocLink.HC`, `EdLinkCvt` follows the source link of a
known symbol even when the string is empty. Without `EDF_BAIL` this
opens `blkdev.tmp_filename`, which can contain a search and occurrence
number. UnholyOS first checks the installed index for a translation
when the live link is empty. A missing index on a small boot image
leaves the document unchanged. [DocLiveLinksProbe.HC](../Linux/Fixtures/DocLiveLinksProbe.HC)
checks both empty and null links, the bail result and an unknown name.

For an unknown name, the index can open a unique definition in an
installed app, demo, snippet or supplemental program before it runs.
The indexer reads compressed programs from their archives. It keeps
kernel, compiler and Adam definitions ahead of optional code, including
the second `FileWrite` in `Sup1CodeScraps/Rezip.HC`. A live name with
no source cannot borrow a body from another program. The guest help
test opens `MN:CompileDemo` and `MN:BinRep` and checks the live-name
case with a local definition of `CompileDemo`.

For assembly in an installed program, `make test-doldoc-help` checks
the filename and line of 69 labels and declarations before the program
runs. It opens `MN:DBG16_PUTS` in the compressed supplemental file and
`MN:Beeps` in the original demo. [The boot tests](Supplemental.md)
compile the debug routines and exercise both stages of `NewOS.HC`.

[LaunchPathProbe.HC](../Linux/Fixtures/LaunchPathProbe.HC) checks the
order of path errors in Terry A. Davis's `Adam/DolDoc/DocPopUp.HC` and
`DocLink.HC`. With a current directory, `FileNameAbs` checks the current
drive before formatting even a drive-qualified name. `AdamFile`,
`PopUpFile` and `PopUpRunFile` propagate that error before dispatch.
`EdLinkCvt` leaves the caller's outputs alone on an exception. A definition
link skips filename conversion and a file link goes through it again when
`DocLinkFile` searches parent directories.

When a malformed file link raises `StrPrint`, F5 in `DocPutKey.HC` and
`TermRightClickLink` in `DocTerm.HC` still hold the document lock. The
probe checks the owner and releases the lock after each catch. It also
checks that `DocLinkChk` can validate a Bible link after a directory
disappears. An invalid drive raises `Drv` instead. Both guests printed
`Launch path FFFF 7F DONE`.

The guest's `FileNameAbs` checks the requested spelling and its `.Z`
alternate. A hit also tells the outer `MN:` lookup that the live source
exists. A miss passes the same absolute name to the search for inherited
files and archived sources. [LinkNameFrames.HC](../Linux/Fixtures/LinkNameFrames.HC)
checks the live callers through two levels of `EdLinkCvt`, including the
return through `DocLinkFile`.

[DocIndexChanges.HC](../Linux/Fixtures/DocIndexChanges.HC) changes a
symbol's line number without changing the file's cluster, length or
timestamp. It checks two concurrent readers, a damaged archive, deletion,
and the order of plain and resident compressed files. The DVD and
hard-disk runs use a temporary RAM drive for those edits. The two
links to `~/Registry.HC` resolve to the account's compressed file after
installation. On a fresh DVD the registry exists only in memory.

TempleOS looks up manual names in the live symbol table. UnholyOS also
has a file index for native definitions. In a hand-edited `Symbols.TXT`
or `Symbols.TXT.Z`, the last row can end at the last digit of its line
number. [DocSymbolLength](../Adam/DolDoc/DocLinkIndex.UHPP) accepts
that row, LF and CRLF. It rejects empty paths, control bytes and missing,
zero, negative or overflowing line numbers before passing a file link to
`EdLinkCvt`. Direct file links keep the parsing rules in Terry A. Davis's
`Adam/DolDoc/DocLink.HC`. The DVD build still requires LF at the end of
every generated row.

The DVD writer follows `Adam/Opt/Boot/DskISORedSea.HC::RedSeaISO9660Stage1`.
For an ordinary DVD the writer copies the 465 bytes between
`BDVD_START` and `BDVD_END`, zeroes the rest of the 2,048-byte sector
and patches the extent. The 286th sector and high debug images need
the extended read loop after `BDVD_END`.
`test-iso9660-writer` compares the guest sector with that DVD and checks
the eight extent bytes against the guest's stage-two file.
`test-dvd-loader-boundary` checks the ordinary loader against the
TempleOS bytes and boots the largest low image at all four shifts.

The index distinguishes a translated routine from an adapter that
only supplies arguments and calls it. For example, `MN:InstEntryFind`
can open the instruction search while `MN:InstEntryFindCpp` opens the
adapter that supplies a 15-byte reader. A live HolyC declaration still
takes precedence. [DocBodyLinksProbe.HC](../Linux/Fixtures/DocBodyLinksProbe.HC)
temporarily clears each live link to check the fallback, restores it
and reads both source lines from the DVD. For `Doc2PlainText`, a separate
check opens the shared formatter and both of its adapters.

The native fallback also opens a unique NASM or C++ macro at its
definition. For example, `MN:AMATH_INVERSE` opens `Adam/AMath.inc`.
The labels it emits still open the individual invocations. The two
register macros in Terry A. Davis's `Kernel/KernelA.HH` keep their
HolyC destinations. The index omits repeated definitions such as
`KERNEL_EXPORT`. The media check follows native include directives
and compares the macro line numbers with the sources on the DVD.

`DocRead` treats `.inc` and `.inc.Z` as plain source so a dollar sign
in a string survives a read. `DocRecalc` uses NASM highlighting when
the first text entry begins with `;` or `%`, as in the shipped assembly
includes. Other includes use UnholyC++ highlighting.

The [VMware checks](VMware.md#compare-directory-errors-and-document-macros)
exercise both file and document errors. In `Adam/DolDoc/DocRun.HC`,
`DocEntryRun` takes the action indicated by a macro flag even for a null
field. [DocEntryFrames.HC](../Linux/Fixtures/DocEntryFrames.HC) checks
the first two allocations for eight left and right macros. The first
comes from `SysTry`. The second comes from `StrPrintJoin` in `In`
or `InStr`. In both cases the trace leads to `DocEntryRun`. The probe
also checks stack balance, ownership of the document, the command
byte and the action result.

[MacroInputFrames.HC](../Linux/Fixtures/MacroInputFrames.HC) checks
the suffixes sent by the symbol and dictionary completion commands,
two repetitions of a recorded character and the two jobs delivered
to a second task. It checks the calls to `Cmd2MT`, `SysMacro2Str`,
`InStr` and `XTalkStrWait`. With logging off it compares the text for
all 512 bits of `char_bmp_macro` and nine integer boundary cases
against `StrPrint`. Both VMware guests returned `Macro input frames 1F DONE`.

[HelpFrames.HC](../Linux/Fixtures/HelpFrames.HC) follows the 60 calls
to allocate or free strings in a comment with six tabs and two help
index lookups. It checks the editor commands, the shortened result
and the semicolon that `HelpIndexStr` restores after the copy.
It also checks the stack and the two rows that `Who` prints in name
and address order. Each sort takes 53 heap calls including the
allocation and release of the temporary buffer in `QSort`.
A separate VMware comparison used a running editor for four source
comments and checked the same two index lookups. All 203 calls matched
in size, order and caller names through the test function.

In `Kernel/BlkDev/DskDirContext.HC`, a formatting exception from
`Cd` skips the restoration of the silent flag. The caller sees the
exception before `FileFind` tries another spelling or clears the result.

`DocLoad` calls `DocTop` under the existing document lock, as in
`Adam/DolDoc/DocFile.HC`. Forms skip to the first control before the
layout pass restores any saved cursor. If `FileNameAbs` throws in
`DocRead`, the HolyC caller catches the error with the document, search
state and dollar buffer still on the task heap. Both guests did this
for `Q:/Missing.DD` on a machine without drive Q. The checked C++
reader releases the temporary document before it returns an error.
`MN:DocRead` opens the shared body. The native and guest adapters have
separate links. In `Adam/Opt/Utils/LinkChk.HC`, `progress2_max` changes
before flag scanning and drive selection, even if either call throws.
If an address link throws during the scan, both documents stay locked
and the task keeps the failing document's output and directory.
[LinkChkProbe.HC](../Linux/Fixtures/LinkChkProbe.HC) checks those values
before restoring its test environment.

[UtilityFiles.HC](../Linux/Fixtures/UtilityFiles.HC) calls the original
utilities from `Adam/Opt/Utils/MakeUtils.HC` on TempleOS and the native
entries on UnholyOS. `make test-storage-services` checks 34 file operations
and 13 diagnostic checks. The expected result is
`Utility files 3FFFFFFFF 1FFF DONE`. The first failed write leaves the
caller on the output drive. In `ToTXT.HC`, a failed read leaves the
settings pushed, while the write runs after `SettingsPop`. The fixture
restores both settings and the directory before the next program.

[MakeUtils.UHPP](../Adam/Opt/Utils/MakeUtils.UHPP) carries the original
caller names through `DocRead` and `FileRead`. On an error, the utility
releases its temporary documents and directory lists before it raises
the HolyC exception. `Diff` reports each missing input separately.

The boot test checks another 12 functions from `DocFind.HC`, the two
editor form classes, the ten terminal menu choices and the three replace
dialog choices. `EdGoToLine` uses the same form as Ctrl+G. The compiler
module contains all twelve C++ functions and their HolyC adapters.
`make test-doc-find` opens the form both ways, checks the cursor and exercises
search, selection, replacement and filtering.

[DocDelimiters.HC](../Linux/Fixtures/DocDelimiters.HC) checks 56 cases
from `Adam/DolDoc/DocPutS.HC` and the line helpers in `DocFile.HC`.
The [print tests](Boot.md#doldoc-text-and-delimiters) exercise all three
writable delimiter tables and verify callback order, tag allocation,
column counts and the saved file after a line edit.

### Documents and menus

All 113 reference `.DD` files have the original tracked path.
Of these, 108 have identical Git blobs. [Doc/HelpIndex.DD](../Doc/HelpIndex.DD)
names both systems in its hardware links. [Doc/Requirements.DD](../Doc/Requirements.DD)
links to the current build above Terry A. Davis's original text.
[Doc/FileUtils.DD](../Doc/FileUtils.DD) explains
source line counting. [Doc/ChgLog.DD](../Doc/ChgLog.DD) directs a historical
link to the archived 5.02 source. [PersonalMenu.DD](../PersonalMenu.DD)
opens the UnholyOS menu. Terry A. Davis's
[Doc/EdPullDown.DD](../Doc/EdPullDown.DD) is one of the identical files.
The DVD stores it as `Doc/EdPullDown.DD.Z`.
The distribution includes the restored documents.
`Adam/DolDoc/MakeDocHelp.UCPP`, `Adam/Ctrls/MakeCtrls.UCPP`, and
`Adam/God/MakeGod.UCPP` register the original DolDoc, Ctrls and God documents
as help index headings in Adam's namespace, following the reference startup
directives. `make test-adam-help` opens the Ctrls and God headings in QEMU.
`make test-doldoc-help` follows the DolDoc link to the original overview.

[Booting A PC](../Doc/Boot.DD) keeps the original article and its diagram.
The DolDoc test checks all 21 links, including two to `StartOS.HC` that
use the displayed file name. [About UnholyOS](../Doc/AboutUnHolyOS.DD) links to both that
article and the [UnholyOS DVD guide](../Doc/UnholyBoot.DD).

<details>
<summary>DolDoc documents with tracked paths (113)</summary>

```text
Adam/God/HSNotes.DD
Adam/God/Vocab.DD
Apps/Budget/Accts.DD
Apps/Psalmody/Help.DD
Compiler/OpCodes.DD
Demo/AcctExample/PersonalMenu.DD
Demo/AcctExample/PersonalNotes.DD
Demo/AcctExample/TOS/TOSPolicies.DD
Demo/DolDoc/DemoDoc.DD
Demo/Games/Stadium/StadiumBG.DD
Demo/InFile/InEd.DD
Demo/Lectures/64BitAsmQuiz.DD
Demo/RevFileDemo/DemoPoemBwd.DD
Demo/ToHtmlToTXTDemo/DemoInPage.DD
Doc/AboutTempleOS.DD
Doc/Asm.DD
Doc/AutoComplete.DD
Doc/Bit.DD
Doc/BlkChain.DD
Doc/Boot.DD
Doc/CharOverview.DD
Doc/Charter.DD
Doc/ChgLog.DD
Doc/CmdLineOverview.DD
Doc/CompilerOverview.DD
Doc/Credits.DD
Doc/Ctrls.DD
Doc/Customize.DD
Doc/CutCorners.DD
Doc/D3.DD
Doc/Date.DD
Doc/DbgFunSeg.DD
Doc/DbgOverview.DD
Doc/Define.DD
Doc/Demands.DD
Doc/DemoIndex.DD
Doc/Directives.DD
Doc/DolDoc.DD
Doc/DolDocOverview.DD
Doc/EdPullDown.DD
Doc/FAQ.DD
Doc/Features.DD
Doc/FileLowLevel.DD
Doc/FileMgr.DD
Doc/FileMgrPullDown.DD
Doc/FileUtils.DD
Doc/Frame.DD
Doc/GRFiles.DD
Doc/Glossary.DD
Doc/God.DD
Doc/GraphicsOverview.DD
Doc/GuideLines.DD
Doc/Hash.DD
Doc/HeapDbg.DD
Doc/HelloWorld.DD
Doc/HelpIndex.DD
Doc/HelpSystem.DD
Doc/HolyC.DD
Doc/InFile.DD
Doc/Install.DD
Doc/Job.DD
Doc/KeyAlloc.DD
Doc/KeyDev.DD
Doc/Lex.DD
Doc/MemOverview.DD
Doc/Menus.DD
Doc/Mouse.DD
Doc/Msgs.DD
Doc/MultiCore.DD
Doc/NewASCII.DD
Doc/ODE.DD
Doc/Once.DD
Doc/Options.DD
Doc/Pags.DD
Doc/PreProcessor.DD
Doc/Print.DD
Doc/Profiler.DD
Doc/Que.DD
Doc/Quirks.DD
Doc/RedSea.DD
Doc/Reliability.DD
Doc/Requirements.DD
Doc/Resource.DD
Doc/ScopingLinkage.DD
Doc/Snd.DD
Doc/Sprite.DD
Doc/SpriteBitMap.DD
Doc/SpriteEd.DD
Doc/SpriteEdText.DD
Doc/SpriteMain.DD
Doc/SpriteSideBar.DD
Doc/StandBy.DD
Doc/Start.DD
Doc/StdOutTask.DD
Doc/StdTempleOSPC.DD
Doc/Strategy.DD
Doc/Streams.DD
Doc/TOSZ.DD
Doc/TextBase.DD
Doc/TimeCycles.DD
Doc/TimeDate.DD
Doc/TimeHPET.DD
Doc/TimeJiffy.DD
Doc/Tips.DD
Doc/Transform.DD
Doc/Upgrade.DD
Doc/Welcome.DD
Doc/WhyNotMore.DD
Doc/Widget.DD
Doc/Windows.DD
Misc/PCIDevices.DD
PersonalMenu.DD
PersonalNotes.DD
```

</details>

## Other reference paths

The list includes original build inputs, generated artifacts and host
utilities. The native build generates `0000Boot/0000Kernel.BIN.C`,
`Compiler/Compiler.BIN`, and the kernel and compiler maps under `build/`.
The [original-project build](Boot.md#rebuilding-the-original-holyc-kernel-and-compiler)
takes `Compiler/Compiler.PRJ` and `Kernel/Kernel.PRJ` from the pinned
reference checkout.

The DVD archives the five older HolyC files listed here. The reference
projects select `DskClus`, `KMain`, `DskChk`, `DskPrt` and `ScrnCast`.
The audit follows those include directives and checks each corresponding
native source path.

The literal path count below includes Linux commands that now build
from C++20. [Linux host tools](TOSZ.md) covers `GodPassage`,
`GodWords`, `GodWords100`, both copies of `gw` and both `TOSZ` binaries.
The two `make_tosz` scripts have Make targets with the same names.
Supplemental 1 retains the original scripts under `Home/Supplemental/Sup1Bin`.

<details>
<summary>Root files (1)</summary>

```text
ReadMe.TXT
```

</details>

<details>
<summary>0000Boot (1)</summary>

```text
0000Boot/0000Kernel.BIN.C
```

</details>

<details>
<summary>Kernel (4)</summary>

```text
Kernel/BlkDev/DskCluster.HC
Kernel/KEnd.HC
Kernel/Kernel.MAP
Kernel/Kernel.PRJ
```

</details>

<details>
<summary>Compiler (3)</summary>

```text
Compiler/Compiler.BIN
Compiler/Compiler.MAP
Compiler/Compiler.PRJ
```

</details>

<details>
<summary>Adam (3)</summary>

```text
Adam/ABlkDev/ChkDsk.HC
Adam/ABlkDev/PrtDsk.HC
Adam/Gr/GrMV.HC
```

</details>

<details>
<summary>Downloads (3)</summary>

```text
Downloads/Linux/TOSZ
Downloads/Linux/gw
Downloads/Linux/make_tosz
```

</details>

<details>
<summary>Linux (6)</summary>

```text
Linux/GodPassage
Linux/GodWords
Linux/GodWords100
Linux/TOSZ
Linux/gw
Linux/make_tosz
```

</details>

## Remaining kernel work

- [LoadFrames.HC](../Linux/Fixtures/LoadFrames.HC) checks the guest
  path through Terry A. Davis's `Kernel/KLoad.HC`. Public `Load` now
  walks the serialized table in place. It leaves the module and its
  symbols with the guest and retains no internal copy of the patch
  records. The [VMware comparison](Boot.md#loader-callbacks) covers
  deferred imports, heap exports, entry calls and rejected input.
  The internal boot loader still needs its descriptor to bind reverse
  imports and check module startup.

- The [raw boot screen](VMware.md#compare-the-raw-boot-screen) matches
  the expected 38,400 bytes in both VMware guests at 480 and 1,024 MiB.
  The expected rows use each guest's own build time and disk ranges.
  `KMain` now enables interrupts before the two-millisecond wait and
  the second stage of interrupt setup. The primary IDE probes check
  DRQ independently of the other status bits.

- [Keyboard.UCPP](../Kernel/SerialDev/Keyboard.UCPP) and
  [Keyboard.asm](../Kernel/SerialDev/Keyboard.asm) share the five writable
  tables from Terry A. Davis's `Kernel/SerialDev/Keyboard.HC` with HolyC.
  [KeyTablesProbe.HC](../Linux/Fixtures/KeyTablesProbe.HC) printed
  `Key tables 7F A6D815D7FA8A2544 DONE` on the original DVD and UnholyOS.
  It checks the initial bytes, the first match after an edit, and the
  Shift and Ctrl table boundaries. The boot test checks the source links
  for 15 keyboard and mouse routines, seven globals and the five tables.
  The [PS/2 timing checks](PS2.md) cover the flush interval and read
  timeout with HPET, plus simulated counter wrap with and without HPET.
  Recovery on physical hardware remains open.

- In Terry A. Davis's `Kernel/SerialDev/Mouse.HC`, `MsUpdate` stores the
  low byte of each button argument. `LBEqu` then sets or clears one bit of
  `kbd.scan_code` for each button. Passing 2 and 255 through C++ `bool`
  previously changed unrelated scan flags. [Mouse.UCPP](../Kernel/SerialDev/Mouse.UCPP)
  now stores both bytes and uses the locked bit operations from
  `Kernel/KUtils.HC::_LBEQU`. [MouseButtonsProbe.HC](../Linux/Fixtures/MouseButtonsProbe.HC)
  checks those bytes, the scan flags, `MsSet` defaults and fractional grid
  coordinates with `test-mouse-state` and `--mouse-state-reference`.

- The 37 debugger functions in [RuntimeDebugger.inc](../Compiler/RuntimeDebugger.inc)
  use the visibility and help categories from Terry A. Davis's `Kernel/KernelC.HH`.
  Their source links open the implementations in `KDbg.HC`, `KMisc.HC` and
  `Display.HC`. The boot test checks the links, argument counts, flags and
  entry addresses against the original sources and the running export table.
  [DebugRecordsProbe.HC](../Linux/Fixtures/DebugRecordsProbe.HC) checks
  breakpoint insertion, lookup, toggling and removal on a scratch buffer.
  Both guests printed `Debug records FF DONE`. The interactive debugger
  test also checks that a single step advances the saved instruction pointer.

- [PrivateMapProbe.HC](../Linux/Fixtures/PrivateMapProbe.HC) reads the
  relative calls in the `FileRead` and `ExePutS` adapters. It checks
  the target names, instruction offsets, file names, line numbers,
  editor links, `PutSrcLink` and `Ui`. The guest then opens
  `Kernel/BlkDev/DskFile.UCPP` and `Compiler/CMain.UCPP` at those
  addresses. Private labels are a native addition. The test for the
  original DVD still opens the HolyC definition of `Cmp`.

- [PromptPathProbe.HC](../Linux/Fixtures/PromptPathProbe.HC) checks
  `DirCur` in Terry A. Davis's `Kernel/BlkDev/DskStrA.HC`. A task with no
  directory can read input without a drive. With a directory but no valid
  drive, `Compiler/CMisc.HC::CmdLinePmt` prints the pending answer and
  raises `Drv` before asking for input. Both pickers in
  `Adam/DolDoc/DocPopUp.HC` check the default directory before opening a
  window. In `Adam/TaskSettings.HC`, a failed push leaves the settings
  stack intact. A pop removes the entry before changing directories.
  If `Cd` raises an exception, the remaining settings stay unchanged.
  A native caller frees its unpublished record if `DirCurChecked` fails.
  The HolyC entry calls `CAlloc` and `DirCur` in order. A `Drv` exception
  leaves the record unlinked as in the original routine.
- `Kernel/BlkDev/MakeBlkDev.HC` omits the pinned reference's
  `FileSysISO.HC`. UnholyOS uses its directory traversal and
  single-byte name rules for read-only Joliet volumes. Other ordinary
  descriptors still expose raw blocks. Fixed-size contiguous read-only
  and writable RedSea file-backed devices are implemented, including
  contiguous FAT32 files, nested images, optical backing pins, and
  the mounted-image guest ISO builder.
  The [image tests](../Linux/Fixtures/ImageMountErrors.HC) cover short
  files, a partial final sector and reuse of block 88 after a rejected
  mount or an unmount. They also check a mount with caching disabled.
  The VMware comparison checks each caller name in both diagnostics.
  [FileReadCallers.HC](../Linux/Fixtures/FileReadCallers.HC) checks
  missing files in the compiler, DolDoc and graphics routines, including
  the `OutMem` exception when `DC2Sprite` receives a null context.
  [ResidentFrames.HC](../Linux/Fixtures/ResidentFrames.HC) checks the
  five resident file paths in `Kernel/BlkDev/DskFile.HC`. The allocation
  hook reads the same file again and checks the returned bytes. A
  separate writer test checks concurrent plain and compressed reads.
  [BootRead.HC](../Linux/Fixtures/BootRead.HC) checks the caller names
  from `Cd` through `FileRead`, the errors from two boot image readers
  and the heap space retained by a successful DVD probe.
  [BootMakeAll.HC](../Linux/Fixtures/BootMakeAll.HC) checks both installer
  definitions on missing and valid projects. The [installer checks](HDBoot.md)
  still protect an existing disk during a failed build.
  [BootWrite.HC](../Linux/Fixtures/BootWrite.HC) follows rejected output
  names and exceptions from `Cmp` with a successful build on each of
  two RAM filesystems. `make test-ata-report` checks both the printed
  callers and the exception codes. The attached ATA disk must remain
  byte-for-byte unchanged.
  The [RAM reset tests](../Linux/Fixtures/RamDiskReset.HC)
  check a replacement buffer, a restored volume, a FAT32 reset and
  allocation of a new buffer at two drive offsets.
  [PathStorageProbe.HC](../Linux/Fixtures/PathStorageProbe.HC) checks
  the text and allocation sizes of `DskStrA.HC` paths. `FileNameAbs`
  reserves a slash even at the root and measures the leaf before formatting.
  [PathSearchProbe.HC](../Linux/Fixtures/PathSearchProbe.HC) checks RedSea
  searches on a RAM drive. `FilesFind` keeps the name on disk in `name`
  and matches the formatted `full_name`. A malformed format raises
  `StrPrint` even when the search requests only directories. The C++ scan
  releases disk locks and temporary entries before raising the exception.
  [StreamEdgeProbe.HC](../Linux/Fixtures/StreamEdgeProbe.HC) covers empty
  transfers in Terry A. Davis's `Kernel/BlkDev/DskCFile.HC`. `FBlkRead` and
  `FBlkWrite` resolve `FFB_NEXT_BLK` and compare the signed 64-bit last block
  even for a negative count. Writes still require `FF_WRITE`. `FSetClus`
  leaves a matching cluster alone, including a dirty buffer. A clean switch
  with reading disabled needs only the drive geometry. `Kernel/KUtils.asm`
  handles empty requests and cluster hits on the HolyC stack. The other
  calls enter `DskCFile.UCPP` through the usual adapter.
  [StreamBuffer.HC](../Linux/Fixtures/StreamBuffer.HC) checks 32 conditions
  on each of two RAM drives. The test changes `FF_CONTIGUOUS` and the
  byte count on open RedSea and FAT32 handles. It checks the block limit,
  the bytes visible before and after a flush, both cursors and the first
  allocation on an empty stream. It also retries a failed switch and
  a failed close after restoring write access.
  [StreamCalls.HC](../Linux/Fixtures/StreamCalls.HC) checks the live
  calls through `FSetClus`, `FClose` and the cluster and block routines.
  Both filesystems exercise a shortened drive, disabled filesystem,
  write protection and a lock the caller already owns.
  [StreamOpenErrors.HC](../Linux/Fixtures/StreamOpenErrors.HC) checks
  missing directories, preallocation, update limits, replacement on a
  full disk and failed copies and moves on RedSea and FAT32. It also
  checks the [partial chain](FAT32StreamRuns.md#running-out-of-space) in both FAT copies
  and the next allocation. The VMware timings cover replacing a file
  and opening it again with `w+` on each file system.
  `CopySingleZ` in `Kernel/BlkDev/DskCopy.HC` propagates the `Compress`
  exception from `FileRead`. When a protected write in `DskFile.HC`
  throws, the task stays in the destination directory.
  [FileErrorStateProbe.HC](../Linux/Fixtures/FileErrorStateProbe.HC)
  checks both paths on a disposable RedSea volume.
  [CopyFailureProbe.HC](../Linux/Fixtures/CopyFailureProbe.HC) checks
  the storage the task retains after each throw. Removing the directory
  during the copy leaves 67,520 bytes. A protected compressed write
  leaves 728 bytes. Both figures match the pinned DVD.
  [CopyCalls.HC](../Linux/Fixtures/CopyCalls.HC) compares eight protected
  writes per filesystem. It checks the frames from `BlkWrite` through
  the copy commands in `Adam/ABlkDev/ADskA.HC`. In three more cases it
  changes the size of a one-block file beside a 132-block file. It
  leaves a different FAT link in RAM and in the cache, then checks the
  directory update with caching enabled, disabled and after invalidation.
  The expected result is `Tree calls FFFFFFFFFFFFFFFF FFFFFFFFFFFFFFFF FFF DONE`.
  `DskCache.UCPP` supplies the block cache. Tasks own drive and device
  locks. [CacheFrames.HC](../Linux/Fixtures/CacheFrames.HC) checks
  reset callbacks and the physical slots, links and data after DVD-sized
  reads. [Workstation results](VMware.md#disk-cache-resets-and-read-ahead)
  include the measurements for a 30-block cache. The two VMware guests
  matched all 48 checks in [RawSectorState.HC](../Linux/Fixtures/RawSectorState.HC).
  Direct block writes, pending FAT edits and the read cache each
  retain their own bytes. Reloading a mounted drive uses the cache
  for the boot record, bitmap or FAT and any FSInfo sector.
  [FatDriveCalls.HC](../Linux/Fixtures/FatDriveCalls.HC) follows 56
  errors through the mounted FAT and bitmap buffers. It checks which
  block call failed and which drive and controller locks the caller kept.
  [AtaSectorState.HC](../Linux/Fixtures/AtaSectorState.HC) checks
  16 more cases on IDE. Both guests keep the selected FAT sector,
  dirty edits and cached FSInfo when a direct ATA write reaches disk.
  The [Workstation test](VMware.md#compare-direct-ide-writes) checks
  both disk copies after the guests restore the original sectors.
  `DskClus.UCPP` supplies cluster traversal, allocation,
  reads and writes, and `DirNew` publishes RedSea and FAT32 directory
  entries. RedSea retains the reference free-extent queue and uses its
  best-fit selection. The drive code handles deletion, enabling,
  disabling and initial disc changes. [IDE polling](ATA.md#ide-polling-and-task-exit)
  covers timeouts, two callers on a channel, two independent command
  ports and task death inside a wait. The [image transfer tests](../Linux/Fixtures/ImageTransfers.HC)
  track ownership through each release, including another task taking
  the controller while the reader still owns three drives.
  [ImageErrors.HC](../Linux/Fixtures/ImageErrors.HC) checks nested
  read and write failures, including the HolyC callers saved by
  `Clus2Blk`, `BlkRead` and `BlkWrite` throws.
  [MountFrames.HC](../Linux/Fixtures/MountFrames.HC) follows the HolyC
  calls from `MountFile` through `FileFind`, `FOpen`, RedSea setup and
  cache invalidation. It checks seven frees in `Unmount`. Adam owns the
  mounted stream so another task can keep reading it after the opener exits.
  Persistent hardware errors, media changes with open streams and concurrent
  operations across CPUs need further comparison. ATA discovery follows
  extended partition chains. [IDE addressing](ATA.md) covers 28-bit and
  48-bit PIO and whole-drive tests. `Fmt` can initialize mounted logical volumes.
  `DskPrt` can partition a writable ATA device and obtain one through
  interactive `Mount(TRUE)`. The reference marks `FSt_ISO9660` unsupported
  in `Kernel/KernelA.HH` and omits the general file reader from the build.
  The [Joliet reader](ISO9660.md#directory-lookup) follows the optional
  `FileSysISO.HC` routines.
  `DskCluster.HC` is present in the reference tree but not included by
  its `MakeBlkDev.HC`; the active cluster implementation is `DskClus.HC`.
  The older `ChkDsk.HC` and `PrtDsk.HC` are also outside the active
  Adam block-device include list, which uses `DskChk.HC` and `DskPrt.HC`.
  Likewise, `GrMV.HC` duplicates the `GR2MV` routine in `ScrnCast.HC`,
  which is included by the reference `MakeGr.HC`. The active counterparts
  are translated in `DskChk.UCPP`, `DskPrt.UCPP` and `ScrnCast.UCPP`.
- `Kernel/KCfg.inc` and `Kernel/KCfg.UHPP` implement host-build configuration
  with actual memory, heap, and variable initialization; boot and home drive
  selection; primary IDE discovery; disk cache sizing; and single-CPU startup. The five focused
  boot profiles in [KernelConfiguration.md](KernelConfiguration.md) cover
  default and alternate values, separate data heaps, and text-mode startup.
  `Kernel/KCfg.UCPP` and `Kernel/KCfg.asm` supply the guest module
  `Kernel/KCfg.BIN`. Its HolyC interface covers `KCfgAddDev`, `KCfgOptions`,
  `KCfgNew` and `KCfgDel`. Both VMware guests reported
  `Kernel choices FFFF DONE` for the same input, including the extra
  prompts when neighboring option bytes are set.
  The original `KCfg.HC` runs during the
  [guest build of the HolyC kernel](Boot.md#rebuilding-the-original-holyc-kernel-and-compiler)
  and configures a bootable ATAPI DVD. The native packer accepts the
  same `KCfgNew` record and the device document produced by `Mount2`.
  The `CFG5` boot record holds 26 devices. The host test fills the table
  and checks all four image names. A separate guest-built DVD uses nine
  slots. Two RAM drives keep separate files on A and B. Four images
  and three DVD letters all read the same `TOSCfg.HC`. In a paired
  VMware run, [OpticalLetters.HC](../Linux/Fixtures/OpticalLetters.HC)
  mounted four images on T before reading the disc through U and V.
  Both systems printed `Optical letters FFF DONE`.
  [KCfgLayouts.HC](../Linux/Fixtures/KCfgLayouts.HC) checks the
  compiler's layout queries and macro expansion. The native packer
  uses the calling task's definitions, classes and globals.
  [KCfgLayoutPack.HC](../Linux/Fixtures/KCfgLayoutPack.HC) compares
  ten complete kernel images to builds with the same values written
  as numbers and rejects six invalid expressions.
  On a single guest-built DVD, VMware and QEMU at 512 and 1024 MiB
  exercised `Scale2Mem` and `BIOSTotalMem` inside cache and block count
  expressions. The B drive's final block changed from `0x10000` to
  `0x20000`. The cache grew from zero to 30 sectors. A stayed at 64 MiB.
  [KCfgNumbers.HC](../Linux/Fixtures/KCfgNumbers.HC) checks eight
  calculations with floating-point operands. The guest packs a second
  DVD with compiled HolyC expressions in all three size fields.
  [KCfgNumberPack.HC](../Linux/Fixtures/KCfgNumberPack.HC) checks that
  the two builds agree byte for byte and that failed compilations
  preserve both the destination and the calling task's heap counts.
  The [guest configuration instructions](KernelConfiguration.md) cover
  the supported expressions and device types. The BIOS DVD also supports
  a [full debug drive](Boot.md#supplemental-debug-startup) at 16 MiB.
  The native kernel leaves too little conventional memory for the
  original placement formula. [ATAReportProbe.HC](../Linux/Fixtures/ATAReportProbe.HC)
  checks IDE device reports. [ATAMountSlots.HC](../Linux/Fixtures/ATAMountSlots.HC)
  and [DriveReplacement.HC](../Linux/Fixtures/DriveReplacement.HC) cover
  boot and installer preferences, drive groups, slot exhaustion and
  remounts. See [KernelConfiguration.md](KernelConfiguration.md) for the
  manual port prompt and the difference in keyboard startup.
  [KCfgMountPack.HC](../Linux/Fixtures/KCfgMountPack.HC) exercises a
  compiled mount document with a loop over A and B, a memory-dependent
  size and a DVD chosen through `blkdev.boot_drv_let`. M opens a nested
  image on that DVD. The function uses kernel imports and must fit
  beside the cache calculation. Physical PCI discovery still needs verification.
  The host build mirrors the three kernel
  source groups in `Kernel/BlkDev/MakeBlkDev.mk`,
  `Kernel/Mem/MakeMem.mk` and `Kernel/SerialDev/MakeSerialDev.mk`.
  These lists preserve the existing UnholyOS object order.
  `Adam/ABlkDev/MakeABlkDev.mk` and `Adam/AutoComplete/MakeAC.mk`
  likewise group the native counterparts of the original include files
  while retaining the kernel/compiler module split and object order.
  The pinned `Kernel/Kernel.PRJ` includes `KMain.HC`. The alternate
  `KEnd.HC` also defines `KMain` and sits outside that project.
  [KernelC.UHPP](../Kernel/KernelC.UHPP) declares the native counterparts
  of all 441 routines and 58 globals in `KernelC.HH`. The media check
  compares names and order on the DVD. The declarations alone do not
  verify the calling conventions or behavior of all 441 routines.
  The native `KernelB.UHPP` still includes subsystem helpers alongside
  the declarations for the original assembly and intrinsic operations.
- Review existing scheduler, interrupt, device, memory and exception
  routines against the reference. Single-CPU boot and selected device
  tests do not establish SMP, driver or scheduling parity.

## Remaining compiler and Adam work

- [CompilerOperands.HC](../Linux/Fixtures/CompilerOperands.HC) checks
  the code, register masks and results of 96 functions through the
  linked HolyC compiler. It covers narrow arguments, bit operations,
  field and array updates, floating-point temporaries and loops.
  [LexNumbers.HC](../Linux/Fixtures/LexNumbers.HC) checks six operator
  table cases, eight input and lookahead cases and twelve numeric
  cases against the running compiler. See the
  [expected results](Boot.md#holyc-operands-and-number-scanning).
  These checks leave the separate indexed emitter outside their scope.

[ACWordFrames.HC](../Linux/Fixtures/ACWordFrames.HC) traces allocations
from Terry A. Davis's `Adam/AutoComplete/ACInit.HC`. It checks who owns
each new word and string, which functions allocated them and how often
the scan saw each spelling. It also checks that `ACMainFileLstTraverse`
releases the file buffer, exception record and directory entries, and
that a bad archive raises `Compress` inside the scan.

The reload test reads a 16-byte dictionary, first with `ACDWordsLoad`
and then through `ACInit`. It checks the old table and current word,
the new 2,048 buckets, the uppercase strings, the two entries in
Adam's heap and the lifetime of the original file buffer. The two
loads use the same Apple and Pear records. A direct load appends
entries. Initialization replaces the table and scans a text file first.

When a heap hook is active, `Kernel/Compress.UCPP` follows the
`ExpandBuf` allocation order in `Kernel/Compress.HC`. Only the result
goes to the requested task. `ArcCtrlNew` allocates the controller and
a separate 4,096-byte stack on the caller's heap. `ArcCtrlDel` frees
the stack first. The test covers stored data and both compressed types.
The same fixture follows `FilesFind` through directory sorting, flattening
and cluster ordering in `Kernel/BlkDev/DskFind.HC` and `DskDirA.HC`.
It checks the order of three files, the sort buffers, the directory
releases and both outcomes of a single-file lookup. A cleanup handler
on the stack keeps the native search from adding a heap record.

In `Kernel/StrPrint.HC`, `Silent` suppresses output after `PrintErr` and
`PrintWarn` format the message and four caller addresses. The fixture
checks 28 heap events per diagnostic, including the names that
`StrPrintFunSeg` formats for `%p` and `%P`.

The local task checks follow `Kernel/KTask.HC` and `Kernel/Mem/HeapCtrl.HC`.
When `ACInit` turns autocomplete back on, `Spawn` allocates the task on
Adam's code heap. The heap controls belong to Adam. The FPU state, hash
table, stack and directory string belong to the child. A separate test
releases a detached child and checks the callers of `Free` for each heap
control and the task itself.

In `Spawn`, the first allocation gives the hook a pointer to the child.
At each subsequent allocation, the hook checks that `parent_task` and
`gs` already point to the parent and its CPU record. The test gives the
detached parent a private record so it can distinguish inheritance from
a read of the current CPU. The VMware guests printed
`AC word frames 1FFFF DONE`. This test covers local creation and direct
deletion. It does not dispatch work to another CPU.

[JobFrames.HC](../Linux/Fixtures/JobFrames.HC) also traces terminal
creation. A plain `User` makes seven heap calls. With a formatted
command it makes 25, including a second `Spawn` for the input filter.
The modal `PopUp` and `PopUpPrint` cases check 11 and 13 calls
respectively. Each checks the returned value and stack position.
Both VMware guests returned `Job frames FFFFFFFFFFFFFFF DONE`.

[TaskStackFrames.HC](../Linux/Fixtures/TaskStackFrames.HC) checks two
stack allocations and three requests to Seth. It pairs each allocation
with the free of the same address and follows the caller chain on all
16 callbacks. The first stack comes from `TaskStkNew`. The second comes
from `CallStkGrow`, which saves the old stack pointer 64 bytes below its
frame pointer. The three requests enter through `JobQue`, `SpawnQue`
and `Spawn`. Both single-CPU VMware guests printed `Stack jobs 7FF DONE`.
The four-CPU test sends the requests to the next CPU.

[HomeFrames.HC](../Linux/Fixtures/HomeFrames.HC) checks the user and
servant startup hooks in Terry A. Davis's `HomeSys.HC`. Both guests
returned `Home frames 33F 3FF DONE`. The test follows `DocTermNew`
and both scrollbar allocations back to the startup hook. It also
checks that only the user hook runs `Type` and `Dir`. The view angle
control keeps its identity on a second call and releases its state
before the control itself.

On one VMware CPU with 1 GiB, both systems ran the same probes from
a RAM directory containing one seven-byte file. The traces matched
3,028 heap calls in `SrvStartUp` and 4,101 in `UserStartUp` by caller,
order and the allocation associated with each free. The larger native DVD
directories account for 19 differences in `RedSeaFileFind` buffer size.
Thirteen requests grew from 1,536 to 2,048 bytes and six grew from
6,656 to 7,680.

[HeapFrames.HC](../Linux/Fixtures/HeapFrames.HC) fills each allocation
for `CAlloc(55,Fs)` and `ACAlloc(63)` in the heap hook. The allocator
in `Kernel/Mem/MAllocFree.HC` can then apply the system heap fill byte.
Both calls must clear exactly the requested bytes and leave the fill
byte in the padding. The VMware guests printed `Heap frames 7FFF DONE`.

[ACLargeScan.HC](../Linux/Fixtures/ACLargeScan.HC) checks fresh and
populated tables on a RAM drive. The two passes produce
`A6A3667174FB61B4` and `EEB10E464D4F8F5C` on TempleOS. Run
`make test-dictionary-marker` for the same comparisons on UnholyOS.

[ACWordProbe.cpp](../Linux/Fixtures/ACWordProbe.cpp) compares the native
`ACDWordPtAt` result pointer with a byte-at-a-time translation of
Terry A. Davis's `Adam/AutoComplete/ACFill.HC`. It queries all 95,293
words, lowercase variants, shortened prefixes and high-byte suffixes
on both the installation fixture and the expanded DVD word list.
The two lists differ. [DictionaryMarkerProbe.HC](../Linux/Fixtures/DictionaryMarkerProbe.HC)
checks the 1,253,930-byte DVD list and the digest of all 95,293 returned
offsets against the original DVD's `9EEC0BC44F7E3FC2`.
It also checks where `ACDWordNext` stops when the last word or its
two-byte block number is incomplete. Run `make test-ac-word` for this
check or `make test-dictionary-marker` to include the guest tests.

[ACReloadProbe.HC](../Linux/Fixtures/ACReloadProbe.HC) checks the
dictionary paths in Terry A. Davis's `Adam/AutoComplete/ACFill.HC` and
`ACInit.HC`. Without a current drive, a word absent from the hash table
returns immediately. A hit increments the use count before `FOpen`
raises `Drv`, even for definition zero. `ACDDefsPut` has already written
the title at that point. The probe also follows a numbered `DN:` link
through `Adam/DolDoc/DocEd.HC`. `ACInit` checks the device before replacing
the table, while `ACDWordsLoad` resets the count before the file read.

[ACScanErrors.HC](../Linux/Fixtures/ACScanErrors.HC) checks the cursor
bit in the writable character map, an unreadable file between two
sources and errors in both dictionary archives. The source scan stops
at the first bad file. The two dictionary errors reach the caller on
opposite sides of the table replacement. The probe clears the busy bit
after each failed reload and restores the original dictionary.

- HolyC can call all six functions in Terry A. Davis's `Adam/ADbg.HC`.
  [ADbg.asm](../Adam/ADbg.asm) adapts the HolyC stack arguments for
  [ADbg.UCPP](../Adam/ADbg.UCPP). `FunRep` and direct calls to
  `UpdateRegVarImg` use the same code to copy saved registers into a
  stack image. `ClassRep2` prints a heading for a forward declaration
  with no members. It reports `Class Not Found.` when lookup fails.
  [RegVarImgProbe.HC](../Linux/Fixtures/RegVarImgProbe.HC) checks all
  16 registers, four widths, class forwarding and the untouched bytes
  around the copies. Both guests printed `Register image 3F DONE` in
  the function report test.

- HolyC callers can build the parser stacks and circular code queues
  described in Terry A. Davis's `Kernel/KernelA.HH`. The 19 entry points in
  [PrsLib.asm](../Compiler/PrsLib.asm) call the implementations in
  [PrsLib.UCPP](../Compiler/PrsLib.UCPP). As in `Compiler/PrsLib.HC`,
  `COCPush` copies the queue heads while the links still point into the
  active compiler control. `COCPopNoFree` restores those heads and gives
  the caller the saved allocation. `COCFloatConstFind` compares all 64 bits
  of each constant, including the sign of zero and NaN payloads.
  [PrsLibProbe.HC](../Linux/Fixtures/PrsLibProbe.HC) exercises those
  operations, label diagnostics and cleanup in `test-function-records-source`.
  The prompt uses `LexStmtRetained` in [CMain.UCPP](../Compiler/CMain.UCPP).
  `PrsStmtRetained` fills the linked queue and `COCCompileLinked` consumes
  it. HolyC callers can supply their own queues through `COCCompile`.
- `Compiler/CMain.UCPP` and `Compiler/AsmLib.UCPP` use the linked 64 KiB
  output blocks from `Kernel/KernelA.HH`. HolyC can inspect `CCmpCtrl.aot`
  and `CCmpCtrl.aotc`, write values through the four `AOTStoreCode`
  routines and print source lines with `AsmLineLst`. The native compiler
  keeps a pointer to the last block for sequential writes and stores symbol
  ranges separately in `CAOTSegment`.
  [AOTBlocksProbe.HC](../Linux/Fixtures/AOTBlocksProbe.HC) checks the
  byte order and listing at the boundary. The host also reads the module
  built by the guest and verifies a forward branch spanning two blocks.
- `Compiler/AsmResolve.UCPP` exposes all four routines from
  `Compiler/AsmResolve.HC`. [AsmResolveProbe.HC](../Linux/Fixtures/AsmResolveProbe.HC)
  checks local and global symbols, goto labels, chained imports, exports,
  external calls and branch limits. The guest and the native linker share
  the circular `CAOTImportExport` queue and the displacement checks.
  `AsmResolve` truncates deferred 32-bit displacements while `AsmStoreNum`
  checks known ones. The native parser still keeps expression fixups in
  `CAsmFixup` and uses `CAOTReloc` for internal symbol references.
  `AOTGlblsResolve` clears consumed list heads and frees temporary import
  names. `AOTLocalsResolve` preserves the task table when a new compiler
  context still shares it. The source index points HolyC record names
  to their layouts in `Kernel/KernelACompiler.UHPP`.
- `Compiler/Asm.UCPP` exposes `PrsAsmImm`, `PrsAsmArg`, `AsmMakeArgMask`,
  `AsmStoreNum`, `PrsAsmDefine` and `PrsBinFile`. `Compiler/AsmLib.UCPP`
  supplies `AsmLexExpression`. The expression parser leaves the brackets
  in `12[RAX]` for the assembler and reads forward labels through their
  hash entries when the expression runs. Repeated constants can fill
  blocks directly when the caller needs neither a listing nor relocation
  records. [AsmOperandProbe.HC](../Linux/Fixtures/AsmOperandProbe.HC)
  exercises these calls, including the packed `CAsmIns` and `CAsmNum2`
  layouts, an unaligned repeat across three blocks and a late local label.
  If the expression compiler fails, `PrsAsmDefine` reports a missing
  expression to avoid retrying the same token after `LexSkipEol`.
- `PrsAsmInst` and `PrsAsmBlk` now accept the guest's instruction table
  and assembler controls. [AsmInstProbe.HC](../Linux/Fixtures/AsmInstProbe.HC)
  checks the resulting bytes, executes a generated function, and inspects
  imports, local branches, exported labels and function label records.
  [AsmContextProbe.HC](../Linux/Fixtures/AsmContextProbe.HC) runs `#exe`
  in a data directive, an immediate operand and a `DUP` expression.
  The linked assembler calls the same lexer as HolyC. In Terry A. Davis's
  `Compiler/Asm.HC::PrsBinFile`, `FileRead` runs before the lexer advances.
  A path error leaves the string token and output position in place.
  The probe also reads a compressed alternate file with a zero byte in
  the middle and checks the generated token after the semicolon.
  The native parser in `Compiler/AsmNative.UCPP` still keeps separate
  operand and relocation state. Its 64-bit addressing now follows
  `Compiler/Asm.HC::PrsAsmInst` for numeric targets in brackets, including
  the width of an immediate after the displacement. The probe covers
  selected instructions in all three modes. Other forms and combinations
  of relocations still need comparison.
- The statement parser and `COCHeaderPut` share the linked instructions
  in `CCodeCtrl`. `TraceRecordsProbe.HC` checks operand forms, pass masks,
  direct warnings and exceptions, command input and source maps.
  `ICClassTraceProbe.HC` checks the caller names and yielding tasks for
  36 invalid classes in the printer, compiler and optimizer.
- HolyC callers can use `OptPass012` to build linked trees, infer argument
  types, fold constants and rewrite branches. `OptTreeProbe.HC` compares
  288 expressions. `OptFlowProbe.HC` checks conversions, bit scans, frame
  offsets, assignments, segment loads and branches, then runs one frame
  expression through passes 1 to 6.
  [FloatOrderProbe.HC](../Linux/Fixtures/FloatOrderProbe.HC) checks the
  unordered results of Terry A. Davis's `Compiler/Templates.HC` and
  `Compiler/OptPass012.HC`. With a NaN, an ordinary comparison value
  sets both `<` and `>`. A folded condition uses that value. A branch
  comparing two F64 parameters takes `>` and `>=` in this fixture.
  `ICFCmpAndBranch` uses its own operand order and branch conditions.
  Equality compares the 64-bit encodings, including the sign of zero.
  The backend suite runs the same source through the linked JIT and AOT
  compiler and checks the indexed emitter separately.
  [FloatNegProbe.HC](../Linux/Fixtures/FloatNegProbe.HC) checks unary
  minus in the same two linked paths. In `Compiler/BackFA.HC`,
  `ICFUnaryMinus` loads a binary64 operand before `FCHS`. That load
  quiets a signaling NaN. Both constant folders use the same x87
  sequence through the private `F64NegBits` adapter in `Kernel/KMathA.asm`.
  The indexed probe also checks the emitted instructions at runtime.
- `OptPass3` accepts linked operand trees and fills the caller's
  `COptReg` array. `OptRegsProbe.HC` checks frame accesses, escaping
  addresses, register pressure, diagnostics, branch folds and goto
  references. It constructs the input trees directly.
  [FrameScoreProbe.HC](../Linux/Fixtures/FrameScoreProbe.HC) checks the
  register mask and member order for 4, 48 and 256 locals and two
  overlapping layouts. The rewrite indexes consecutive eight-byte
  arguments and locals in declaration order. At the first gap or size
  change it resumes the search from `Compiler/OptPass3.HC`. A frame
  address counts against the first member containing that byte. A load
  counts against the first member starting there. These can differ in
  a union. Passes 3, 4 and 6 look back through the instruction queue
  only when the current operation can use an earlier instruction.
- `OptIC4` and `OptPass4` fold addresses in the linked queue.
  `OptAddrProbe.HC` follows a frame load and multiply through passes
  3 to 6. It starts with a typed tree and checks the final operands
  before machine code emission.
- HolyC callers can run `OptPass5`, `OptIC6`, `OptPass6Lag` and
  `OptPass6` on linked records. `OptStackProbe.HC` supplies the parser
  stack and operand modes that earlier passes normally produce.
- `COCCompile` runs the linked passes from `OptPass012` through
  `OptPass789A`. `OptCodeProbe.HC` builds expressions and functions
  with `ICAdd`, then executes the generated code. `OptEmitProbe.HC`
  and `OptPatchProbe.HC` supply operands directly to the late passes.
  They cover selected jump encodings, conversions, inline assembly,
  debug maps and AOT records. These tests start after parsing.
- [OptimizerCallerProbe.HC](../Linux/Fixtures/OptimizerCallerProbe.HC)
  checks the printed warnings and the names saved in `Fs->except_callers`.
  Calls from HolyC use the pass entry frame. During compilation the parser
  supplies the corresponding HolyC caller for each pass. Extra values
  in [pass 5](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/OptPass5.HC#L1)
  now report `OptPass5` where the guest used to print a dot and save
  the name of the shared stack check.
- HolyC callers of `LexExpression2Bin` and the expression evaluators
  use the linked parser in `Compiler/PrsExp.UCPP`. The parser probes
  cover precedence, calls, declarations, globals and static initializers.
  `PrsClass` and `PrsFunJoin` parse class bodies and function headers.
  [ExpressionCallerProbe.HC](../Linux/Fixtures/ExpressionCallerProbe.HC)
  checks the error paths into that parser from the compiler, assembler,
  sprite editor, menus and DolDoc. The [boot checks](Boot.md) describe
  which callers and return values the guest compares.
- [EmbeddedCallers.HC](../Linux/Fixtures/EmbeddedCallers.HC) walks the
  live frames in 20 expressions and 12 `#exe` blocks. It checks argument
  slots, return addresses, saved exception callers and the values read by
  the coordinate, menu, sprite and DolDoc parsers. It also checks the
  caller names printed by `StreamPrint` and `StreamDoc` outside a stream
  block. The same probe runs in `test-doc-tree` and `run-vmware-doc`.
- [AsmFrames.HC](../Linux/Fixtures/AsmFrames.HC) checks live arguments
  and return addresses while parsing instructions, data definitions,
  project headers and unresolved references. It also checks the saved
  exception callers and the resulting project bytes.
- [DocOutputFrames.HC](../Linux/Fixtures/DocOutputFrames.HC) follows
  commands from file reads, printing, partial input and the two key
  device hooks through the live HolyC stack. It reads the original
  string during parsing, checks the restored delimiter and exercises
  cursor removal inside an expression. The heap hook checks 24 calls
  while the editor writes two text runs, inserts characters, a newline
  and a tab, and grows a data field. In Terry A. Davis's
  `Adam/DolDoc/DocChar.HC`, `EdCharIns` replaces the tag before it
  frees the previous data buffer and allocates its replacement.
  The hook checks both pointers and the caller of each operation.
  A second trace checks 23 calls during `DocPrintAtomic`. It follows
  the temporary text in `DocPutS`, both formatted strings and the
  file masks in `DocRecalc`. It checks which entry survives when
  `DocWordWrapDel` joins the two tags and which buffers `DocEntryDel`
  releases. The original calls to `Free(NULL)` also reach the hook.
  Ten more calls cover an empty entry, a null tag callback and an
  undefined name. The callback case uses `StrNew`. A missing definition
  gets a one-byte buffer from `CAlloc`.
  A 68-call trace follows the document and its entries from `DocNew`
  through a text split, attachment copies, undo cleanup and `DocDel`.
  The hook checks the current entry and attachment numbers at allocation
  time. A separate `DocRead` case checks 31 calls. It loads a sprite and
  an unused attachment, verifies the tag on the sprite and follows the
  unused buffer back to `DocBinsValidate` in `Adam/DolDoc/DocBin.HC`.
  It also checks the path to `DocTop` and the last ten releases.
  A save test checks 231 calls during link formatting, `DocSave` and
  `DocWrite`, followed by the release of the write buffer. It compares
  the 69 bytes on disk with the in-memory document and checks all 32
  values of each shift field. The line tests follow the graphics
  context through `DocGoToLine`, replace text, fill a blank line and
  restore an undo record. The expected file contains three lines
  ending in a newline.
  Native source suffixes go through `DocSourceMode` before the
  original HolyC mask in `Adam/DolDoc/DocRecalc.HC`.
  The second mask checks the caller chain through Delete, Ctrl+Y,
  timed undo capture, Alt+Backspace and Ctrl+P. The probe also grows
  a dollar command twice. It checks the buffer address, cursor and
  capacity from inside the allocation and free callbacks.
  The last mask covers `PrsDollarCmd`. It checks entry allocation after
  the two lexer calls, the compiled value of `FG,4`, the error entry for
  an unknown command and the two copies of the checkbox label.
  Run `make test-doc-tree` or `make run-vmware-doc` for both probes.
  The expected results are `Assembler frames 7FFFFFFF DONE` and
  `Doc output frames 7FFFFFFFFFFFFFFF FF FF DONE`.
- [KeyOutputFrames.HC](../Linux/Fixtures/KeyOutputFrames.HC) reads the
  stack from both key device callbacks and from a document's output
  hooks. It checks packed characters, the key description handler,
  line and tab output, and the diagnostic arguments from `StreamPrint`,
  `StreamDoc` and `StreamDir`. Each callback compares the live return
  addresses with the ones saved by a caught throw. Two heap hooks
  follow the buffer from `MAlloc` through `Print` to `Free`. The probe
  checks ten inputs, including a null string and terminators on
  both sides of two allocation boundaries. Both targets above
  expect `Key device frames FFFFFFFFFFF FFFF 3F DONE`. The second mask
  covers 16 heap callbacks during description formatting, device
  replacement and changes to a Ctrl+Alt shortcut. The probe checks
  which handler, strings and interrupt bit each callback sees.
  The third mask checks the three pointer tables, two output hooks
  and eight BIOS shortcuts that `KeyDevInit` registers. The heap
  callbacks see the caller of `KeyDevInit` in all 29 cases.
- `PrsStmt` and `LexStmt2Bin` parse complete functions and statements
  into linked records. The six [statement probes](SourceLayout.md#linked-statements-and-functions)
  exercise JIT functions, AOT storage, nested control flow, inline
  assembly, stream blocks and errors. The prompt, both Adam startup
  paths, project compilation and the private module drivers use the
  linked parser. The [indexed parser tests](SourceLayout.md#linked-statements-and-functions)
  still exercise declaration rollback and heap accounting separately.
- `Compiler/OptLib.UCPP` exports the linked optimizer routines from
  `Compiler/OptLib.HC`. `OptLibProbe.HC` and `OptBrProbe.HC` exercise
  the instruction queues, numeric conversions, comparison flags,
  branch rewrites and bit-test calls. These tests exercise individual
  optimizer calls. `test-backend` also compiles and runs whole functions.
- `Compiler/BackFA.UCPP` accepts linked records for x87 conversions,
  arithmetic, comparisons, power calls and template selection. The
  five tables from `Compiler/Templates.HC` are available to HolyC.
  `BackTplProbe.HC` and `BackFpProbe.HC` check emitted bytes, stack
  links and selected results. These tests supply operand locations.
- The nine `Compiler/BackFB.HC` entries handle linked assignments,
  increments, arithmetic, template calls and relational branches.
  `BackEquProbe.HC` and `BackBrProbe.HC` check generated instructions
  and execute selected updates and jumps. They supply labels and
  operands directly.
- `Compiler/BackB.UCPP` emits integer comparisons, branches, bit
  operations, conversions and pointer updates from linked records.
  `BackLogicProbe.HC` and `BackJumpProbe.HC` compare instruction
  bytes and run generated functions. They construct their operands
  and labels directly.
- `Compiler/BackC.UCPP` exports the sixteen linked emitters for
  assignments, branches, queue changes, integer intrinsics, switches
  and local initialization. `BackQueProbe.HC`, `BackMaskProbe.HC` and
  `BackCaseProbe.HC` check encodings and selected runtime effects.
  Switch tests inspect the emitted bytes and patch records before
  the loader applies them.
- The 11 `Compiler/BackA.HC` entries emit integer instructions for
  linked records. `BackMulProbe.HC` and `BackAddProbe.HC` compare
  instruction bytes and run sixteen emitted functions. They supply
  the operand locations directly.
- The 21 `Compiler/BackLib.HC` entries now accept the guest's linked
  instruction records. [BackLibProbe.HC](../Linux/Fixtures/BackLibProbe.HC)
  checks addressing and stack adjustments. [BackMovProbe.HC](../Linux/Fixtures/BackMovProbe.HC)
  checks instruction bytes and executes a generated function. The linked
  passes select registers and operand locations for the prompt. The
  separate indexed emitter has its own tests.
- `CmpFixUpJITAsm`, `CmpFixUpAOTAsm` and `OptLabelFwd` operate on the
  guest's assembly blocks, labels and import queues.
  [AsmFixProbe.HC](../Linux/Fixtures/AsmFixProbe.HC) checks address
  adjustments, grouped imports, exports and branch limits.
- HolyC calls to `CmpJoin`, `CmpBuf` and `ExeCmdLine` use the linked
  parser. [CmpJoinProbe.HC](../Linux/Fixtures/CmpJoinProbe.HC) and the
  buffer probes cover nested assembly, forward calls, data heap records,
  import widths, generated source and error recovery. The file compiler
  feeds the project to `CmpBuf` and writes the linked queues to a TOSB
  module. The export, grouped import and field probes produced identical
  modules on both systems. This comparison covers three small projects.
- The public execution routines in `Compiler/CMain.HC` now use the
  linked parser for text, formatted input, files and nested streams.
  `PrsExecProbe.HC` and `PrsEvalProbe.HC` exercise these calls from
  source and loaded code. The native terminal and startup loader use
  the same statement parser. Adam tracks standalone assembly and
  retained statements so it can free them if a later include fails.
- [FixHeapFrames.HC](../Linux/Fixtures/FixHeapFrames.HC) checks the
  five heap calls made by `FixSet` in `Kernel/EdLite.HC`. Only the last
  two run under `SEMA_FIX`. The test checks the file link on each heap
  and restores the previous link. Both guests returned
  `Fix heap frames 7F DONE` in VMware.
- [StmtHeapFrames.HC](../Linux/Fixtures/StmtHeapFrames.HC) checks
  `PrsFor` and `PrsSwitch` in `Compiler/PrsStmt.HC`. Both guests printed
  `Statement heap frames FF DONE` in VMware. The test follows both code
  queues for a loop and the individual allocations, jump table and
  reverse order of frees for a switch.
- [CmpHeapFrames.HC](../Linux/Fixtures/CmpHeapFrames.HC) checks which
  of the first 12 allocations remain after a failed compile and a
  successful retry. The failure throws `Compiler` directly because
  `LexExcept` enters the debugger before Adam starts serving jobs.
  The next four masks cover successful JIT and AOT assembly fixups,
  a missing import and two missing goto labels. The test moves the
  export into a fresh hash table from a heap hook. It checks all 28
  heap calls and the three messages sent to the key device. Both guests
  printed `Cmp heap frames 1FF 1FF 1F 1F 1F 1F DONE` in VMware.
- The parser, switch and assembly abort probes reject eight buffers
  each. On both guests, all 24 cases retained data and restored the
  calling compiler. With separate code and data heaps the three masks
  were `33333333`, `3333BBBB` and `133B33333`. With a shared heap they
  were `33333333`, `33333333` and `133333333`. Each low digit checks the
  diagnostic result, compiler state and two heap counters. The high
  digit in the assembly result checks the next function returned 42.
- [ExeHeapFrames.HC](../Linux/Fixtures/ExeHeapFrames.HC) compiles
  `42;` with both command entries. It tracks the title and machine code
  through allocation and release, the two final `ICAdd` calls, the first
  optimizer pass and three queue releases. It also checks that only
  `ExePutS` installs its own handler. Both guests printed
  `Command heap frames 7F 7F DONE` in VMware.
- [StreamFrames.HC](../Linux/Fixtures/StreamFrames.HC) checks 42
  executions of `#exe` in fresh tasks. An uncaught tag leaves the
  interrupted compiler on the queue, even during the first `Lex` call.
  `ExePutS` unlinks it on `Break` and `Compiler`. `ExePutS2` leaves it
  queued for both tags. The checks include the bytes still allocated
  after the exception handlers return.
  The VMware run also checks every caller printed by `AdamLog` when
  `StreamPrint` throws. [PrintFrames.HC](../Linux/Fixtures/PrintFrames.HC)
  checks all 96 combinations of twelve print entries and eight formats
  with missing arguments. Each returned address must lie past the
  start of the expected function.
- [StreamContextProbe.HC](../Linux/Fixtures/StreamContextProbe.HC) checks
  `StreamDir` in Terry A. Davis's `Compiler/CMisc.HC`. Inside a macro,
  `__DIR__` and `__FILE__` use the same active lexer file. The compiler
  calls the guest version of `DirFile` so HolyC can catch `Drv` and
  `StrPrint`. The probe also runs `#exe` inside 2D and 3D points, between
  line endpoints and after adjacent strings in `Adam/Gr/SpriteCode.HC`.
  These paths use the linked lexer and the saved compiler records from
  `Compiler/PrsStmt.HC::PrsStreamBlk`. When a document parse fails,
  the C++ adapter releases any unfinished streams on its private compiler.
- [LexPathProbe.HC](../Linux/Fixtures/LexPathProbe.HC) checks
  `Compiler/Lex.HC` and `CMain.HC`. A bad current drive raises `Drv` before
  `FileNameAbs` can report a bad format. `CmpCtrlNew`, `ExePutS`, `#include`
  and `#help_file` preserve both errors. A doubled percent can survive
  the first pass and cause `StrPrint` when `FileRead` resolves the include
  again. The native lexer releases its temporary document before throwing.
- `Compiler/AsmInit.UCPP` and `CInit.UCPP` expose `AsmPrsInsFlags`,
  `AsmHashLoad`, `CmpLoadDefines` and `CmpFillTables` to HolyC.
  [AsmInitProbe.HC](../Linux/Fixtures/AsmInitProbe.HC) builds a custom
  dictionary, catches a duplicate alias, then reloads the lists and
  tables from the compiler directory. It compares
  the rebuilt disassembler records with all 924 original 16/32-bit
  entries and all 909 original 64-bit entries in the running guest.
  The [compiler reload test](HostModules.md) also calls `CInit(FALSE)`
  from source and a loaded module. It checks that the call leaves its
  argument on the stack and sets `cmp.ic_nop.ic_class` before replacing
  the internal types. The boot loader uses `CInitBootHC` for cached startup.
- `Compiler/UAsm.UCPP` exposes `Ui`, `U` and `Un` through the loaded compiler
  module. `Ui` reads the live opcode tables. It resolves the addresses at
  RIP and RIP+6 in one pass through the symbol tables, then prints each
  pointer through the function segment cache in the order used by
  `Compiler/UAsm.HC`. [UAsmSourceProbe.HC](../Linux/Fixtures/UAsmSourceProbe.HC)
  checks a ten-byte instruction that spans two symbols, edits to the
  second entry point, cache hits in either column and sparse line tables.
  As in `Kernel/FunSeg.HC`, a HolyC function's offset starts at `exe_addr`
  even when the first line has no code. `FunSegCacheAdd` still uses the
  smaller of the first line address and the address being printed.
  Adam's native adapters retain their separate HolyC line tables. The
  kernel recognizes their register masks and entry points in the kernel
  or compiler image. [UAsmAddressProbe.HC](../Linux/Fixtures/UAsmAddressProbe.HC)
  exercises all 256 ModR/M bytes in four opcode forms and six prefix
  combinations per mode. It checks instruction length and operand text
  in 16-, 32- and 64-bit mode. Other opcodes and SIB combinations need
  separate checks.
- The linked backend emits integer and floating-point operations in the
  `Back` files. It uses the register masks initialized in
  [CInit.UCPP](../Compiler/CInit.UCPP) and the tables translated from
  `Compiler/Templates.HC`. `OptPass012.UCPP` folds constants and
  combines adjacent operations on the linked instruction list.
  `OptPass3.UCPP` assigns eligible
  frame members to RSI, RDI, R10, R11, R14 and R15. R12 and R13 can
  hold nonpointer members under register pressure. Explicit `reg`
  requests also allow floating-point locals. The backend emits their
  loads, stores and updates. `OptPass4.UCPP` folds eligible addresses,
  `OptPass5.UCPP` selects simple right operands, and `BackLib.UCPP` encodes
  their memory and arithmetic instructions. `OptPass6.UCPP` selects a single
  R9 temporary for compatible expression trees. `OptPass789A.UCPP` relaxes
  ordinary local branches during repeated layout. The instruction and
  register comparisons cover the tested combinations.
  The kernel and Adam frames save R9 before entering C++
  so a direct call can keep its temporary there. The compiler module
  advertises R9 as scratch. HolyC uses eight-byte argument slots.
  [NativeR9Probe.HC](../Linux/Fixtures/NativeR9Probe.HC) checks 26
  callees, the mask on a new declaration, the live value across
  `DCColorChg` and stack cleanup on return. The intrinsic probes check
  frame distances and register effects in JIT and AOT code.
  `SYS_POW` uses the reference
  register ABI and a named module relocation. `BackTplProbe.HC` checks
  19 templates in five modes from source and from a compiled module.
  `CompilerBuiltins.HC` checks the 60 internal functions declared in
  `Kernel/KernelB.HH` and compares the code and register masks for
  120 pairs of calls through original names and fresh `_intern` aliases.
  Execution tests cover selected bit operations, memory swaps,
  quotient and remainder updates, and port I/O. The five startup headers now compile
  together on the distribution DVD. The compiler uses the 185 entries
  from `Compiler/CInit.HC` for instruction metadata. This does not verify
  every operand combination or every path through `StartOS.HC`.
- The 16 functions from `Adam/AMath.HC` have C++ and x87 implementations.
  Desktop startup retains the original source records and binds the native
  addresses. `test-adam-math-native` checks the desktop functions and
  sine continuation against the supplemental waveform library.
  `test-adam-math` compiles and runs the original HolyC bodies in JIT
  and AOT modes.
- `Adam/AMathODE.UCPP` and `Adam/AMathODE.asm` supply all 28 solver entries.
  `test-ode-steps` checks integrator stages, force calculations, shared
  state buffers and worker reuse against the original DVD. The interactive
  `MassSpring.HC` and supplemental HD Audio graph tests exercise the
  solver through original callers.
- `Adam/AMem.UCPP` and `Adam/AMem.asm` implement all seven heap inspection
  functions. The original HolyC also runs unchanged. Both heap layouts
  describe memory blocks, used/unused allocations, block
  pools, complete heap-controller fields and the free-list arrays.
  Single- and separate-heap checks exercise its allocation accounting,
  membership traversal and lock/interrupt restoration. The paired VMware
  test checks caller addresses, live and free lists, and allocations on
  a shared heap. The stock DVD uses its default headers. See the
  [layout differences](KernelConfiguration.md#trace-heap-allocations).
- `Adam/TaskRep.UCPP` traverses live CPU and task records with
  the native allocator's counters. The original HolyC probe checks recursive
  task ordering, rendered report contents, interrupt restoration and
  child cleanup. The distribution test checks the processor headings
  with one and four vCPUs and clicks the report's Kill macro to delete a
  sleeping child.
- `Adam/DevInfo.UCPP` restores the three public device reports. The
  standard DVD includes the pinned PCI database, and the memory reports
  read the kernel's live boot and page-table records.
  [PCIReportErrors.HC](../Linux/Fixtures/PCIReportErrors.HC) tests
  a missing or corrupt database, replacement, the first of two matching
  vendors, cached names and both page-size labels. The stock VMware
  guest and the rewrite each reported two PCI buses and six devices.
  Their 620-byte reports matched.
- The adapters for the five device functions and five split sound
  functions load in `Compiler.BIN`. [SndFileErrors.HC](../Linux/Fixtures/SndFileErrors.HC)
  checks the recording queue, drive and device locks and current directory
  after the file writer raises `Drv` or `BlkDev`. The reference
  run includes Terry A. Davis's `Adam/Snd/SndMath.HC` and
  `Adam/Snd/SndFile.HC` with the [recording names](SourceLayout.md)
  used by V5.03.
- `Adam/CPURep.UCPP` reports clock frequency and samples CPU yields and
  TSC cycles. Adam enters the server loop after terminal startup so it can
  service jobs. Application processors start their own Seth tasks and
  service explicitly assigned jobs. The kernel broadcasts interrupts and
  halts other cores before reboot. `Core0StartMP` can restart secondary
  CPUs after a halt or with jobs still queued.
- As in Terry A. Davis's `Kernel/MultiProc.HC`, `Core0Init` allocates
  `dbg.mp_crash` on Adam's data heap. On a secondary processor,
  `Kernel/KInts.asm` takes the divide error address from the interrupt
  frame. Other debugger entries reach `Fault3` in `Kernel/KDbg.UCPP`.
  Both paths save the CPU, task, instruction pointer and message, send
  `I_MP_CRASH` to CPU 0 and halt the faulting processor. CPU 0 acknowledges
  the local APIC, prints the crash record and calls `Panic`.
  After the restart checks, `test-multiproc-2` divides by zero on CPU 1
  and `test-multiproc-4` calls `Panic("AP probe",42)` there. Both guests
  reported the failing Seth task and the message in CPU 0's debugger.
  These tests end at debugger entry. They do not cover concurrent faults
  or recovery after a processor halts.
- `Adam/MakeAdam.UCPP` compiles the unchanged `Adam/AExts.HC` declarations
  before the math, training, memory, task-report and ODE sources during ordinary boot.
  The boot probe verifies all 88 declarations resolve to callable entries.
  Child tasks inherit the Adam namespace. Missing and malformed source
  tests verify rollback before the desktop starts.
  In an edited `TaskRep.HC`, the command list, clipboard and `RLf_DOC`
  are still absent. After `MakeDoc`, Adam owns `ST_DOC_CMDS`, `ST_DOC_FLAGS`
  and `ST_LINK_TYPES`. Their 121 entries use 365 bytes of strings and
  1,952 heap bytes in the native build. The VMware test checks ownership
  of these lists and five other startup conditions on both systems.
  A source failure leaves the kernel's `SysGetStr2` handler in place.
  An edited `AMathODE.HC` sees the `winmgr` declaration from `AExts.HC`
  before Adam publishes the music, submenu and window manager globals.
  After graphics startup the test checks that the declaration and the
  public definition both point to the exported window manager.
  Adam then loads the original `DolDoc/DocGr.HC`. Its six functions
  keep their HolyC line tables. The VMware comparison checks the two
  private `DrawIt` records, the four public picker declarations,
  `DitherColor2`, the transform record and the dither cell spacing.

  `Adam/Gr/MakeGr.UCPP` owns the graphics startup sequence. Its first eight
  includes follow `Adam/Gr/MakeGr.HC` and supply the original
  sprite lists and packed classes, bind the five graphics declarations,
  publish the graphics state and display dimensions, and compile the
  original text-base, graphics assembly, palette, and device-context
  routines. Native device contexts and HolyC callers use the original
  standard palette array.
  `GrInitA.UCPP` loads the two sprite lists. `GrInitB.UCPP` builds the
  sprite hash and six screen contexts in Adam.
  The window manager builds the pen bitmaps, glyph, color and zoom tables.
  Both VMware guests returned `Graphics tables 3FF DONE` for all 256
  brush contexts, their pixels and padding, the circle spans, screen
  callbacks and eight zoom levels. The test DVD records whether it ran
  the native setup. [GrInitReentry.HC](../Linux/Fixtures/GrInitReentry.HC)
  returned `Graphics reentry 7F DONE` in both guests. It repeats list
  creation, installs a shorter list with an alias and tests clipped
  windows and an empty task queue. Editing either initializer on disk
  keeps its HolyC definitions active.
  `GrPaletteInit`, `GrInit3Cpp` and `GrInit4Cpp` register the rainbow,
  sprite editor and bitmap menus during startup. Both VMware guests
  returned `Sprite menus FF FF 3 DONE` for
  [GrInitMenus.HC](../Linux/Fixtures/GrInitMenus.HC). The test checks
  that the two sprite menus keep the same caller and writable strings
  when a task reloads them.
  The linked parser also loads the later graphics and sprite sources.
  The [original startup tests](Boot.md#original-adam-startup) run
  `StartOS.HC`, the original headers, `MakeAdam.HC` and Home on DVD
  and hard drive. Native adapters still share `gr` and `doldoc` with
  the HolyC code. `Kernel/KernelACompiler.UHPP` gives the 12
  compiler options the bit numbers from `Kernel/KernelA.HH`.
  `Option` and `GetOption` use the current compiler context.
  Tests cover individual effects such as private symbols, unused
  variables and register allocation. [OptionQueue.HC](../Linux/Fixtures/OptionQueue.HC)
  toggles all 12 bits and checks that nested `ExePutS` and `ExePutS2`
  calls inherit the changed options. Each child starts with a fresh
  pass trace. `CmpBuf` starts with the two default warnings. Its `#exe`
  block reads a local define through `StreamExePrint` and the resulting
  code returns 42. The checks also read the parent after each call.
  `HashTablePurge` removes superseded entries in its own table.
- `Adam/DolDoc/DocTree.UCPP` implements nested branch lookup, creation,
  replacement, append, file persistence and execution from the actual
  document entries. `DocClipBoard.UCPP` supplies inclusive range copy and
  cut and the shared clipboard used by the editor. Both native toolchains
  execute the tree fixture in JIT and AOT mode, including a caught Break
  and read-only media. [DocTreeErrors.HC](../Linux/Fixtures/DocTreeErrors.HC)
  checks 32 cases on a scratch RAM disk. These include the reward path
  used in `Apps/Psalmody/JukeBox.HC`, malformed archives, the lock on
  a failed write and the silent flag on a failed registry read.
  `make test-doc-tree` runs the source and compiled module.
  `TestBoot --doc-tree-reference` runs the source on TempleOS. The
  expected result is `Tree file errors FFFFFFFF DONE`.
  [DocExecContext.HC](../Linux/Fixtures/DocExecContext.HC) checks which
  compiler and document survive each exception before and after the last
  statement. [TaskTypes.HC](../Linux/Fixtures/TaskTypes.HC) checks the
  class records inherited by children and command evaluation without
  kernel declarations. Both run on the VMware document image too.
  `Linux/TestFileManager.hpp` checks copying a selected file into
  another directory with Shift+Insert.
  `Linux/TestGuestPrograms.hpp` checks the sprite editor's Insert Clip
  command and compares the resulting sprite bytes.
- `Adam/ARegistry.UCPP` initializes the registry before user startup and
  implements the original branch defaults, execution, counts, writes,
  and appends. [RegistryFrames.HC](../Linux/Fixtures/RegistryFrames.HC)
  checks the heap calls made by the path search, branch writers,
  document copy, compiler setup and Once queues on a private registry.
  It also checks the document allocation for a suppressed message.
  The first user terminal runs the home script through
  `XTalk`. The registry's one-time notice uses a modal servant and writes
  the selected suppression bit. `Adam/InsReg.UCPP` runs the registration
  form and replays its saved registry branch during startup. The
  distribution DVD runs Terry A. Davis's `Once.HC`. Declining installation
  leads to the tour prompt. The hard drive offers the tour after the tip
  of the day. Both the native and original startup profiles run the VM
  branch of [OSInstall.HC](../Misc/OSInstall.HC) on blank test disks.
  See the [partition checks](HDBoot.md#native-installation-wizard).
  Physical installation remains unverified.
- `Linux/TestDesktopSession.hpp` covers tour parts 1, 2 and 5.
  `Linux/TestTourPrograms.hpp` covers editing a program, adding macros,
  AutoComplete, search, masks, filters, debugging and Type. Part 12 uses
  the original `TourC.IN` to start the suite. The check requires
  BlackDiamond to have a live drawing callback in a new user task. The
  [Workstation test](OSTestSuite.md#vmware-workstation) follows all 171
  calls on a writable disk. The [original Titanium sprite](OSTestSuite.md#compile-and-run)
  can still stall a run on either system.
- The [program inventory](#applications-and-demos) accounts for the
  297 installed files under Apps and Demo. A menu launch or a suite
  entry does not verify every action in that application.

See [Development milestones](Development.md) for the completion criteria,
[Source layout](SourceLayout.md) for implementation details and known
deviations, and [Booting from DVD](Boot.md) for runtime evidence.
