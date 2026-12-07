# Rewrite audit

Compared all tracked files in [pinned TempleOS](https://github.com/cia-foundation/TempleOS/tree/c26482bb6ad3f80106d28504ec5db3c6a360732c)
with the UnholyOS tree for this revision of the audit.
The comparison uses case-sensitive paths from `git ls-tree -r --name-only`.
For `.HC` and `.HH`, an exact path or a same-directory, same-basename
`.cpp`, `.hpp`, `.asm`, or `.mk` counts as a correspondence. Other files
require the exact tracked path. See [Booting from DVD](Boot.md) for
build and runtime evidence.

| Reference area | Reference files | Corresponding paths | Missing paths |
| --- | ---: | ---: | ---: |
| Root files | 10 | 9 | 1 |
| `0000Boot` | 1 | 0 | 1 |
| `Kernel` | 78 | 72 | 6 |
| `Compiler` | 37 | 34 | 3 |
| `Adam` outside DolDoc | 108 | 94 | 14 |
| `Adam/DolDoc` | 28 | 27 | 1 |
| `Apps` | 73 | 36 | 37 |
| `Demo` | 224 | 84 | 140 |
| `Doc` | 97 | 96 | 1 |
| `Misc` | 18 | 15 | 3 |
| `Downloads` | 5 | 0 | 5 |
| `Linux` | 7 | 0 | 7 |
| **Total** | **686** | **467** | **219** |

The missing paths include 188 HolyC source or declaration files and 31 other files. Each is listed below.

## DolDoc

### Runtime files

All rows refer to `Adam/DolDoc/`. `DocExt.HC` holds the reference forward
declarations. UnholyOS declares entries such as `DocGoToLineCpp` and
`DocFormBwdCpp` in [DolDoc.hpp](../Adam/DolDoc/DolDoc.hpp).

| TempleOS file | UnholyOS path |
| --- | --- |
| `DocBin.HC` | [DocBin.cpp](../Adam/DolDoc/DocBin.cpp), [DocBin.asm](../Adam/DolDoc/DocBin.asm) |
| `DocChar.HC` | [DocChar.cpp](../Adam/DolDoc/DocChar.cpp) |
| `DocClipBoard.HC` | [DocClipBoard.cpp](../Adam/DolDoc/DocClipBoard.cpp) |
| `DocCodeTools.HC` | [DocCodeTools.cpp](../Adam/DolDoc/DocCodeTools.cpp), [DocCodeTools.asm](../Adam/DolDoc/DocCodeTools.asm) |
| `DocDblBuf.HC` | [DocDblBuf.cpp](../Adam/DolDoc/DocDblBuf.cpp), [DocDblBuf.asm](../Adam/DolDoc/DocDblBuf.asm) |
| `DocEd.HC` | [DocEd.cpp](../Adam/DolDoc/DocEd.cpp), [DocEd.asm](../Adam/DolDoc/DocEd.asm) |
| `DocExt.HC` | Missing |
| `DocFile.HC` | [DocFile.cpp](../Adam/DolDoc/DocFile.cpp), [DocFile.asm](../Adam/DolDoc/DocFile.asm) |
| `DocFind.HC` | [DocFind.cpp](../Adam/DolDoc/DocFind.cpp) |
| `DocForm.HC` | [DocForm.cpp](../Adam/DolDoc/DocForm.cpp) |
| `DocGet.HC` | [DocGet.cpp](../Adam/DolDoc/DocGet.cpp), [DocGet.asm](../Adam/DolDoc/DocGet.asm) |
| `DocGr.HC` | [DocGr.cpp](../Adam/DolDoc/DocGr.cpp), [DocGr.hpp](../Adam/DolDoc/DocGr.hpp) |
| `DocHighlight.HC` | [DocHighlight.cpp](../Adam/DolDoc/DocHighlight.cpp) |
| `DocInit.HC` | [DocInit.cpp](../Adam/DolDoc/DocInit.cpp) |
| `DocLink.HC` | [DocLink.cpp](../Adam/DolDoc/DocLink.cpp), [DocLink.asm](../Adam/DolDoc/DocLink.asm) |
| `DocMacro.HC` | [DocMacro.cpp](../Adam/DolDoc/DocMacro.cpp) |
| `DocNew.HC` | [DocNew.cpp](../Adam/DolDoc/DocNew.cpp), [DocNew.asm](../Adam/DolDoc/DocNew.asm) |
| `DocPlain.HC` | [DocPlain.cpp](../Adam/DolDoc/DocPlain.cpp) |
| `DocPopUp.HC` | [DocPopUp.cpp](../Adam/DolDoc/DocPopUp.cpp), [DocPopUp.asm](../Adam/DolDoc/DocPopUp.asm) |
| `DocPutKey.HC` | [DocPutKey.cpp](../Adam/DolDoc/DocPutKey.cpp), [DocPutKey.hpp](../Adam/DolDoc/DocPutKey.hpp) |
| `DocPutS.HC` | [DocPutS.cpp](../Adam/DolDoc/DocPutS.cpp), [DocPutS.asm](../Adam/DolDoc/DocPutS.asm) |
| `DocRecalc.HC` | [DocRecalc.cpp](../Adam/DolDoc/DocRecalc.cpp), [DocRecalc.asm](../Adam/DolDoc/DocRecalc.asm) |
| `DocRecalcLib.HC` | [DocRecalcLib.cpp](../Adam/DolDoc/DocRecalcLib.cpp), [DocRecalcLib.asm](../Adam/DolDoc/DocRecalcLib.asm) |
| `DocRun.HC` | [DocRun.cpp](../Adam/DolDoc/DocRun.cpp) |
| `DocTerm.HC` | [DocTerm.cpp](../Adam/DolDoc/DocTerm.cpp), [DocTerm.asm](../Adam/DolDoc/DocTerm.asm) |
| `DocTree.HC` | [DocTree.cpp](../Adam/DolDoc/DocTree.cpp) |
| `DocWidgetWiz.HC` | [DocWidgetWiz.cpp](../Adam/DolDoc/DocWidgetWiz.cpp), [DocWidgetWiz.hpp](../Adam/DolDoc/DocWidgetWiz.hpp), [DocWidgetWiz.asm](../Adam/DolDoc/DocWidgetWiz.asm) |
| `MakeDoc.HC` | [MakeDoc.cpp](../Adam/DolDoc/MakeDoc.cpp), [MakeDocHelp.cpp](../Adam/DolDoc/MakeDocHelp.cpp) |

### Documents and menus

All 113 reference `.DD` files have the original tracked path.
Of these, 111 have identical Git blobs. [Doc/Boot.DD](../Doc/Boot.DD)
and [PersonalMenu.DD](../PersonalMenu.DD) differ. Terry A. Davis's
[Doc/EdPullDown.DD](../Doc/EdPullDown.DD) is one of the identical files.
The distribution includes the restored documents.
`Adam/DolDoc/MakeDocHelp.cpp` registers `Doc/DolDoc.DD` as the DolDoc
help index heading in Adam's namespace, following `MakeDoc.HC`.
`make test-doldoc-help` opens that index and follows its link to the
original overview in QEMU.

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

## Missing reference paths

The list includes original build inputs, generated artifacts and host
utilities. The native build generates `0000Boot/0000Kernel.BIN.C`,
`Compiler/Compiler.BIN`, and the kernel and compiler maps under `build/`.
The [original-project build](Boot.md#rebuilding-the-original-holyc-kernel-and-compiler)
takes `Compiler/Compiler.PRJ` and `Kernel/Kernel.PRJ` from the pinned
reference checkout.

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
<summary>Kernel (6)</summary>

```text
Kernel/BlkDev/DskCluster.HC
Kernel/BlkDev/FileSysISO.HC
Kernel/KEnd.HC
Kernel/Kernel.MAP
Kernel/Kernel.PRJ
Kernel/KernelC.HH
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
<summary>Adam (15)</summary>

```text
Adam/ABlkDev/ChkDsk.HC
Adam/ABlkDev/MakeABlkDev.HC
Adam/ABlkDev/PrtDsk.HC
Adam/AutoComplete/MakeAC.HC
Adam/Ctrls/MakeCtrls.HC
Adam/DolDoc/DocExt.HC
Adam/God/MakeGod.HC
Adam/Gr/GrMV.HC
Adam/Gr/MakeGr.HC
Adam/Opt/Boot/DskISO9660.HC
Adam/Opt/Boot/MakeBoot.HC
Adam/Opt/Utils/MakeUtils.HC
Adam/Opt/Utils/TOS.HC
Adam/Snd/SndEffects.HC
Adam/Snd/SndMusic.HC
```

</details>

<details>
<summary>Apps (37)</summary>

```text
Apps/KeepAway/KeepAway.HC
Apps/KeepAway/Load.HC
Apps/KeepAway/Run.HC
Apps/Span/Install.HC
Apps/Span/Load.HC
Apps/Span/Run.HC
Apps/Span/Span.HH
Apps/Span/SpanBridge.HC
Apps/Span/SpanDerive.HC
Apps/Span/SpanMain.HC
Apps/Span/SpanNew.HC
Apps/Strut/Load.HC
Apps/Strut/Run.HC
Apps/Strut/Strut.HC
Apps/Titanium/Load.HC
Apps/Titanium/Run.HC
Apps/Titanium/Titanium.HC
Apps/ToTheFront/AIs/Human.HC
Apps/ToTheFront/AIs/SimpleAI.HC
Apps/ToTheFront/Install.HC
Apps/ToTheFront/Load.HC
Apps/ToTheFront/Run.HC
Apps/ToTheFront/TTFDraw.HC
Apps/ToTheFront/TTFFire.HC
Apps/ToTheFront/TTFGlbls.HC
Apps/ToTheFront/TTFInit.HC
Apps/ToTheFront/TTFLib.HC
Apps/ToTheFront/TTFMove.HC
Apps/ToTheFront/TTFVis.HC
Apps/ToTheFront/ToTheFront.HC
Apps/Vocabulary/Load.HC
Apps/Vocabulary/Run.HC
Apps/Vocabulary/VocabQuiz.HC
Apps/X-Caliber/Load.HC
Apps/X-Caliber/Run.HC
Apps/X-Caliber/X-Caliber.HC
Apps/X-Caliber/XCCtrls.HC
```

</details>

<details>
<summary>Demo (140)</summary>

```text
Demo/AcctExample/HomeKeyPlugIns.HC
Demo/AcctExample/HomeLocalize.HC
Demo/AcctExample/HomeSys.HC
Demo/AcctExample/HomeWrappers.HC
Demo/AcctExample/LightTable.HC
Demo/AcctExample/MakeHome.HC
Demo/AcctExample/Once.HC
Demo/AcctExample/Registry.HC
Demo/AcctExample/TOS/MakeTOS.HC
Demo/AcctExample/TOS/TOSBlog.HC
Demo/AcctExample/TOS/TOSCfg.HC
Demo/AcctExample/TOS/TOSDistro.HC
Demo/AcctExample/TOS/TOSExt.HC
Demo/AcctExample/TOS/TOSHolySpirit.HC
Demo/AcctExample/TOS/TOSIns.HC
Demo/AcctExample/TOS/TOSMisc.HC
Demo/AcctExample/TOS/TOSNIST.HC
Demo/AcctExample/TOS/TOSTheme.HC
Demo/AcctExample/TOS/TOSToHtml.HC
Demo/Asm/AsmAndC1.HC
Demo/Asm/AsmAndC2.HC
Demo/Asm/AsmAndC3.HC
Demo/Asm/AsmHelloWorld.HC
Demo/Asm/BuzzFizz.HC
Demo/Asm/DivByHand.HC
Demo/Asm/MulByHand.HC
Demo/Asm/PutDec.HC
Demo/Carry.HC
Demo/DateTime.HC
Demo/DbgDemo.HC
Demo/Define.HC
Demo/DolDoc/Data.HC
Demo/DolDoc/DefineStr.HC
Demo/DolDoc/FileRead.HC
Demo/DolDoc/MenuSprite.HC
Demo/DolDoc/NumBible.HC
Demo/DolDoc/TextDemo.HC
Demo/DolDoc/TreeDemo.HC
Demo/DolDoc/UnusedDefine.HC
Demo/Dsk/DskRaw.HC
Demo/Dsk/FPrintF.HC
Demo/Exceptions.HC
Demo/Games/BattleLines.HC
Demo/Games/BigGuns.HC
Demo/Games/BlackDiamond.HC
Demo/Games/BomberGolf.HC
Demo/Games/CastleFrankenstein.HC
Demo/Games/CircleTrace.HC
Demo/Games/Collision.HC
Demo/Games/DunGen.HC
Demo/Games/ElephantWalk.HC
Demo/Games/FlapBat.HC
Demo/Games/FlatTops.HC
Demo/Games/Halogen.HC
Demo/Games/RawHide.HC
Demo/Games/Rocket.HC
Demo/Games/RocketScience.HC
Demo/Games/Squirt.HC
Demo/Games/Stadium/Stadium.HC
Demo/Games/Stadium/StadiumBG.GR
Demo/Games/Stadium/StadiumGen.HC
Demo/Games/Talons.HC
Demo/Games/TheDead.HC
Demo/Games/TreeCheckers.HC
Demo/Games/Varoom.HC
Demo/Games/Wenceslas.HC
Demo/Games/Whap.HC
Demo/Games/Zing.HC
Demo/Games/ZoneOut.HC
Demo/GlblVars.HC
Demo/Graphics/Balloon.HC
Demo/Graphics/Collision.HC
Demo/Graphics/EdSprite.HC
Demo/Graphics/Elephant.HC
Demo/Graphics/Hanoi.HC
Demo/Graphics/Lattice.HC
Demo/Graphics/Life.HC
Demo/Graphics/MathAudioDemo.HC
Demo/Graphics/MouseDemo.HC
Demo/Graphics/PredatorPrey.HC
Demo/Graphics/SunMoon.HC
Demo/InFile/InDir.IN
Demo/InFile/InEd.IN
Demo/InFile/InPopUp.HC
Demo/InFile/InPopUpWait.IN
Demo/InFile/InProfile.IN
Demo/InFile/InSetIP.HC
Demo/KeyBitMap.HC
Demo/Lectures/AndNotMod.HC
Demo/Lectures/FixedPoint.HC
Demo/Lectures/FixedPointAdvanced.HC
Demo/Lectures/InterruptDemo.HC
Demo/Lectures/MiniCompiler.HC
Demo/Lectures/NegDisp.HC
Demo/Lectures/Optimization.HC
Demo/Lectures/PCIInterrupts.HC
Demo/MagicPairs.HC
Demo/MemDemo.HC
Demo/MsgLoop.HC
Demo/MultiCore/LoadTest.HC
Demo/MultiCore/MPAdd.HC
Demo/MultiCore/MPPrint.HC
Demo/MultiCore/MPRadix.HC
Demo/MultiCore/Palindrome.HC
Demo/MultiCore/Primes.HC
Demo/NullCase.HC
Demo/ParenWarn.HC
Demo/PhoneNumWords.HC
Demo/Print.HC
Demo/RandDemo.HC
Demo/ScrnCodes.HC
Demo/Snd/ASCIIOrgan.HC
Demo/Snd/MorseCode.HC
Demo/Snd/WaterFowl.HC
Demo/SortFileDemo/F64FileGen.HC
Demo/SortFileDemo/F64FileSort.HC
Demo/Spy.HC
Demo/SubIntAccess.HC
Demo/SubSwitch.HC
Demo/SuggestSpelling.HC
Demo/Templates/Game1.HC
Demo/Templates/InEdUtil.IN
Demo/Templates/Lex1.HC
Demo/Templates/MultiCore1.HC
Demo/Templates/Registry1.HC
Demo/Templates/Util1.HC
Demo/Templates/Util2.HC
Demo/TimeIns.HC
Demo/ToHtmlToTXTDemo/HtmlGen.HC
Demo/ToHtmlToTXTDemo/TXTGen.HC
Demo/ToHtmlToTXTDemo/ToHtml.HC
Demo/WebLogDemo/WebLogRep.HC
Demo/WebLogDemo/WebLogScramble.HC
Demo/WebLogDemo/access_150211.LOG
Demo/WebLogDemo/access_150212.LOG
Demo/WebLogDemo/access_150213.LOG
Demo/WebLogDemo/access_170605.log
Demo/WebLogDemo/access_170606.log
Demo/WebLogDemo/access_170622.log
Demo/WordSearch.HC
```

</details>

<details>
<summary>Doc (1)</summary>

```text
Doc/Comm.HC
```

</details>

<details>
<summary>Misc (3)</summary>

```text
Misc/DoDistro.HC
Misc/OSInstall.HC
Misc/OSTestSuite.HC
```

</details>

<details>
<summary>Downloads (5)</summary>

```text
Downloads/Linux/TOSZ
Downloads/Linux/TOSZ.CPP
Downloads/Linux/gw
Downloads/Linux/make_tosz
Downloads/ReadMe.TXT
```

</details>

<details>
<summary>Linux (7)</summary>

```text
Linux/GodPassage
Linux/GodWords
Linux/GodWords100
Linux/TOSZ
Linux/TOSZ.CPP
Linux/gw
Linux/make_tosz
```

</details>

## Remaining kernel work

- `Kernel/BlkDev/FileSysISO.HC` is present in the reference tree, but is
  not included by `MakeBlkDev.HC`; `KernelA.HH` marks `FSt_ISO9660`
  unsupported. Preserve that active-build distinction rather than
  enabling a general ISO9660 filesystem. Fixed-size contiguous read-only
  and writable RedSea file-backed devices are implemented, including
  contiguous FAT32 files, nested images, optical backing pins, and
  the mounted-image guest ISO builder.
  `DskCache.cpp` now supplies the block cache and drive and device
  locking use task ownership. `DskClus.cpp` supplies cluster traversal, allocation,
  reads and writes, and `DirNew` publishes RedSea and FAT32 directory
  entries. RedSea retains the reference free-extent queue and uses its
  best-fit selection. Drive and device deletion, enabling/disabling, and initial
  disk-change handling are implemented; complete chain ownership,
  recovery after persistent hardware I/O errors, general open-stream lifetime,
  persistent FSInfo ownership, removable-media
  behavior and multi-CPU locking still need work. ATA discovery follows
  extended partition chains, and `Fmt` can initialize mounted logical volumes.
  `DskPrt` can partition a writable ATA device and can obtain a device
  through interactive `Mount(TRUE)`. Guest build configuration and
  general ISO9660 filesystem support remain open.
  `DskCluster.HC` is present in the reference tree but not included by
  its `MakeBlkDev.HC`; the active cluster implementation is `DskClus.HC`.
- `Kernel/KCfg.inc` and `Kernel/KCfg.hpp` implement host-build configuration
  with actual memory, heap, and variable initialization; boot and home drive
  selection; primary IDE discovery; disk cache sizing; and single-CPU startup. The five focused
  boot profiles in [KernelConfiguration.md](KernelConfiguration.md) cover
  default and alternate values, separate data heaps, and text-mode startup.
  The original `KCfg.HC` runs during the
  [guest build of the HolyC kernel](Boot.md#rebuilding-the-original-holyc-kernel-and-compiler)
  and configures a bootable ATAPI DVD. An equivalent interactive build
  configuration for the C++20 kernel and complete drive discovery remain
  outstanding. The host build mirrors the three kernel
  source groups in `Kernel/BlkDev/MakeBlkDev.mk`,
  `Kernel/Mem/MakeMem.mk` and `Kernel/SerialDev/MakeSerialDev.mk`.
  These lists preserve the existing UnholyOS object order.
  The pinned `Kernel/Kernel.PRJ` includes `KMain.HC`. The alternate
  `KEnd.HC` also defines `KMain` and sits outside that project.
  `Kernel/KernelC.HH` still needs its declaration responsibilities
  integrated.
- Review existing scheduler, interrupt, device, memory and exception
  routines against the reference. Single-CPU boot and selected device
  tests do not establish SMP, driver or scheduling parity.

## Remaining compiler and Adam work

- `UAsm.cpp` supplies the last missing corresponding compiler path,
  building immutable opcode-table views at compiler initialization and
  exposing `Ui`, `U` and `Un` through the loaded compiler module. It
  decodes selected integer, control-transfer and x87 forms; complete
  instruction coverage, matching selection and formatting in every
  operand/address-size mode, source links and debugger integration
  still need work. The split backend now has
  corresponding integer and floating instruction-selection files, a
  shared emitter, register-ABI symbol resolution and NASM templates.
  Continue translating the
  intermediate-code, optimization and code-generation pipeline as
  connected work, preserving the reference's representation and ABI.
  `OptPass012.cpp` implements typed simplification and immediate lowering
  in the current indexed expression IR. `OptPass3.cpp` assigns eligible
  frame members to four preserved registers and the backend emits their
  loads, stores and updates. `OptPass4.cpp` folds eligible addresses,
  `OptPass5.cpp` selects simple right operands, and `BackLib.cpp` encodes
  their memory and arithmetic instructions. `OptPass6.cpp` selects a single
  R9 temporary for compatible expression trees; `OptPass789A.cpp` relaxes
  ordinary local branches during repeated layout. Full operand-location
  analysis, register selection, stack layout, remaining backend optimizations
  and reference code-generation parity remain outstanding. R9 is spilled
  and restored around ordinary direct and indirect calls. The new intrinsic
  probes verify selected integer and x87 instructions, their typed metadata,
  exact constant folds and JIT/AOT execution; `SYS_POW` uses the reference
  register ABI and a named module relocation. Template variants, general
  clobber analysis and other intrinsic families remain incomplete. Locked
  and unlocked bit operations, memory swaps, unsigned quotient/remainder
  updates, and port I/O now have native instruction lowering. Source-level
  `_intern` declarations work for the supported opcode and arity set in
  JIT and AOT. Remaining intrinsic opcodes and complete operand-location
  selection are still needed for the original headers and startup.
- Original `Adam/AMath.HC` is included without source changes and runs
  in both native JIT and AOT probes. Kernel floating math entries and
  `Complex` metadata supply its dependencies. This is not yet execution
  of the complete original Adam startup sequence.
- Original `Adam/AMem.HC` also runs unchanged. The non-debug heap
  metadata now includes memory blocks, used/unused allocations, block
  pools, complete heap-controller fields and the free-list arrays.
  Single- and separate-heap checks exercise its allocation accounting,
  membership traversal and lock/interrupt restoration.
- Original `Adam/TaskRep.HC` traverses live CPU and task records with
  the native allocator's counters. The shared probe checks recursive
  task ordering, rendered report contents, interrupt restoration and
  child cleanup. The distribution test checks the processor headings
  with one and four vCPUs and clicks the report's Kill macro to delete a
  sleeping child.
- `Adam/DevInfo.cpp` restores the three public device reports. The
  standard DVD includes the pinned PCI database, and the memory reports
  read the kernel's live boot and page-table records.
- `Adam/CPURep.cpp` reports clock frequency and samples CPU yields and
  TSC cycles. Adam enters the server loop after terminal startup so it can
  service jobs. Application processors start their own Seth tasks and
  service explicitly assigned jobs. The kernel broadcasts interrupts and
  halts other cores before reboot. Restarting application processors
  within the same boot and routing cross-core faults into the debugger
  remain open.
- `Adam/MakeAdam.cpp` compiles the unchanged `Adam/AExts.HC` declarations
  before the math, training, memory, task-report and ODE sources during ordinary boot.
  The boot probe verifies all 88 declarations resolve to callable entries.
  Child tasks inherit the Adam namespace. Missing and malformed source
  tests verify rollback before the desktop starts.
  The first eight includes of `Adam/Gr/MakeGr.HC` supply the original
  sprite lists and packed classes, bind the five graphics declarations,
  publish the graphics state and display dimensions, and compile the
  original text-base, graphics assembly, palette, and device-context
  routines. Native device contexts and HolyC callers use the original
  standard palette array.
  Later graphics files still run through the partial native providers.
  The original `StartOS.HC`, `MakeAdam.HC`, header declarations and remaining
  startup dependencies still need native execution. `Option` and `GetOption`
  now operate on the current compiler context, including the no-register
  optimization gate, and `HashTablePurge` removes superseded entries in
  its own table. Complete option effects and source header support remain
  outstanding.
- `Adam/DolDoc/DocTree.cpp` implements nested branch lookup, creation,
  replacement, append, file persistence and execution from the actual
  document entries. `DocClipBoard.cpp` supplies inclusive range copy and
  cut and the shared clipboard used by the editor. Both native toolchains
  execute the tree fixture in JIT and AOT mode, including a caught Break
  and read-only media. Clipboard integration in the file manager and
  sprite editor remains outstanding.
- `Adam/ARegistry.cpp` initializes the registry before user startup and
  implements the original branch defaults, execution, counts, writes,
  and appends. The Once queue uses the original branch and run-level
  transitions. The first user terminal runs the home script through
  `XTalk`. The registry's one-time notice uses a modal servant and writes
  the selected suppression bit. `Adam/InsReg.cpp` runs the registration
  form and replays its saved registry branch during startup. The stock
  startup test DVD runs the install prompt and opens the original tour
  menu. The installer wizard and individual tour parts remain pending.
  Complete the window manager, DolDoc, editor, graphics, audio, terminal
  and system tools in their respective reference subsystems.
- Include the remaining applications, demos, documentation and assets,
  retaining the original HolyC sources when they can run unchanged.
  Use original programs as integration tests rather than replacing
  them with smaller demonstrations.

See [Development milestones](Development.md) for the completion criteria,
[Source layout](SourceLayout.md) for implementation details and known
deviations, and [Booting from DVD](Boot.md) for runtime evidence.
