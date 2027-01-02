BUILD := build
CXX := g++
NASM := nasm
LD := ld
ADDR2LINE := addr2line
HOSTCXX := g++
QEMU := qemu-system-x86_64
QEMU_AUDIODEV ?= sdl,id=spk
HOSTCXXFLAGS := -std=c++20 -O2 -Wall -Wextra -Werror
KERNEL_A_HEADERS := Kernel/KernelA.UHPP Kernel/KernelChar.inc Kernel/KernelAMultiProc.UHPP Kernel/KernelAGraphics.UHPP Kernel/KernelAPoints.UHPP \
	Kernel/KernelADolDoc.UHPP Kernel/KernelACompiler.UHPP
KERNEL_SOURCE_LISTS := Kernel/BlkDev/MakeBlkDev.mk Kernel/Mem/MakeMem.mk Kernel/SerialDev/MakeSerialDev.mk Adam/Opt/Boot/MakeBoot.mk
ADAM_SOURCE_LISTS := Adam/AutoComplete/MakeAC.mk Adam/ABlkDev/MakeABlkDev.mk Adam/Opt/Utils/MakeUtils.mk
include $(KERNEL_SOURCE_LISTS) $(ADAM_SOURCE_LISTS)

CXXFLAGS := -x c++ -std=c++20 -Os -Wall -Wextra -Werror -ffreestanding -fno-pie \
	-fno-exceptions -fno-rtti -fno-stack-protector -fno-asynchronous-unwind-tables \
	-mno-red-zone -mgeneral-regs-only -MMD -MP $(HEAP_DEBUG_FLAGS)
ifeq ($(BIOS_AHCI),1)
CXXFLAGS += -DUNHOLYOS_BIOS_AHCI
AHCI_ASM := -DUNHOLYOS_BIOS_AHCI
endif
# With DWARF 5, addr2line 2.42 can pair a header's line with the including file.
GUEST_DEBUG := -gdwarf-4 -g1
KERNEL_CXXFLAGS = $(CXXFLAGS:-Os=-Oz)
ifneq ($(findstring clang,$(CXX)),)
# Save low memory except in FunSeg, where Clang extracts a three-instruction
# lookup into a call for every record in the hash table.
KERNEL_CXXFLAGS += $(if $(filter-out Kernel/FunSeg.UCPP,$<),-mllvm -enable-machine-outliner=always -mllvm -enable-gvn-hoist)
# Hoist common expressions and share branch endings below the DVD loader.
# Keep jump tables for large switches such as the sprite dispatcher.
KERNEL_CXXFLAGS += -mllvm -min-jump-table-entries=16 -mllvm -tail-merge-size=1
endif

ASM_SRC := Kernel/KStart16.asm Kernel/KStart32.asm Kernel/KStart64.asm Kernel/KUtils.asm Kernel/KeyDev.asm \
	Kernel/KDefine.asm Kernel/EdLite.asm Kernel/KMain.asm \
	Kernel/FunSeg.asm Kernel/QSort.asm Kernel/StrPrint.asm \
	Kernel/KHashA.asm Kernel/KMathA.asm Kernel/KMathB.asm Kernel/StrA.asm Kernel/Compress.asm Kernel/KInts.asm Kernel/KMisc.asm Kernel/KDbg.asm Kernel/KExcept.asm Kernel/KLoad.asm Kernel/KExts.asm Kernel/Sched.asm Kernel/KTask.asm Kernel/MultiProc.asm Kernel/Job.asm Kernel/PCIBIOS.asm \
	$(KERNEL_MEM_ASM) $(KERNEL_BLKDEV_ASM) $(KERNEL_SERIAL_ASM) Adam/Menu.asm Adam/Win.asm \
	Adam/ASnd.asm Adam/Snd/SndMusic.asm Adam/Snd/SndEffects.asm Adam/Gr/GrAsm.asm Adam/Gr/GrDC.asm Adam/Gr/GrPrimatives.asm Adam/Gr/GrComposites.asm Adam/Gr/GrTextBase.asm Adam/Gr/GrScrn.asm Adam/Gr/SpriteNew.asm Adam/Gr/GrSpritePlot.asm \
	Adam/Gr/GrMath.asm Adam/Gr/GrBitMap.asm Adam/DolDoc/DocTerm.asm Adam/DolDoc/DocEd.asm Adam/DolDoc/DocForm.asm Adam/DolDoc/DocPlain.asm Adam/DolDoc/DocPopUp.asm Adam/DolDoc/DocDblBuf.asm
CXX_SRC := Kernel/KMain.UCPP Kernel/KGlbls.UCPP Kernel/KInts.UCPP Kernel/KMisc.UCPP Kernel/KDbg.UCPP Kernel/MultiProc.UCPP Kernel/Display.UCPP Kernel/FontStd.UCPP Kernel/FontCyrillic.UCPP Kernel/SerialDev/Serial.UCPP \
	Kernel/KTask.UCPP Kernel/Sched.UCPP Kernel/KHashA.UCPP Kernel/KHashB.UCPP Kernel/KLoad.UCPP Kernel/KLoadExports.UCPP Kernel/KMathB.UCPP Kernel/StrA.UCPP \
	Kernel/KDataTypes.UCPP Kernel/KDate.UCPP Kernel/KExcept.UCPP Kernel/KExts.UCPP Kernel/QSort.UCPP \
	Kernel/StrPrint.UCPP Kernel/FunSeg.UCPP Kernel/KDefine.UCPP Kernel/KeyDev.UCPP Kernel/StrB.UCPP Kernel/StrScan.UCPP \
	Kernel/EdLite.UCPP Kernel/Job.UCPP $(KERNEL_SERIAL_SRC) \
	Kernel/PCIBIOS.UCPP $(KERNEL_MEM_SRC) $(KERNEL_BLKDEV_SRC) Kernel/Compress.UCPP \
	Adam/AMouse.UCPP Adam/ARegistry.UCPP Adam/InsReg.UCPP Adam/ASnd.UCPP Adam/Snd/SndMusic.UCPP Adam/Snd/SndEffects.UCPP Adam/God/GodExt.UCPP $(ADAM_AC_SRC) Adam/Ctrls/CtrlsA.UCPP Adam/Menu.UCPP Adam/Win.UCPP Adam/WinMgr.UCPP Adam/WallPaper.UCPP Adam/Gr/GrGlbls.UCPP Adam/Gr/GrPalette.UCPP Adam/Gr/GrDC.UCPP Adam/Gr/GrInitB.UCPP Adam/Gr/GrMath.UCPP \
	Adam/Gr/GrBitMap.UCPP Adam/Gr/GrPrimatives.UCPP Adam/Gr/GrComposites.UCPP Adam/Gr/GrScrn.UCPP Adam/Gr/GrEnd.UCPP Adam/Gr/GrTextBase.UCPP \
	Adam/Gr/SpriteNew.UCPP Adam/Gr/GrSpritePlot.UCPP \
	Adam/DolDoc/DocNew.UCPP Adam/DolDoc/DocDblBuf.UCPP Adam/DolDoc/DocRecalcLib.UCPP \
	Adam/DolDoc/DocPlain.UCPP Adam/DolDoc/DocBin.UCPP Adam/DolDoc/DocPutS.UCPP Adam/DolDoc/DocFile.UCPP Adam/DolDoc/DocClipBoard.UCPP Adam/DolDoc/DocTree.UCPP \
	Adam/DolDoc/MakeDoc.UCPP \
	Adam/DolDoc/DocGet.UCPP Adam/DolDoc/DocForm.UCPP Adam/DolDoc/DocEd.UCPP Adam/DolDoc/DocPopUp.UCPP Adam/DolDoc/DocTerm.UCPP \
	$(KERNEL_BOOT_SRC) StartOS.UCPP
CXX_SRC += Compiler/CHashSize.UCPP
GUEST_TEST_SRC := Linux/BootProbe.cpp Linux/BootModuleProbe.cpp Linux/BootKernelCfgProbe.cpp Linux/BootSoundProbe.cpp
GUEST_TEST_ASM_SRC := Linux/BootProbe.asm
COMPILER_ASM_SRC := Compiler/CExcept.asm Compiler/CMain.asm Compiler/CMisc.asm Compiler/LexLib.asm Compiler/Templates.asm $(COMPILER_BLKDEV_ASM) $(COMPILER_AC_ASM) Adam/Ctrls/CtrlsA.asm Adam/DolDoc/DocCodeTools.asm Adam/DolDoc/DocGet.asm Adam/DolDoc/DocNew.asm Adam/DolDoc/DocPopUpGet.asm Adam/DolDoc/DocRecalc.asm Adam/DolDoc/DocRecalcLib.asm Adam/DolDoc/DocWidgetWiz.asm Adam/Gr/SpriteBitMap.asm Adam/Gr/SpriteCode.asm Adam/Gr/SpriteEd.asm Adam/Gr/SpriteMain.asm Adam/Gr/SpriteMesh.asm Adam/Gr/SpriteSideBar.asm Adam/WinMgr.asm
COMPILER_ASM_SRC += Compiler/Asm.asm Compiler/AsmInit.asm Compiler/CInit.asm Compiler/AsmLib.asm Compiler/AsmResolve.asm Compiler/CHash.asm Compiler/Lex.asm Compiler/OptLib.asm Compiler/PrsLib.asm Compiler/PrsExp.asm Compiler/PrsStmt.asm Compiler/PrsVar.asm Adam/DolDoc/DocBin.asm Adam/DolDoc/DocFile.asm Adam/DolDoc/DocFind.asm Adam/DolDoc/DocPutS.asm Adam/DolDoc/DocPlainFlags.asm Adam/DolDoc/DocDblBufOps.asm Kernel/BlkDev/DskCDDVDImage.asm HomeSys.asm
COMPILER_ASM_SRC += Compiler/UAsm.asm Adam/MenuParse.asm HomeWrappers.asm HomeKeyPlugIns.asm $(COMPILER_BOOT_ASM)
COMPILER_ASM_SRC += Compiler/OptPass789A.asm Compiler/BackC.asm Compiler/BackB.asm Compiler/BackFB.asm Compiler/BackFA.asm Compiler/BackA.asm Compiler/OptPass012.asm Compiler/OptPass4.asm Compiler/OptPass3.asm Compiler/OptPass6.asm Compiler/OptPass5.asm Compiler/BackLib.asm $(COMPILER_UTILS_ASM)
COMPILER_ASM_SRC += Adam/Gr/GrInitA.asm Adam/Gr/GrPalette.asm Adam/Gr/GrInitB.asm Adam/Gr/GrBitMapDepth.asm Adam/Gr/ScrnCast.asm Adam/Gr/GrPrimativesPoints.asm Adam/WinRegistry.asm Adam/ADefine.asm
COMPILER_ASM_SRC += Adam/ABlkDev/ADskADump.asm Adam/MakeAdam.asm Adam/AMath.asm Adam/AMem.asm Adam/TaskRep.asm Adam/AMathODE.asm
COMPILER_ASM_SRC += Adam/Training.asm Adam/TaskSettings.asm
COMPILER_ASM_SRC += Adam/CPURep.asm Adam/AutoComplete/ACDictGen.asm
COMPILER_ASM_SRC += Adam/AHash.asm Adam/InFile.asm Adam/Ctrls/CtrlsBttn.asm Adam/ADbg.asm
COMPILER_ASM_SRC += Adam/DevInfo.asm Adam/Snd/SndMath.asm Adam/Snd/SndFile.asm Adam/God/MakeGod.asm
COMPILER_ASM_SRC += Adam/Host.asm
COMPILER_ASM_SRC += Adam/DolDoc/DocGr.asm Adam/DolDoc/DocInit.asm Adam/DolDoc/DocChar.asm Adam/DolDoc/DocMacro.asm Adam/DolDoc/DocLink.asm Adam/DolDoc/DocPutKey.asm
COMPILER_CXX_SRC := Compiler/CInit.UCPP Compiler/CMain.UCPP Compiler/Asm.UCPP Compiler/AsmNative.UCPP Compiler/AsmResolve.UCPP Compiler/AsmLib.UCPP Compiler/CHash.UCPP Compiler/CExcept.UCPP Compiler/CMisc.UCPP Compiler/Lex.UCPP Compiler/LexLib.UCPP Compiler/AsmInit.UCPP Compiler/KernelRecords.UCPP Compiler/AdamRecords.UCPP Compiler/RuntimeHeaders.UCPP Compiler/PrsLib.UCPP \
	Compiler/PrsExp.UCPP Compiler/PrsExpNative.UCPP Compiler/PrsStmt.UCPP Compiler/PrsStmtNative.UCPP Compiler/PrsVar.UCPP Compiler/OptLib.UCPP Compiler/OptPass012.UCPP Compiler/OptPass3.UCPP Compiler/OptPass4.UCPP Compiler/OptPass5.UCPP Compiler/OptPass6.UCPP Compiler/OptPass789A.UCPP Compiler/CExts.UCPP Compiler/BackLib.UCPP Compiler/BackA.UCPP Compiler/BackB.UCPP Compiler/BackFA.UCPP Compiler/BackFB.UCPP Compiler/BackC.UCPP Compiler/BackCNative.UCPP Compiler/UAsm.UCPP Compiler/ODERecords.UCPP \
	Adam/DolDoc/DocCodeTools.UCPP Adam/DolDoc/DocCodeToolsLex.UCPP Adam/DolDoc/DocSource.UCPP Adam/DolDoc/DocPlainFlags.UCPP Adam/DolDoc/DocPutKeyDesc.UCPP Adam/Ctrls/CtrlsSlider.UCPP Adam/Ctrls/CtrlsSliderTemplate.UCPP Adam/Gr/SpriteCode.UCPP Adam/Gr/SpriteCodeParse.UCPP Adam/Gr/SpriteEd.UCPP \
	Adam/Gr/SpriteMain.UCPP Adam/Gr/SpriteBitMap.UCPP Adam/Gr/SpriteMesh.UCPP Adam/Gr/SpriteSideBar.UCPP $(COMPILER_BLKDEV_SRC) Adam/DolDoc/DocGetStr.UCPP Adam/DolDoc/DocPopUpGet.UCPP Adam/DolDoc/DocWidgetWiz.UCPP Adam/MakeAdam.UCPP Adam/Gr/MakeGr.UCPP
COMPILER_CXX_SRC += Adam/DolDoc/DocLink.UCPP Adam/DolDoc/DocHighlight.UCPP Adam/DolDoc/DocRecalc.UCPP Adam/DolDoc/DocRun.UCPP
COMPILER_CXX_SRC += Adam/MenuParse.UCPP Adam/ADefine.UCPP Adam/DolDoc/DocFind.UCPP Adam/DolDoc/DocHex.UCPP Adam/DolDoc/DocPutSExtras.UCPP Adam/DolDoc/DocFileStream.UCPP Adam/DolDoc/DocFileLines.UCPP Adam/DolDoc/DocDblBufOps.UCPP Adam/Gr/GrInitA.UCPP Kernel/BlkDev/DskCDDVDImage.UCPP MakeHome.UCPP HomeLocalize.UCPP HomeSys.UCPP
COMPILER_CXX_SRC += Adam/DolDoc/MakeDocHelp.UCPP Adam/Ctrls/MakeCtrls.UCPP Adam/God/MakeGod.UCPP Adam/God/GodBible.UCPP Adam/God/HolySpirit.UCPP Adam/God/GodSong.UCPP Adam/God/GodDoodle.UCPP
COMPILER_CXX_SRC += HomeWrappers.UCPP HomeKeyPlugIns.UCPP $(COMPILER_BOOT_SRC)
COMPILER_CXX_SRC += $(COMPILER_UTILS_SRC)
COMPILER_CXX_SRC += Adam/Gr/GrBitMapDepth.UCPP Adam/Gr/ScrnCast.UCPP Adam/WinRegistry.UCPP
COMPILER_CXX_SRC += Adam/ABlkDev/ADskADump.UCPP Adam/AMath.UCPP Adam/AMem.UCPP Adam/TaskRep.UCPP Adam/AMathODE.UCPP
COMPILER_CXX_SRC += Adam/Training.UCPP Adam/TaskSettings.UCPP
COMPILER_CXX_SRC += Adam/CPURep.UCPP Adam/AutoComplete/ACDictGen.UCPP
COMPILER_CXX_SRC += Adam/AHash.UCPP Adam/InFile.UCPP Adam/Ctrls/CtrlsBttn.UCPP Adam/ADbg.UCPP
COMPILER_CXX_SRC += Adam/DevInfo.UCPP Adam/Snd/SndMath.UCPP Adam/Snd/SndFile.UCPP
COMPILER_CXX_SRC += Adam/Host.UCPP
COMPILER_CXX_SRC += Adam/DolDoc/DocGr.UCPP Adam/DolDoc/DocInit.UCPP Adam/DolDoc/DocChar.UCPP Adam/DolDoc/DocMacro.UCPP Adam/DolDoc/DocPutKey.UCPP Adam/HostPaste.UCPP
ADAM_KERNEL_ASM := $(addprefix $(BUILD)/Adam/,WinMgrKernel.asm.o AMathODEKernel.asm.o DolDoc/DocNewKernel.asm.o DolDoc/DocFileKernel.asm.o) $(COMPILER_AC_ASM:%.asm=$(BUILD)/%Kernel.asm.o)
ASM_OBJ := $(ASM_SRC:%.asm=$(BUILD)/%.asm.o) $(ADAM_KERNEL_ASM)
CXX_OBJ := $(CXX_SRC:%.UCPP=$(BUILD)/%.o)
# The instrumented BIOS kernel shares low memory with its relocated loader.
# Keep the EFI drivers in the distribution image, which boots through both paths.
TEST_STARTUP := Kernel/KMain Kernel/KMisc Kernel/KLoad Kernel/Mem/BlkPool Kernel/SerialDev/HDA Kernel/SerialDev/KUSB StartOS Kernel/PCIBIOS Kernel/KeyDev Kernel/MultiProc \
	Kernel/Display Kernel/BlkDev/DskATA Kernel/BlkDev/DskATAId \
	Kernel/BlkDev/DskAddDev Kernel/SerialDev/Keyboard Kernel/SerialDev/Mouse Adam/WinMgr Adam/Gr/GrPalette Adam/Gr/GrScrn
BIOS_STARTUP_OBJ := $(addprefix $(BUILD)/,$(addsuffix .o,$(TEST_STARTUP)))
TEST_STARTUP_OBJ := $(patsubst $(BUILD)/%,$(BUILD)/Linux/KernelTest/%,$(BIOS_STARTUP_OBJ))
TEST_PROBE_OBJ := $(GUEST_TEST_SRC:%.cpp=$(BUILD)/%.o)
TEST_ASM_OBJ := $(ASM_OBJ) $(GUEST_TEST_ASM_SRC:%.asm=$(BUILD)/%.asm.o)
TEST_CXX_OBJ := $(foreach obj,$(CXX_OBJ),$(if $(filter $(obj),$(BIOS_STARTUP_OBJ)),\
	$(patsubst $(BUILD)/%,$(BUILD)/Linux/KernelTest/%,$(obj)),$(obj))) $(TEST_PROBE_OBJ)
COMPILER_ASM_OBJ := $(COMPILER_ASM_SRC:%.asm=$(BUILD)/%.asm.o)
COMPILER_CXX_OBJ := $(COMPILER_CXX_SRC:%.UCPP=$(BUILD)/%.o)
COMPILER_OBJECT := $(BUILD)/Compiler/Compiler.o
COMPILER_MODULE := $(BUILD)/Compiler/Compiler.BIN
COMPILER_BINDINGS := Compiler/Compiler.bindings
KERNEL := $(BUILD)/0000Boot/0000Kernel.BIN.C
TEST_KERNEL := $(BUILD)/Linux/KernelTest.BIN.C
HDD_KERNEL := $(BUILD)/Kernel/KernelHD.BIN.C
HDD_TEST_KERNEL := $(BUILD)/Linux/KernelHDTest.BIN.C
REFERENCE_MAPS := Linux/Fixtures/ReferenceMaps/Kernel.MAP Linux/Fixtures/ReferenceMaps/Compiler.MAP
KERNEL_MAP := $(BUILD)/Kernel/Kernel.MAP
TEST_KERNEL_MAP := $(BUILD)/Linux/KernelTest.MAP
COMPILER_MAP := $(BUILD)/Compiler/Compiler.MAP
LOADER := $(BUILD)/Adam/Opt/Boot/BootDVD.BIN
ISO := $(BUILD)/unholyos.iso
TEST_ISO := $(BUILD)/unholyos-test.iso
HDD_LOADERS := $(HDD_BOOT_SOURCES:%.asm=$(BUILD)/%.BIN)
HDD_IMAGE := $(BUILD)/unholyos-hd.img
HDD_TEST_IMAGE := $(BUILD)/hard-drive-test.img
MHD_TEST_ISO := $(BUILD)/master-boot-install-test.iso
HD_TEST_ISO := $(BUILD)/partition-boot-install-test.iso
HDD_BOOT_LETTER ?= D
HDD_KCFG_NASMFLAGS ?= -DKCFG_BOOT_DVD_BASE0=0x170
HDD_KERNEL_MAP := $(BUILD)/Kernel/KernelHD.MAP
ISO_TOOL := $(BUILD)/Linux/Bootstrap/MakeISO
BOOT_TEST := $(BUILD)/Linux/TestBoot
TEST_PLAN := $(BUILD)/Linux/TestPlan
OPT_PASS_TEST := $(BUILD)/Linux/TestOptPass012
OPT_PASS3_TEST := $(BUILD)/Linux/TestOptPass3
OPERAND_LOWERING_TEST := $(BUILD)/Linux/TestOperandLowering
OPT_PASS6_TEST := $(BUILD)/Linux/TestOptPass6
BRANCH_LAYOUT_TEST := $(BUILD)/Linux/TestBranchLayout
BIN_TOOL := $(BUILD)/Linux/Bootstrap/MakeBIN
MAKE_BIN_TEST := $(BUILD)/Linux/TestMakeBIN
HOST_MODULE_CPP := $(BUILD)/Linux/Fixtures/HostModuleProbe.cpp.o
HOST_MODULE_ASM := $(BUILD)/Linux/Fixtures/HostModuleProbe.asm.o
HOST_MODULE_OBJECT := $(BUILD)/Linux/Fixtures/HostModuleProbe.o
HOST_MODULE := $(BUILD)/Linux/Fixtures/HostModuleProbe.BIN
HOST_MODULE_BINDINGS := Linux/Fixtures/HostModuleProbe.bindings
HOST_MODULE_TEST_ISO := $(BUILD)/host-modules-test.iso
NATIVE_IMPORT_CPP := $(BUILD)/Linux/Fixtures/NativeImportProbe.cpp.o
NATIVE_IMPORT_ASM := $(BUILD)/Linux/Fixtures/NativeImportProbe.asm.o
NATIVE_IMPORT_OBJECT := $(BUILD)/Linux/Fixtures/NativeImportProbe.o
NATIVE_IMPORT := $(BUILD)/Linux/Fixtures/NativeImportProbe.BIN
NATIVE_IMPORT_BINDINGS := Linux/Fixtures/NativeImportProbe.bindings
NATIVE_IMPORT_REFERENCE_OBJECT := $(BUILD)/Linux/Fixtures/NativeImportReference.asm.o
NATIVE_IMPORT_REFERENCE := $(BUILD)/Linux/Fixtures/NativeImportReference.BIN
NATIVE_IMPORT_REFERENCE_BINDINGS := Linux/Fixtures/NativeImportReference.bindings
NATIVE_IMPORT_TEST_ISO := $(BUILD)/native-import-test.iso
CALL_ABI_PROBE := Linux/Fixtures/CallABIProbe.HC
PORT_HASH_ABI_PROBE := Linux/Fixtures/PortHashABIProbe.HC
D3_VECTOR_PROBE := Linux/Fixtures/D3VectorProbe.HC
KERNEL_FIELD_PROBE := Linux/Fixtures/KernelFieldProbe.HC
BIT_TABLE_PROBE := Linux/Fixtures/BitTableProbe.HC
HASH_LIST_PROBES := Linux/Fixtures/HashListProbe.HC Linux/Fixtures/HashSizeProbe.HC Linux/Fixtures/HashLogicalProbe.HC
MEMORY_LABEL_PROBE := Linux/Fixtures/MemoryLabelProbe.HC
AP_ENTRY_PROBE := Linux/Fixtures/APEntryProbe.HC
LATE_IMPORT_CONSUMER_OBJECT := $(BUILD)/Linux/Fixtures/LateImportConsumer.asm.o
LATE_IMPORT_PROVIDER_OBJECT := $(BUILD)/Linux/Fixtures/LateImportProvider.asm.o
LATE_IMPORT_CONSUMER := $(BUILD)/Linux/Fixtures/LateImportConsumer.BIN
LATE_IMPORT_PROVIDER := $(BUILD)/Linux/Fixtures/LateImportProvider.BIN
LATE_IMPORT_TEST_ISO := $(BUILD)/late-import-test.iso
LOAD_API_CONSUMER_OBJECT := $(BUILD)/Linux/Fixtures/LoadApiConsumer.asm.o
LOAD_API_CONSUMER := $(BUILD)/Linux/Fixtures/LoadApiConsumer.BIN
LOAD_API_PROBE := Linux/Fixtures/LoadApiProbe.HC
LOAD_API_TEST_ISO := $(BUILD)/load-api-test.iso
LOAD_PASS2_PROBE := Linux/Fixtures/LoadPass2Probe.HC
LOAD_PASS2_TEST_ISO := $(BUILD)/load-pass2-test.iso
COMPILER_DEFINES_PROBE := Linux/Fixtures/CompilerDefinesProbe.HC
COMPILER_DEFINES_TEST_ISO := $(BUILD)/compiler-defines-test.iso
STRING_DEFINES_PROBE := Linux/Fixtures/StringDefinesProbe.HC
STRING_DEFINES_TEST_ISO := $(BUILD)/string-defines-test.iso
SYSTEM_DEFINES_PROBE := Linux/Fixtures/SystemDefinesProbe.HC Linux/Fixtures/KernelHeaderProbe.HC
SYSTEM_DEFINES_PROBE += $(addprefix Linux/Fixtures/,DocPlainNamesProbe.HC DocPlainExpressionProbe.HC DocLiteralProbe.HC DocInitProbe.HC)
SYSTEM_DEFINES_TEST_ISO := $(BUILD)/system-defines-test.iso
COLOR_CONVERSIONS_PROBE := Linux/Fixtures/ColorConversionsProbe.HC
COLOR_CONVERSIONS_TEST_ISO := $(BUILD)/color-conversions-test.iso
FORMAT_MISSING_ARGS_PROBES := $(addprefix Linux/Fixtures/,FormatMissingArgsProbe.HC PrintPaths.HC DefineHeap.HC)
FORMAT_MISSING_ARGS_TEST_ISO := $(BUILD)/format-missing-args-test.iso
INTERNAL_TYPES_PROBE := Linux/Fixtures/InternalTypesProbe.HC
INTERNAL_TYPES_TEST_ISO := $(BUILD)/internal-types-test.iso
CLASS_RECORDS_PROBE := Linux/Fixtures/ClassRecordsProbe.HC
CLASS_RECORDS_TEST_ISO := $(BUILD)/class-records-test.iso
FUNCTION_RECORDS_PROBE := Linux/Fixtures/FunctionRecordsProbe.HC
FUNCTION_RECORD_LAYOUT_PROBE := Linux/Fixtures/FunctionRecordLayoutProbe.HC
PARAMETER_SEPARATOR_PROBE := Linux/Fixtures/ParameterSeparatorProbe.HC
VAR_INIT_STRING_PROBE := Linux/Fixtures/VarInitStringProbe.HC
VAR_INIT_RUNTIME_PROBE := Linux/Fixtures/VarInitRuntimeProbe.HC
ARRAY_CAST_PROBE := Linux/Fixtures/ArrayCastProbe.HC
MIXED_CHAIN_PROBE := Linux/Fixtures/MixedChainProbe.HC
TOP_STMT_PROBE := Linux/Fixtures/TopStmt.HC
FUNCTION_RECORDS_TEST_ISO := $(BUILD)/function-records-test.iso
LIST_UTILITIES_PROBE := Linux/Fixtures/ListUtilitiesProbe.HC
LIST_UTILITIES_TEST_ISO := $(BUILD)/list-utilities-test.iso
include Linux/StorageFixtures.mk
FILE_BMP_PROBES := $(addprefix Linux/Fixtures/,FileBMPProbe.HC FrameDates.HC MediaReadErrors.HC FileReadCallers.HC MediaDefaults.HC PhotoDefaults.HC)
FILE_BMP_TEST_ISO := $(BUILD)/file-bmp-test.iso
FILE_DIFF_PROBE := Linux/Fixtures/FileDiffProbe.HC Linux/Fixtures/UnholyCPPSource.HC
FILE_DIFF_TEST_ISO := $(BUILD)/file-diff-test.iso
DOC_CALLBACKS_PROBE := $(addprefix Linux/Fixtures/,DocCallbacksProbe.HC DocCallbacksBuild.HC DocDblBufProbe.HC DocFormCursorProbe.HC DocFormTagProbe.HC DocPlainCallProbe.HC DocNewEntryProbe.HC DocInsertProbe.HC DocScanCodeProbe.HC DocLayoutProbe.HC DocFileLinesProbe.HC DocCodeLexProbe.HC DocTagLengthProbe.HC DocPruneProbe.HC DocWrapRunsProbe.HC DocColumnRefreshProbe.HC)
DOC_CALLBACKS_PROBE += Linux/Fixtures/DocCompilerQueueProbe.HC Linux/Fixtures/DocDefinesProbe.HC Linux/Fixtures/DocTagSettingsProbe.HC Linux/Fixtures/DocLockOwnerProbe.HC Linux/Fixtures/DocRefreshWaitProbe.HC Linux/Fixtures/DocOrdinaryLayoutProbe.HC
DOC_CALLBACKS_PROBE += Linux/Fixtures/DocPageRolloverProbe.HC Linux/Fixtures/DocOffscreenRefreshProbe.HC Linux/Fixtures/DocFullScreenRefreshProbe.HC Linux/Fixtures/DocStyleFlagsProbe.HC Linux/Fixtures/DocPageRelativeProbe.HC Linux/Fixtures/DocLinkCallProbe.HC Linux/Fixtures/DocPrintProbe.HC Linux/Fixtures/DocDelimiters.HC Linux/Fixtures/DocDelimitersBuild.HC
DOC_CALLBACKS_PROBE += Linux/Fixtures/CompilerTraceProbe.HC Linux/Fixtures/DocTermLinksProbe.HC Linux/Fixtures/DocFileErrors.HC Linux/Fixtures/DocFileCalls.HC Linux/Fixtures/DocFindStorage.HC Linux/Fixtures/DocSkipRun.HC Linux/Fixtures/SpanWindows.HC Linux/Fixtures/SpanDither.HC Linux/Fixtures/BlotPacked.HC Linux/Fixtures/LineStates.HC
DOC_CALLBACKS_PROBE += Linux/Fixtures/DocGlobalLinksProbe.HC Linux/Fixtures/DocShowFlagsProbe.HC
DOC_CALLBACKS_PROBE += Linux/Fixtures/WidgetRecords.HC Linux/Fixtures/DocMacroCommands.HC Linux/Fixtures/DocRecalcCommands.HC
DOC_CALLBACKS_PROBE += Linux/Fixtures/DocRecalcLibrary.HC Linux/Fixtures/TaskTitleProbe.HC Linux/Fixtures/DocEditPathProbe.HC
DOC_CALLBACKS_PROBE += Linux/Fixtures/DocEmptyMacroProbe.HC Linux/Fixtures/DocEntryFrames.HC Linux/Fixtures/DocTermFrames.HC Linux/Fixtures/EditorFrames.HC
DOC_CALLBACKS_PROBE += Linux/Fixtures/DocActions.HC Linux/Fixtures/DocSourceState.HC
DOC_TERM_SOURCES := $(addprefix Adam/DolDoc/,DocLink.HC DocTerm.HC DocFind.HC DocWidgetWiz.HC)
DOC_TERM_SOURCES += Kernel/KGlbls.HC
DOC_CALLBACKS_PROBE += Linux/Fixtures/CompilerPassTraceProbe.HC Linux/Fixtures/ICClassTraceProbe.HC Linux/Fixtures/DocRecalcEntriesProbe.HC Linux/Fixtures/DocBinTagProbe.HC Linux/Fixtures/DocBinOrderProbe.HC Linux/Fixtures/DocFormBindProbe.HC Linux/Fixtures/KernelCProbe.HC Linux/Fixtures/ProgressResetProbe.HC
DOC_CALLBACKS_PROBE += $(addprefix Linux/Fixtures/,DocKeySwapProbe.HC DocCharProbe.HC DocLinkTypesProbe.HC DocLiveLinksProbe.HC DocAnswerProbe.HC)
DOC_CALLBACKS_PROBE += $(addprefix Linux/Fixtures/,LinkTargets.HC DocLinkExit.HC DocFileFrames.HC PopupFrames.HC)
DOC_CALLBACKS_PROBE += Linux/Fixtures/WidgetMenus.HC
DOC_CALLBACKS_TEST_ISO := $(BUILD)/doc-callbacks-test.iso
TASK_PROBES := $(addprefix Linux/Fixtures/,TaskOutputProbe.HC InputJobProbe.HC JobHeapProbe.HC JobFrames.HC TaskStackFrames.HC HomeFrames.HC RegistryFrames.HC MacroInputFrames.HC HelpFrames.HC SpawnHeapProbe.HC ServantJobProbe.HC DesktopHooks.HC CharEchoProbe.HC TaskWaitProbe.HC \
               TaskKeyQueueProbe.HC SpawnDispatchProbe.HC KeyDevListProbe.HC TaskFrameProbe.HC DiagOutputProbe.HC SpriteSyntaxProbe.HC ExpressionCallerProbe.HC OptimizerCallerProbe.HC \
               JobOutcomeProbe.HC JobInputProbe.HC JobClockProbe.HC PopupScanProbe.HC ZeroTagProbe.HC LexThrowProbe.HC)
CLUSTER_ENTRY_PROBES := $(addprefix Linux/Fixtures/,PartitionDeclProbe.HC DskChkDeclProbe.HC ADskDeclProbe.HC ADskTreeProbe.HC PathFormatProbe.HC PathDeclProbe.HC DriveSlotProbe.HC LowLevelProbe.HC DirWriteProbe.HC FileCloseProbe.HC ClusterEntryProbe.HC ClusterProtectProbe.HC StreamProtectProbe.HC StreamClusterProbe.HC ClusterLockProbe.HC)
CLUSTER_ENTRY_TEST_ISO := $(BUILD)/cluster-entry-test.iso
CLUSTER_ENTRY_PROBES += Linux/Fixtures/CopyFailureProbe.HC Linux/Fixtures/FatReadRecoveryProbe.HC Linux/Fixtures/PathStorageProbe.HC Linux/Fixtures/PathSearchProbe.HC Linux/Fixtures/StreamEdgeProbe.HC
FAT_CLUSTER_PROBES := $(addprefix Linux/Fixtures/,Fat32WholeProbe.HC Fat32NamesProbe.HC Fat32WalkProbe.HC Fat32BufferProbe.HC Fat32ChainCacheProbe.HC Fat32ClusterProbe.HC Fat32ClusterProtectProbe.HC Fat32DirWriteProbe.HC Fat32TouchProbe.HC Fat32InfoProbe.HC Fat32FlushProbe.HC)
FAT_CLUSTER_PROBES += Linux/Fixtures/FATEntryProbe.HC Linux/Fixtures/FATRecordProbe.HC Linux/Fixtures/DirLookupProbe.HC
FAT_CLUSTER_PROBES += Linux/Fixtures/DirChainProbe.HC Linux/Fixtures/DirRawProbe.HC Linux/Fixtures/DirCopyProbe.HC
FAT_CLUSTER_PROBES += Linux/Fixtures/Fat32RunRetryProbe.HC Linux/Fixtures/Fat32AllocOrderProbe.HC Linux/Fixtures/Fat32FreeOrderProbe.HC
FAT_CLUSTER_PROBES += Linux/Fixtures/Fat32LongSlotProbe.HC Linux/Fixtures/Fat32DirSlotProbe.HC Linux/Fixtures/Fat32ReplaceProbe.HC
FAT_CLUSTER_TEST_ISO := $(BUILD)/fat32-cluster-test.iso
DISK_CHECK_PROBES := $(addprefix Linux/Fixtures/,DskChkProbe.HC DskChkListProbe.HC DskChkCycleProbe.HC DiskFrames.HC DiskRepair.HC)
DISK_CHECK_TEST_ISO := $(BUILD)/disk-check-test.iso
OPTIMIZER_PROBE := Linux/Fixtures/OptimizerProbe.HC
OPTIMIZER_AOT_PROBE := Linux/Fixtures/OptimizerAOTProbe.HC
OPTIMIZER_TEST_ISO := $(BUILD)/optimizer-test.iso
OPTIMIZER_AOT_TEST_ISO := $(BUILD)/optimizer-aot-test.iso
REGISTER_ALLOCATION_COMMON := $(addprefix Linux/Fixtures/,RegisterAllocationProbe.HC NarrowRegisterProbe.HC)
REGISTER_ALLOCATION_PROBES := $(REGISTER_ALLOCATION_COMMON) $(addprefix Linux/Fixtures/,RegCallerProbe.HC FrameScoreProbe.HC RegisterAllocationNativeProbe.HC)
REGISTER_ALLOCATION_PROBES += $(addprefix Linux/Fixtures/,InlineAsmRegisterProbe.HC InlineAsmRegisterModuleProbe.HC ScratchAsmProbe.HC AsmFrameProbe.HC AsmMathProbe.HC AsmBitsProbe.HC ProductProbe.HC DivideStoreProbe.HC)
REGISTER_ALLOCATION_PROBES += $(addprefix Linux/Fixtures/,ImmediateUpdateProbe.HC OperandUpdateProbe.HC IndexedUpdateProbe.HC MovePairProbe.HC LockedStoreProbe.HC FlagLocalProbe.HC)
REGISTER_ALLOCATION_TEST_ISO := $(BUILD)/register-allocation-test.iso
REGISTER_ALLOCATION_AOT_PROBES := $(addprefix Linux/Fixtures/,RegisterAllocationAOTProbe.HC NarrowRegisterAOTProbe.HC)
REGISTER_ALLOCATION_AOT_TEST_ISO := $(BUILD)/register-allocation-aot-test.iso
ADDRESS_FOLD_SHARED := $(addprefix Linux/Fixtures/,AddressFoldProbe.HC PointerOrderProbe.HC FloatPointerOrderProbe.HC MixedPointerProbe.HC IntegerPointerProbe.HC)
ADDRESS_FOLD_PROBES := $(ADDRESS_FOLD_SHARED) Linux/Fixtures/FoldedCallProbe.HC Linux/Fixtures/AddressFoldNativeProbe.HC Linux/Fixtures/StackTempLiveProbe.HC
ADDRESS_FOLD_TEST_ISO := $(BUILD)/address-fold-test.iso
ADDRESS_FOLD_AOT_PROBE := $(addprefix Linux/Fixtures/,AddressFoldAOTProbe.HC PointerOrderAOTProbe.HC FloatPointerOrderAOTProbe.HC MixedPointerAOTProbe.HC IntegerPointerAOTProbe.HC)
ADDRESS_FOLD_AOT_TEST_ISO := $(BUILD)/address-fold-aot-test.iso
DIV_FAULT_PROBE := Linux/Fixtures/DivFaultProbe.HC
DIV_FAULT_AOT_PROBE := Linux/Fixtures/DivFaultAOTProbe.HC
FLOAT_CONVERT_PROBE := Linux/Fixtures/FloatConvertProbe.HC
FLOAT_CONVERT_AOT_PROBE := Linux/Fixtures/FloatConvertAOTProbe.HC
FLOAT_POOL_PROBE := Linux/Fixtures/FloatPoolProbe.HC
FLOAT_POOL_AOT_PROBE := Linux/Fixtures/FloatPoolAOTProbe.HC
FLOAT_FOLD_PROBE := Linux/Fixtures/FloatFoldProbe.HC
FLOAT_FOLD_AOT_PROBE := Linux/Fixtures/FloatFoldAOTProbe.HC
FLOAT_PROMOTE_PROBE := Linux/Fixtures/FloatPromoteProbe.HC
FLOAT_PROMOTE_AOT_PROBE := Linux/Fixtures/FloatPromoteAOTProbe.HC
BACKEND_PROBES := $(addprefix Linux/Fixtures/,BackendProbe.HC BackendNativeProbe.HC IntrinsicProbe.HC OperandPairProbe.HC FoldedPairProbe.HC DeltaFlagProbe.HC BitArgumentProbe.HC UnaryInputProbe.HC LiteralIntrinsicProbe.HC FloatStackProbe.HC FloatOrderProbe.HC FloatNegProbe.HC FloatOrderIndexedProbe.HC RecordCastProbe.HC LogicalValueProbe.HC CompareValueProbe.HC DivideValueProbe.HC PointerStoreProbe.HC) $(FLOAT_CONVERT_PROBE) $(FLOAT_POOL_PROBE) $(FLOAT_FOLD_PROBE) $(FLOAT_PROMOTE_PROBE) $(DIV_FAULT_PROBE)
BACKEND_PROBES += Linux/Fixtures/CompilerOperands.HC Linux/Fixtures/CompilerBuiltins.HC Linux/Fixtures/LexNumbers.HC
STREAM_DOC_PROBES := $(addprefix Linux/Fixtures/,StreamDocProbe.HC StreamDocBuild.HC StreamDoc.PRJ)
BACKEND_TEST_ISO := $(BUILD)/backend-test.iso
BACKEND_AOT_PROBE := Linux/Fixtures/BackendAOTProbe.HC
BACKEND_AOT_TEST_ISO := $(BUILD)/backend-aot-test.iso
ADAM_MATH_SOURCE := Adam/AMath.HC
ADAM_MATH_PROBE := Linux/Fixtures/AdamMathProbe.HC
ADAM_MATH_AOT_PROBE := Linux/Fixtures/AdamMathAOTProbe.HC
ADAM_MATH_TEST_ISO := $(BUILD)/adam-math-test.iso
ADAM_MATH_AOT_TEST_ISO := $(BUILD)/adam-math-aot-test.iso
ADAM_MEM_SOURCE := Adam/AMem.HC
ADAM_MEM_PROBE := Linux/Fixtures/AdamMemProbe.HC
ADAM_MEM_AOT_PROBE := Linux/Fixtures/AdamMemAOTProbe.HC
ADAM_MEM_TEST_ISO := $(BUILD)/adam-mem-test.iso
ADAM_MEM_AOT_TEST_ISO := $(BUILD)/adam-mem-aot-test.iso
ADAM_TASK_SOURCE := Adam/TaskRep.HC
ADAM_TASK_PROBE := Linux/Fixtures/AdamTaskProbe.HC
ADAM_TASK_AOT_PROBE := Linux/Fixtures/AdamTaskAOTProbe.HC
ADAM_TASK_TEST_ISO := $(BUILD)/adam-task-test.iso
ADAM_TASK_AOT_TEST_ISO := $(BUILD)/adam-task-aot-test.iso
ADAM_STARTUP_PROBES := Linux/Fixtures/AdamStartupProbe.HC Linux/Fixtures/AdamTaskStartProbe.HC Linux/Fixtures/AdamWindowProbe.HC Linux/Fixtures/DerivedControlProbe.HC Linux/Fixtures/AdamAutoCompleteProbe.HC Linux/Fixtures/AdamDocHexProbe.HC Linux/Fixtures/HexCallers.HC Linux/Fixtures/DriveMaps.HC Linux/Fixtures/AdamEdSpriteProbe.HC Linux/Fixtures/AdamTrainingProbe.HC Linux/Fixtures/AdamODEStartupProbe.HC Linux/Fixtures/ODEFrames.HC
ADAM_STARTUP_PROBES += $(addprefix Linux/Fixtures/,ControlHandlersProbe.HC ControlFrames.HC ACCompletionProbe.HC ACQueueProbe.HC)
ADAM_STARTUP_PROBES += Linux/Fixtures/AdamGraphicsStartupProbe.HC Linux/Fixtures/AdamGraphicsAOTProbe.HC
ADAM_STARTUP_PROBES += Linux/Fixtures/AdamTextBaseProbe.HC Linux/Fixtures/AdamGrAsmProbe.HC
ADAM_STARTUP_PROBES += Linux/Fixtures/AdamPaletteProbe.HC Linux/Fixtures/AdamPaletteAOTProbe.HC
ADAM_STARTUP_PROBES += Linux/Fixtures/AdamDCProbe.HC Linux/Fixtures/AdamDCAOTProbe.HC Linux/Fixtures/AdamGrInitProbe.HC Linux/Fixtures/GrInitTablesProbe.HC Linux/Fixtures/GrInitReentry.HC
ADAM_STARTUP_PROBES += Linux/Fixtures/GrInitMenus.HC Linux/Fixtures/DCFrames.HC Linux/Fixtures/DrawCtrlFrames.HC Linux/Fixtures/ScreenFrames.HC
ADAM_STARTUP_PROBES += Linux/Fixtures/MenuDrawCalls.HC Linux/Fixtures/InputFrames.HC
ADAM_STARTUP_PROBES += Linux/Fixtures/GrMathDefaultProbe.HC Linux/Fixtures/GrMathAOTProbe.HC Linux/Fixtures/GrScreenAOTProbe.HC
ADAM_STARTUP_PROBES += Linux/Fixtures/GrScrnBlotProbe.HC
ADAM_STARTUP_PROBES += Linux/Fixtures/GrLayoutProbe.HC
ADAM_STARTUP_PROBES += Linux/Fixtures/GrTextCompositionProbe.HC Linux/Fixtures/AdamSourceRecords.HC
DEV_INFO_TEST_ISO := $(BUILD)/dev-info-test.iso
DEV_INFO_PROBES := $(addprefix Linux/Fixtures/,DevInfoProbe.HC DevInfoSource.HC PCILookupProbe.HC PCIBIOSProbe.HC PCIBIOSBuild.HC)
CPU_REP_TEST_ISO := $(BUILD)/cpu-rep-test.iso
CPU_REP_PROBES := $(addprefix Linux/Fixtures/,CPURepProbe.HC ProfilerProbe.HC ProfilerReportProbe.HC CPUWorkersProbe.HC)
ADAM_STARTUP_TEST_ISO := $(BUILD)/adam-startup-test.iso
ENDIAN_PROBE := Linux/Fixtures/EndianProbe.HC
ENDIAN_TEST_ISO := $(BUILD)/endian-test.iso
DOC_TREE_PROBE := $(addprefix Linux/Fixtures/,DocTreeProbe.HC DocTreeStateProbe.HC DocTreeLockProbe.HC DocTreeErrors.HC TaskTypes.HC DocExecContext.HC StreamFrames.HC PrintFrames.HC)
DOC_TREE_PROBE += $(addprefix Linux/Fixtures/,CommandFrames.HC CommandTargets.HC ExeHeapFrames.HC CmpHeapFrames.HC LoadFrames.HC OptionQueue.HC FixHeapFrames.HC StmtHeapFrames.HC StreamCallers.HC InitCallers.HC EmbeddedCallers.HC AsmFrames.HC AsmRelocations.HC DocOutputFrames.HC SpriteWriteFrames.HC KeyOutputFrames.HC TrainingFrames.HC TryFrames.HC ControlBytes.HC)
DOC_TREE_PROBE += Linux/Fixtures/LexHeap.HC Linux/Fixtures/InitPointers.HC Linux/Fixtures/PromptInput.HC Linux/Fixtures/DefineLinks.HC Linux/Fixtures/HashFrames.HC
DOC_TREE_PROBE += $(addprefix Linux/Fixtures/,WidgetLinks.HC WidgetFields.HC WidgetSettings.HC WidgetSprites.HC SpriteDocFrames.HC)
DOC_TREE_PROBE += Linux/Fixtures/SpriteResourceFrames.HC Linux/Fixtures/DitherFrames.HC
KEY_MAP_PROBE := Linux/Fixtures/KeyMapProbe.HC
KEY_MAP_TEST_ISO := $(BUILD)/key-map-test.iso
GOD_INPUT_PROBE := Linux/Fixtures/GodInputProbe.HC Linux/Fixtures/TimerCallbacks.HC
GOD_HELP := Adam/God/HSNotes.DD
BIBLE := Misc/Bible.TXT
GOD_VOCAB := Adam/God/Vocab.DD
GOD_INPUT_TEST_ISO := $(BUILD)/god-input-test.iso
GOD_VOCAB_PROBE := Linux/Fixtures/GodVocabularyProbe.HC
GOD_VOCAB_TEST_ISO := $(BUILD)/god-vocab-test.iso
GOD_SONG_PROBE := Linux/Fixtures/GodSongProbe.HC Linux/Fixtures/SongTables.HC
GOD_SONG_TEST_ISO := $(BUILD)/god-song-test.iso
GOD_BIBLE_PROBE := Linux/Fixtures/GodBibleProbe.HC
GOD_BIBLE_TEST_ISO := $(BUILD)/god-bible-test.iso
GOD_DOODLE_PROBE := Linux/Fixtures/GodDoodleProbe.HC
GOD_DOODLE_TEST_ISO := $(BUILD)/god-doodle-test.iso
HELP_IDX_PROBE := Linux/Fixtures/HelpIdxProbe.HC
HELP_IDX_TEST_ISO := $(BUILD)/help-idx-test.iso
SOURCE_MAP_TEST_ISO := $(BUILD)/source-map-test.iso
RAW_VGA_PROBE := Linux/Fixtures/RawVGAProbe.HC
RAW_VGA_TEST_ISO := $(BUILD)/raw-vga-test.iso
RAW_REPORT_PROBES := $(addprefix Linux/Fixtures/,RawReportProbe.HC PromptInputProbe.HC DebugRecordsProbe.HC)
RAW_REPORT_TEST_ISO := $(BUILD)/raw-report-test.iso
DOC_TREE_AOT_PROBE := $(addprefix Linux/Fixtures/,DocTreeAOTProbe.HC DocTreeStateAOT.HC DocTreeLockAOT.HC DocTreeErrorsAOT.HC)
DOC_TREE_TEST_ISO := $(BUILD)/doc-tree-test.iso
DOC_FIND_PROBE := Linux/Fixtures/DocFindProbe.HC Linux/Fixtures/DocFilterProbe.HC
DOC_FIND_PROBE += Linux/Fixtures/DocInputSwitch.HC
DOC_RENUM_ASM_PROBE := Linux/Fixtures/DocRenumAsmProbe.HC
DOC_CODE_TOOLS_PROBE := Linux/Fixtures/DocCodeToolsProbe.HC Linux/Fixtures/CodeHelpersProbe.HC
DOC_FIND_TEST_ISO := $(BUILD)/doc-find-test.iso
DOC_UNDO_PROBE := Linux/Fixtures/DocUndoProbe.HC Linux/Fixtures/DocUndoApiProbe.HC
DOC_UNDO_TEST_ISO := $(BUILD)/doc-undo-test.iso
REGISTRY_DEMO := Demo/RegistryDemo.HC
REGISTRY_PROBE := $(addprefix Linux/Fixtures/,RegistryProbe.HC RegistryDefaultsProbe.HC RegistryDefaultsAOT.HC)
REGISTRY_BOOT := Linux/Fixtures/RegistryBoot.DD
REGISTRY_TEST_ISO := $(BUILD)/registry-test.iso
ONCE_PROBE := Linux/Fixtures/OnceProbe.HC
ONCE_HOME := Linux/Fixtures/OnceHome.HC
ONCE_BOOT := Linux/Fixtures/OnceBoot.DD
ONCE_TEST_ISO := $(BUILD)/once-test.iso
HOME_SYS_TEST_ISO := $(BUILD)/home-sys-test.iso
HOME_SYS_ROOT_TEST_ISO := $(BUILD)/home-sys-root-test.iso
MAKE_HOME_OVERRIDE_TEST_ISO := $(BUILD)/make-home-override-test.iso
STOCK_ONCE_TEST_ISO := $(BUILD)/stock-once-test.iso
AC_INSTALL_DISK := $(BUILD)/dictionary-install.img
AC_GEN_INPUT ?= Linux/Fixtures/DictionaryGenInput.DD
AC_GEN_DISK ?= $(BUILD)/dictionary-generator.img
INPUT_TRAINING_PROBE := Linux/Fixtures/InputTrainingProbe.HC
FILE_EDITOR_PROBE := Linux/Fixtures/FileEditorProbe.HC
STOCK_TOUR := $(wildcard Misc/Tour/*.IN)
PERSONAL_DOCS := PersonalMenu.DD PersonalNotes.DD
PERSONAL_DOC_ARGS := $(foreach asset,$(PERSONAL_DOCS),--compress-at $(asset).Z $(asset))
STARTUP_TIPS := Doc/Tips.DD Doc/Customize.DD
HELP_DOCS := Doc/HelpIndex.DD Doc/AboutUnHolyOS.DD Doc/AboutTempleOS.DD Doc/Welcome.DD Doc/DemoIndex.DD Doc/CmdLineOverview.DD Doc/Credits.DD Doc/HelpSystem.DD Doc/ODE.DD Doc/FileUtils.DD Doc/FileMgr.DD Doc/FileMgrPullDown.DD Doc/EdPullDown.DD Doc/Widget.DD
SPRITE_ED_HELP := $(addprefix Doc/,SpriteEdText.DD SpriteEd.DD SpriteMain.DD SpriteSideBar.DD SpriteBitMap.DD Resource.DD)
SPRITE_ED_HELP_ARGS := $(foreach doc,$(SPRITE_ED_HELP),--compress-at $(doc).Z $(doc))
AC_STANDBY := Doc/StandBy.DD
AC_INDEX_PROBE := Linux/Fixtures/ACIndex.TXT
AC_DICT_PROBE := Linux/Fixtures/DictionaryProbe.HC
AC_WORDS := Adam/AutoComplete/ACWords.DATA
AC_DEFS := Adam/AutoComplete/ACDefs.DATA
AC_DICT_ARGS := --compress-at $(AC_WORDS).Z $(AC_WORDS) --file-at $(AC_DEFS) $(AC_DEFS)
POPUP_PROBE := Linux/Fixtures/PopupProbe.HC Linux/Fixtures/PopUpRangeProbe.HC
POPUP_DEMO := Demo/DolDoc/MenuBttn.HC
POPUP_TEST_ISO := $(BUILD)/popup-test.iso
INS_REG_PROBE := Linux/Fixtures/InsRegProbe.HC
INS_REG_TEST_ISO := $(BUILD)/ins-reg-test.iso
STARTUP_EXEC_PROBE := Linux/Fixtures/StartupExecProbe.HC
STARTUP_EXEC_TEST_ISO := $(BUILD)/startup-exec-test.iso
ASM_DATA_LIST_PROBE := Linux/Fixtures/AsmDataListProbe.HC
ASM_MEMBER_OFFSET_PROBE := Linux/Fixtures/AsmMemberOffsetProbe.HC
ASM_DIRECTIVE_PROBE := Linux/Fixtures/AsmDirectiveProbe.HC
ASM16_ABSOLUTE_PROBE := Linux/Fixtures/Asm16AbsoluteProbe.HC
ASM_FORWARD_PROBE := Linux/Fixtures/AsmForwardProbe.HC
ASM_FLOAT_PROBE := Linux/Fixtures/AsmFloatProbe.HC
ASM_CALL_PROBE := Linux/Fixtures/AsmCallProbe.HC
RIP_ADDRESS_PROBE := Linux/Fixtures/RipAddressProbe.HC
UASM_PROBES := $(addprefix Linux/Fixtures/,UAsmProbe.HC UAsmNativeProbe.HC UAsmOrderProbe.HC UAsmListingProbe.HC UAsmOperandProbe.HC FunRepProbe.HC RegVarImgProbe.HC) $(ASM_DATA_LIST_PROBE) $(ASM_MEMBER_OFFSET_PROBE) $(ASM_DIRECTIVE_PROBE) $(ASM_FLOAT_PROBE) $(RIP_ADDRESS_PROBE)
UASM_PROBES += $(ASM_CALL_PROBE) Linux/Fixtures/AsmGrammarProbe.HC
UASM_PROBES += Linux/Fixtures/CompilerTablesProbe.HC Linux/Fixtures/UAsmSearchProbe.HC Linux/Fixtures/UAsmFrames.HC
UASM_PROBES += Linux/Fixtures/UAsmMaskProbe.HC Linux/Fixtures/UAsmModesProbe.HC Linux/Fixtures/UAsmRowsProbe.HC
UASM_PROBES += $(addprefix Linux/Fixtures/,UAsmFieldsProbe.HC UAsmCacheProbe.HC UAsmSourceProbe.HC UAsmAddressProbe.HC BuiltinMembersProbe.HC)
UASM_TEST_ISO := $(BUILD)/uasm-test.iso
UASM_AOT_PROBE := Linux/Fixtures/UAsmAOTProbe.HC Linux/Fixtures/CompilerTablesAOT.HC
UASM_AOT_TEST_ISO := $(BUILD)/uasm-aot-test.iso
CHARACTER_GRAPHICS_PROBE := Linux/Fixtures/CharPanObserver.HC
CHARACTER_GRAPHICS_TEST_ISO := $(BUILD)/character-graphics-test.iso
FAT_TOOL := $(BUILD)/Linux/Bootstrap/MakeFAT32
FAT_DISK := $(BUILD)/fat32.img
FAT_INVALID_DISK := $(BUILD)/fat32-invalid.img
FAT_TEST_ISO := $(BUILD)/fat32-test.iso
FAT_PROBES := Linux/Fixtures/Fat32ReadProbe.HC Linux/Fixtures/Fat32RejectProbe.HC
FAT_WRITE_DISK := $(BUILD)/fat32-writable.img
FAT_WRITE_ISO := $(BUILD)/fat32-write-test.iso
FAT_WRITE_PROBE := Linux/Fixtures/Fat32WriteProbe.HC
FAT_READONLY_ISO := $(BUILD)/fat32-readonly-test.iso
FAT_READONLY_PROBE := Linux/Fixtures/Fat32ReadOnlyProbe.HC
FAT_FORMAT_ISO := $(BUILD)/fat32-format-test.iso
REDSEA_FORMAT_ISO := $(BUILD)/redsea-format-test.iso
REDSEA_FORMAT_PROBE := Linux/Fixtures/RedSeaFormatProbe.HC
FAT_FORMAT_PROBE := Linux/Fixtures/Fat32FormatProbe.HC
ATA_PARTITIONS_ISO := $(BUILD)/ata-partitions-test.iso
ATA_PARTITIONS_PROBE := Linux/Fixtures/AtaPartitionsProbe.HC
ATA_PARTITIONS_PROBE += Linux/Fixtures/DeviceSetupProbe.HC Linux/Fixtures/AtaPartitionLimits.HC
ATA_WHOLE_ISO := $(BUILD)/ata-whole-test.iso
ATA_WHOLE_PROBE := Linux/Fixtures/AtaWholeProbe.HC Linux/Fixtures/AtaFaultProbe.HC Linux/Fixtures/AtaClusterProbe.HC
ATA_WHOLE_PROBE += Linux/Fixtures/AtaWriteEntryProbe.HC Linux/Fixtures/AtaStreamProbe.HC Linux/Fixtures/AtaFinalWrite.HC
ATA_EXT_ISO := $(BUILD)/ata-lba48-test.iso
ATA_EXT_PROBE := Linux/Fixtures/ATANativeMaxProbe.HC Linux/Fixtures/AtaUnits.HC Linux/Fixtures/AtaLBA48Probe.HC
ATA_REPORT_ISO := $(BUILD)/ata-report-test.iso
ATA_REPORT_PROBE := Linux/Fixtures/ATAReportProbe.HC Linux/Fixtures/ATAIdentifyProbe.HC \
	Linux/Fixtures/ATAMountSlots.HC Linux/Fixtures/DriveReplacement.HC Linux/Fixtures/OpticalSetup.HC \
	Linux/Fixtures/ATACapacityProbe.HC Linux/Fixtures/ATACommandProbe.HC \
	Linux/Fixtures/ATAPoll.HC Linux/Fixtures/ATAPITrackProbe.HC Linux/Fixtures/BootDVDProbe.HC \
	Linux/Fixtures/BootRead.HC Linux/Fixtures/BootWrite.HC Linux/Fixtures/OpticalBlocks.HC
DSK_PRT_ISO := $(BUILD)/dsk-prt-test.iso
DSK_PRT_PROBE := Linux/Fixtures/DskPrtProbe.HC
FAT_STREAM_ISO := $(BUILD)/fat32-stream-test.iso
FAT_STREAM_PROBES := $(addprefix Linux/Fixtures/,Fat32StreamProbe.HC Fat32LongStreamProbe.HC)
FAT_TREE_ISO := $(BUILD)/fat32-tree-test.iso
FAT_TREE_PROBE := Linux/Fixtures/Fat32TreeProbe.HC
ATA_TEST_ISO := $(BUILD)/ata-test.iso
ATA_PROBES := Linux/Fixtures/AtaWriteProbe.HC Linux/Fixtures/AtaWriteRejectProbe.HC \
	Linux/Fixtures/AtaRecoveryProbe.HC Linux/Fixtures/AtaRawBlocksProbe.HC Linux/Fixtures/AtaWriteGroups.HC
BREAK_TEST_ISO := $(BUILD)/break-test.iso
BREAK_PROBE := $(addprefix Linux/Fixtures/,BreakProbe.HC DocBreakProbe.HC RemoteBreakProbe.HC)
MATH_TEST_ISO := $(BUILD)/math-test.iso
MATH_PROBE := Linux/Fixtures/MathHelpersProbe.HC
MUSIC_PRECISION_ISO := $(BUILD)/music-precision-test.iso
MUSIC_PRECISION_PROBE := Linux/Fixtures/MusicPrecision.HC
WAVEFORM_PROBE := Linux/Fixtures/WaveformProbe.HC
SND_PROBES := $(addprefix Linux/Fixtures/,SndWaveProbe.HC SndFileProbe.HC SndPhaseProbe.HC SndFileErrors.HC SndMixTime.HC SndRoundingProbe.HC)
SND_WAVE_TEST_ISO := $(BUILD)/snd-wave-test.iso
DOC_PLAIN_TOGGLE_PROBES := $(addprefix Linux/Fixtures/,DocPlainToggleProbe.HC DocFormatKeyProbe.HC \
	DocLineTreeKeyProbe.HC DocPaginationProbe.HC DocWindowKeyProbe.HC DocDeleteKeyProbe.HC DocCursorNodeProbe.HC DocInsertNodeProbe.HC DocSpecialTextProbe.HC DocDataKeyProbe.HC DocFormParityProbe.HC DocFormZeroWidthProbe.HC DocLayoutBoundsProbe.HC)
DOC_PLAIN_TOGGLE_TEST_ISO := $(BUILD)/doc-plain-toggle-test.iso
DOC_RUN_KEY_PROBE := Linux/Fixtures/DocRunKeyProbe.HC
DOC_SAVE_KEY_PROBE := Linux/Fixtures/DocSaveKeyProbe.HC
DOC_RUN_KEY_TEST_ISO := $(BUILD)/doc-run-key-test.iso

DOC_SONG_PROBE := Linux/Fixtures/DocSongProbe.HC Linux/Fixtures/SongTaskFrames.HC
DOC_SONG_TEST_ISO := $(BUILD)/doc-song-test.iso
WAVEFORM_TEST_ISO := $(BUILD)/waveform-test.iso
SOUND_EFFECTS_PROBE := Linux/Fixtures/SoundEffectsProbe.HC Linux/Fixtures/ScrnCastProbe.HC
SOUND_EFFECTS_PROBE += Linux/Fixtures/SoundTaskFrames.HC Linux/Fixtures/PlaybackFrames.HC
SOUND_EFFECTS_TEST_ISO := $(BUILD)/sound-effects-test.iso
SCREEN_CAST_VIDEO_TEST_ISO := $(BUILD)/screencast-video-test.iso
MULTIPROC_PROBES := $(addprefix Linux/Fixtures/,MultiProcProbe.HC MultiProcIPIProbe.HC ProfilerMPProbe.HC PITTimerProbe.HC)
MULTIPROC_PROBES += Linux/Fixtures/MultiProcRestartProbe.HC Linux/Fixtures/MPHashProbe.HC
MULTIPROC_DEMO := Demo/MultiCore/Lock.HC Demo/MultiCore/Interrupts.HC Demo/MultiCore/Primes.HC Demo/MultiCore/MPRadix.HC Demo/MultiCore/MPPrint.HC Demo/MultiCore/MPAdd.HC Demo/MultiCore/Palindrome.HC
ODE_TEMPLATE := Demo/Templates/ODE1.HC
MULTIPROC_TEST_ISO := $(BUILD)/multiproc-test.iso
SPRITE_MESH_PROBE := Linux/Fixtures/SpriteMeshProbe.HC
SPRITE_MESH_TEST_ISO := $(BUILD)/sprite-mesh-test.iso
SPRITE_CURVES_PROBE := Linux/Fixtures/SpriteCurvesProbe.HC Linux/Fixtures/SpriteCurveSourceProbe.HC
SPRITE_CURVES_TEST_ISO := $(BUILD)/sprite-curves-test.iso
SPRITE_TEXT_PROBE := Linux/Fixtures/SpriteTextProbe.HC Linux/Fixtures/GrCompositeProbe.HC
SPRITE_TEXT_TEST_ISO := $(BUILD)/sprite-text-test.iso
SPRITE_GEOMETRY_PROBE := Linux/Fixtures/SpriteGeometryProbe.HC
SPRITE_GEOMETRY_TEST_ISO := $(BUILD)/sprite-geometry-test.iso
SPRITE_EXTENTS_DEMO := Demo/Graphics/Extents.HC
SPRITE_INTERPOLATION_PROBE := Linux/Fixtures/SpriteInterpolationProbe.HC
SPRITE_INTERPOLATION_TEST_ISO := $(BUILD)/sprite-interpolation-test.iso
DOC_SPRITE_HIT_PROBE := Linux/Fixtures/DocSpriteHitProbe.HC
DOC_SPRITE_HIT_TEST_ISO := $(BUILD)/doc-sprite-hit-test.iso
DOC_SPRITE_MESH_PROBE := Linux/Fixtures/DocSpriteMeshProbe.HC
DOC_SPRITE_MESH_TEST_ISO := $(BUILD)/doc-sprite-mesh-test.iso
GRAB_MOUSE_PROBE := Linux/Fixtures/GrabMouseProbe.HC
GRAB_MOUSE_TEST_ISO := $(BUILD)/grab-mouse-test.iso
SPRITE_CODE_DEMO := Demo/Graphics/SpriteText.HC
SPRITE_CODE_PROBE := Linux/Fixtures/SpriteCodeProbe.HC
SPRITE_PARSE_PROBE := Linux/Fixtures/SpriteParseProbe.HC
SPRITE_EDIT_PROBE := Linux/Fixtures/SpriteTextEditProbe.HC Linux/Fixtures/SpriteMenuProbe.HC Linux/Fixtures/SpriteBitMapProbe.HC Linux/Fixtures/SpriteMeshEditorProbe.HC
SPRITE_EDIT_PROBE += Linux/Fixtures/SpriteBitMapOpsProbe.HC Linux/Fixtures/SpriteEdDirectProbe.HC
SPRITE_EDIT_PROBE += Linux/Fixtures/SpriteMainDirectProbe.HC Linux/Fixtures/SpriteBitMapCancelProbe.HC
SPRITE_CODE_TEST_ISO := $(BUILD)/sprite-code-test.iso
STRINGS_TEST_ISO := $(BUILD)/strings-test.iso
STRINGS_PROBES := Linux/Fixtures/StrScanProbe.HC Linux/Fixtures/DocScanProbe.HC Linux/Fixtures/StringUtilitiesProbe.HC Linux/Fixtures/StrPrintFlagsProbe.HC \
	Linux/Fixtures/FloatScanProbe.HC Linux/Fixtures/DateScanProbe.HC Linux/Fixtures/StringCompareProbe.HC Linux/Fixtures/WildMatchProbe.HC
STRINGS_PROBES += $(addprefix Linux/Fixtures/,PrintBufProbe.HC SortEntryProbe.HC SortFrames.HC ScanFlagFrames.HC SegEntryProbe.HC)
STRINGS_PROBES += Linux/Fixtures/SegPrintProbe.HC Linux/Fixtures/SegFields.HC Linux/Fixtures/ScanCallers.HC
STARTUP_FIXTURE := Linux/Fixtures/StartOS.HC.Z
STARTUP_DOC := Doc/Start.DD
PCI_DEV_FILE := Misc/PCIDevices.DD
COMPILER_RESOURCE := Compiler/OpCodes.DD
include Adam/MakeAdam.mk
COMPILER_ISO_ARGS = --file-at $(COMPILER_RESOURCE) $(COMPILER_RESOURCE) \
	--file-at Compiler/Compiler.BIN $(COMPILER_MODULE) \
	$(foreach source,$(ADAM_STARTUP_SOURCES),$(call AdamSourceArg,$(source))) \
	$(foreach doc,$(ADAM_STARTUP_DOCS),--compress-at $(doc).Z $(doc)) \
	--compress-at $(GOD_VOCAB).Z $(GOD_VOCAB)
MODULE_PROBE := Linux/Fixtures/LoadProbe.BIN
MODULE_CALLER := Linux/Fixtures/LoadCaller.BIN
RUNTIME_PROBE := Linux/Fixtures/RuntimeProbe.BIN
FILE_READ_PROBE := Linux/Fixtures/FileReadProbe.BIN
FILE_WRITE_PROBE := Linux/Fixtures/FileWriteProbe.BIN
EXCEPT_PROBE := Linux/Fixtures/ExceptProbe.BIN
FORMAT_PROBE := Linux/Fixtures/FormatProbe.BIN
HASH_CALLER := Linux/Fixtures/HashCaller.BIN
HASH_PROBE := Linux/Fixtures/HashProbe.BIN
DOC_PROBE := Linux/Fixtures/DocProbe.BIN
COMPILER_RUNTIME_PROBE := Linux/Fixtures/CompilerRuntimeProbe.BIN
LEX_PROBES := $(addprefix Linux/Fixtures/,LexProbe.HC LexDirectives.HC LexInput.HC LexNested.HH ExpressionProbe.HC FunctionProbe.HC)
DOC_SOURCE_PROBES := $(addprefix Linux/Fixtures/,TextDemo.HC SpritePlot.HC MemSetProbe.HC DocShowFlagsProbe.HC)
PRINT_SOURCE_PROBES := $(addprefix Linux/Fixtures/,Print.HC PrintSourceProbe.HC)
STREAM_PROBES := $(addprefix Linux/Fixtures/,StreamProbe.HC StreamNested.HC)
MEMORY_PROBES := $(addprefix Linux/Fixtures/,MemoryProbe.HC SubIntAccess.HC AggregateProbe.HC CompoundProbe.HC)
ISO_PROBE := Linux/Fixtures/RedSeaISOProbe.HC
CMP_PROBES := $(addprefix Linux/Fixtures/,CmpProbeRunner.HC CmpProbe.PRJ CmpProbe.HH CmpInvalid.HC AssertWarningProbe.HC \
	ImportCaller.HC ImportProvider.HC ImportBuild.HC ImportExtern.HC ImportLate.HC \
	AsmBuild.HC AsmProbe.HC DivByHand.HC AsmHelloWorld.HC MulByHand.HC PutDec.HC \
	AsmAndC3.HC InlineAsmProbe.HC GotoProbe.HC InlineAsmAOT.HC GotoAOT.HC \
	NullCase.HC SubSwitch.HC SwitchProbe.HC SwitchBuild.HC OpcodeProbe.HC \
	FixedAsm.HC FixedImage.HC AsmBranchProbe.HC AsmBranchImport.HC BuzzFizz.HC \
	AsmListingProbe.HC AsmListingScope.HC SchedulerProbe.HC JobProbe.HC SoundProbe.HC SoundRecord.HC AUProbe.HC MusicProbe.HC \
	KeyboardProbe.HC MsgLoop.HC MouseProbe.HC MouseOverlapProbe.HC WinDerivedPassProbe.HC WinInputCycleProbe.HC PaletteProbe.HC DCProbe.HC BitmapDiffProbe.HC CaptureProbe.HC RasterProbe.HC Blot3Probe.HC DepthSpansProbe.HC MatrixProbe.HC PenProbe.HC ArrowProbe.HC ArcProbe.HC SplineProbe.HC TaskSettingsProbe.HC WinScrollProbe.HC ScrollControlsProbe.HC DocRefreshProbe.HC ViewAnglesProbe.HC MenuProbe.HC MenuProbe.DD Lines.HC \
	ScreenProbe.HC FontTextProbe.HC PromptProbe.HC DateOffsetProbe.HC CursorProbe.HC CursorExcept.HC Grid.HC FunctionPtrProbe.HC VariadicProbe.HC VariadicPtrProbe.HC DocFrame.HC DocButton.HC DocCallback.HC TryProbe.HC Exceptions.HC DirectoryProbe.HC DirContextProbe.HC FileStreamProbe.HC FileCopyProbe.HC FileOperationsProbe.HC DocBinLinkProbe.HC SpriteProbe.HC MemberMetaProbe.HC LastClassProbe.HC)
include Linux/MakeDemoAssets.mk
DOC_BIN_LINK := Linux/Fixtures/DocBinLink.DD
QUEUE_PROBE := Linux/Fixtures/QueueProbe.HC
TIME_CLOCK_PROBE := Linux/Fixtures/TimeClockProbe.HC Linux/Fixtures/TimeClockInputProbe.HC
STARTUP_TEST_ISO := $(BUILD)/unholyos-startup-test.iso
COMPILER_WARNING_PROBES := Linux/Fixtures/CompilerWarningProbe.HC \
	Linux/Fixtures/ForwardTypeWarningProbe.HC Linux/Fixtures/HeaderWarningProbe.HC \
	Linux/Fixtures/LocalWarningProbe.HC Linux/Fixtures/ParserWarningProbe.HC \
	Linux/Fixtures/ParserCallerProbe.HC Linux/Fixtures/LabelCallerProbe.HC \
	Linux/Fixtures/AssemblerCallerProbe.HC
COMPILER_WARNING_TEST_ISO := $(BUILD)/compiler-warning-test.iso
MEMORY_DUMP_PROBE := Linux/Fixtures/MemoryDumpProbe.HC
MEMORY_DUMP_TEST_ISO := $(BUILD)/memory-dump-test.iso
AOT_DATA_HEAP_PROBES := Linux/Fixtures/HeapGlobals.PRJ Linux/Fixtures/HeapGlobalsInvalid.PRJ \
	Linux/Fixtures/HeapStaticInit.PRJ Linux/Fixtures/AOTZeroGlobalBuild.HC \
	Linux/Fixtures/AOTZeroGlobalProbe.HC Linux/Fixtures/AOTZeroGlobal.PRJ
AOT_DATA_HEAP_TEST_ISO := $(BUILD)/aot-data-heap-test.iso
BIT_FIELD_PROBE := Linux/Fixtures/BitFieldProbe.HC
BIT_FIELD_TEST_ISO := $(BUILD)/bit-field-test.iso
EXTERN_IMPORT_PROBES := $(addprefix Linux/Fixtures/,ExternImportOption.PRJ ExternImportOptionInvalid.HC \
	AOTLocalExternBuild.HC AOTLocalExternProbe.HC AOTRuntimeExternProbe.HC)
EXTERN_IMPORT_TEST_ISO := $(BUILD)/extern-import-test.iso

include Linux/MakeBootMedia.mk

.PHONY: all run test test-host-modules test-native-imports test-late-imports test-load-api test-load-pass2 test-compiler-defines test-string-defines test-system-defines test-color-conversions test-format-missing-args test-internal-types test-class-records
.PHONY: test-function-records
all: $(ISO)

.PHONY: ci-prepare
ci-prepare: $(BOOT_TEST) $(ISO) $(TEST_ISO) $(STARTUP_TEST_ISO) $(TEST_PLAN)

BOOT_CASES := $(addprefix test-boot-case-,480 512 3072 4608 no-hpet secondary-slave q35)
STARTUP_BOOT_TESTS := test-boot-startup-512 test-boot-startup-3072 test-boot-startup-4608
DEMO_BOOT_TESTS := test-demo-tic-tac-toe test-demo-screen-capture test-demo-spline test-demo-blot
GRAPHICS_FAILURE_TESTS := $(addprefix test-compiler-failures-adam-graphics-,init sprites editor)
COMPILER_FAILURE_TESTS := $(addprefix test-compiler-failures-,module opcodes adam-core desktop) $(GRAPHICS_FAILURE_TESTS)

# Start the longest boot and desktop tests before the smaller probes.
test: $(STARTUP_BOOT_TESTS) $(BOOT_CASES) test-boot-database test-boot-database-persistent \
	$(DEMO_BOOT_TESTS) test-boot-graphics test-boot-music $(COMPILER_FAILURE_TESTS) \
	test-boot-storage test-boot-tools test-break

$(LOADER) $(LOADER).template: Adam/Opt/Boot/BootDVD.asm Kernel/KernelA.inc
	mkdir -p $(@D)
	$(NASM) $(if $(filter %.template,$@),-DBDVD_TEMPLATE) -f bin -o $@ $<

$(HDD_LOADERS): $(BUILD)/%.BIN: %.asm Kernel/KernelA.inc
	mkdir -p $(@D)
	$(NASM) $(AHCI_ASM) -f bin -o $@ $<

$(BUILD)/Adam/Opt/Boot/DskISORedSea.asm.o: NASMFLAGS += -D'BDVD_FILE="$(LOADER).template"'
$(BUILD)/Adam/Opt/Boot/DskISORedSea.asm.o: $(LOADER).template

MHD_TEMPLATES := $(addsuffix .template,$(wordlist 1,2,$(HDD_LOADERS)))
$(MHD_TEMPLATES): $(BUILD)/%.BIN.template: %.asm Kernel/KernelA.inc
	mkdir -p $(@D)
	$(NASM) $(AHCI_ASM) -DBOOT_TEMPLATE -f bin -o $@ $<

$(BUILD)/Adam/Opt/Boot/BootMHDIns.asm.o: NASMFLAGS += -D'BMHD_FILE="$(word 1,$(MHD_TEMPLATES))"' \
	-D'BMHD2_FILE="$(word 2,$(MHD_TEMPLATES))"'
$(BUILD)/Adam/Opt/Boot/BootMHDIns.asm.o: $(MHD_TEMPLATES)

$(BUILD)/Adam/Opt/Boot/BootHDIns.asm.o: NASMFLAGS += -D'BHD_FILE="$(BUILD)/Adam/Opt/Boot/BootHD.BIN"'
$(BUILD)/Adam/Opt/Boot/BootHDIns.asm.o: $(word 3,$(HDD_LOADERS))

$(BUILD)/Kernel/KStart16.asm.o $(BUILD)/Kernel/KStart32.asm.o: Kernel/KCfg.inc
$(BUILD)/Kernel/KStart16.asm.o $(BUILD)/Kernel/KStart32.asm.o: NASMFLAGS += $(KCFG_NASMFLAGS) $(AHCI_ASM)

$(BUILD)/Kernel/KStart32HD.asm.o: Kernel/KStart32.asm Kernel/KernelA.inc Kernel/KCfg.inc
	mkdir -p $(@D)
	$(NASM) $(HEAP_DEBUG_FLAGS) -D'KCFG_BOOT_DRV_LET="$(HDD_BOOT_LETTER)"' \
		-D'KCFG_FIRST_HD_DRV_LET="$(HDD_BOOT_LETTER)"' $(HDD_KCFG_NASMFLAGS) -f elf64 -o $@ $<

$(BUILD)/Kernel/KernelHD.elf: $(subst $(BUILD)/Kernel/KStart32.asm.o,$(BUILD)/Kernel/KStart32HD.asm.o,$(ASM_OBJ)) $(CXX_OBJ)
$(BUILD)/Linux/KernelHDTest.elf: $(subst $(BUILD)/Kernel/KStart32.asm.o,$(BUILD)/Kernel/KStart32HD.asm.o,$(TEST_ASM_OBJ)) $(TEST_CXX_OBJ)

$(BUILD)/Linux/KernelCfgExplicitTest.asm.o: KCFG_TEST_DVD := -DKCFG_BOOT_DVD_BASE0=0x170 -DKCFG_DONT_PROBE=1
$(BUILD)/Linux/KernelCfgTest.asm.o $(BUILD)/Linux/KernelCfgExplicitTest.asm.o: Kernel/KStart32.asm Kernel/KernelA.inc Kernel/KCfg.inc
	mkdir -p $(@D)
	$(NASM) $(HEAP_DEBUG_FLAGS) -DKCFG_MEM_INIT=0xA5 -DKCFG_HEAP_INIT=0 -DKCFG_VAR_INIT=-1 \
		-DKCFG_BOOT_DRV_LET=85 -DKCFG_FIRST_HD_DRV_LET=68 -DKCFG_MOUNT_PRIMARY_HD=0 \
		-DKCFG_FIRST_DVD_DRV_LET=85 -DKCFG_MOUNT_IDE_AUTO=1 $(KCFG_TEST_DVD) \
		-D'KCFG_HOME_DIR="::/Account"' -DKCFG_CACHE_MIN=32768 -DKCFG_CACHE_MAX=32768 \
		-DKCFG_CACHE_LIMIT=0x100000000 -f elf64 -o $@ $<

$(BUILD)/Linux/TestKernelCfg: Linux/TestKernelCfg.cpp Kernel/KCfg.UHPP $(BUILD)/Linux/KernelCfgTest.asm.o
	$(HOSTCXX) $(HOSTCXXFLAGS) -no-pie -Wl,--gc-sections -o $@ $< $(BUILD)/Linux/KernelCfgTest.asm.o

.PHONY: test-kernel-cfg
test-kernel-cfg: $(BUILD)/Linux/TestKernelCfg
	$<

test: test-kernel-cfg

KCFG_BOOT_MEDIA := $(LOADER) $(ISO_TOOL) $(STARTUP_DOC) Linux/Fixtures/KernelCfgProbe.HC $(COMPILER_MODULE) $(COMPILER_RESOURCE) $(ADAM_STARTUP_SOURCES) $(ADAM_STARTUP_DOCS) $(GOD_VOCAB) Adam/MakeAdam.mk $(BOOT_PROBE_LISTS) $(BOOT_PROBE_FILES) Linux/MakeBootMedia.mk
$(BUILD)/kernel-cfg-test.iso: $(TEST_KERNEL) $(KCFG_BOOT_MEDIA)
$(BUILD)/kernel-cfg-ide-test.iso: $(BUILD)/Kernel/KernelCfgTest.BIN.C $(KCFG_BOOT_MEDIA)
$(BUILD)/kernel-cfg-explicit-ide-test.iso: $(BUILD)/Kernel/KernelCfgExplicitTest.BIN.C $(KCFG_BOOT_MEDIA)
$(BUILD)/kernel-cfg-test.iso $(BUILD)/kernel-cfg-ide-test.iso $(BUILD)/kernel-cfg-explicit-ide-test.iso:
	$(ISO_TOOL) $(LOADER) $< $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --dir Account --file Linux/Fixtures/KernelCfgProbe.HC

$(BUILD)/Kernel/KernelCfgTest.elf: $(subst $(BUILD)/Kernel/KStart32.asm.o,$(BUILD)/Linux/KernelCfgTest.asm.o,$(TEST_ASM_OBJ))
$(BUILD)/Kernel/KernelCfgExplicitTest.elf: $(subst $(BUILD)/Kernel/KStart32.asm.o,$(BUILD)/Linux/KernelCfgExplicitTest.asm.o,$(TEST_ASM_OBJ))
$(BUILD)/Kernel/KernelCfgTest.elf $(BUILD)/Kernel/KernelCfgExplicitTest.elf: $(TEST_CXX_OBJ) Kernel/Kernel.ld $(KERNEL_SOURCE_LISTS) $(ADAM_SOURCE_LISTS) $(BIN_TOOL) Linux/MakeBootMedia.mk
	$(LINK_KERNEL)

$(BUILD)/Kernel/KernelCfgTest.BIN.C $(BUILD)/Kernel/KernelCfgExplicitTest.BIN.C: $(BUILD)/Kernel/%.BIN.C: $(BUILD)/Kernel/%.elf
	$(BIN_TOOL) --kernel-image $< $@

KCFG_TEST_PROFILE ?= default
KCFG_TEST_MEMORY ?= 512
.PHONY: test-kernel-cfg-boot
test-kernel-cfg-boot: $(BUILD)/kernel-cfg-test.iso $(FAT_WRITE_DISK) $(BOOT_TEST)
	$(BOOT_TEST) --kernel-cfg "$(QEMU)" $(BUILD)/kernel-cfg-test.iso $(FAT_WRITE_DISK) \
		$(KCFG_TEST_PROFILE) $(KCFG_TEST_MEMORY) $(BUILD)/kernel-cfg-$(KCFG_TEST_MEMORY)

.PHONY: test-kernel-cfg-ide
test-kernel-cfg-ide: $(BUILD)/kernel-cfg-ide-test.iso $(FAT_WRITE_DISK) $(BOOT_TEST)
	$(BOOT_TEST) --kernel-cfg "$(QEMU)" $< $(FAT_WRITE_DISK) ide-auto 512 $(BUILD)/kernel-cfg-ide

.PHONY: test-kernel-cfg-explicit-ide
test-kernel-cfg-explicit-ide: $(BUILD)/kernel-cfg-explicit-ide-test.iso $(FAT_WRITE_DISK) $(BOOT_TEST)
	$(BOOT_TEST) --kernel-cfg "$(QEMU)" $< $(FAT_WRITE_DISK) ide-explicit 512 $(BUILD)/kernel-cfg-ide-explicit

test: test-kernel-cfg-ide test-kernel-cfg-explicit-ide

include Adam/MakeAdamAsm.mk

# CompilerB.HH externs already advertise R9 as scratch.
$(BUILD)/Compiler/%.asm.o: private NASMFLAGS += -DHC_CLOBBER_R9
$(filter-out $(ADAM_KERNEL_ASM),$(TEST_ASM_OBJ)) $(COMPILER_ASM_OBJ): $(BUILD)/%.asm.o: %.asm Kernel/KernelA.inc Makefile
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -g -F dwarf -f elf64 -o $@ $<

# Keep walkable frames for task switches, AutoComplete exceptions and image mount errors.
$(BUILD)/Kernel/Job.o $(BUILD)/Adam/AutoComplete/ACInit.o: private KERNEL_CXXFLAGS += -fno-omit-frame-pointer
# Spawn must leave its return PC in SpawnQue's frame in both kernels.
$(BUILD)/Kernel/KTask.o $(BUILD)/Kernel/MultiProc.o $(BUILD)/Linux/KernelTest/Kernel/MultiProc.o \
$(BUILD)/Kernel/BlkDev/DskAddDev.o $(BUILD)/Linux/KernelTest/Kernel/BlkDev/DskAddDev.o \
$(BUILD)/Kernel/BlkDev/DskBlkDev.o: private KERNEL_CXXFLAGS += \
	-fno-omit-frame-pointer -fno-optimize-sibling-calls

$(CXX_OBJ): $(BUILD)/%.o: %.UCPP Makefile
$(TEST_PROBE_OBJ): $(BUILD)/%.o: %.cpp Makefile
$(CXX_OBJ) $(TEST_PROBE_OBJ):
	mkdir -p $(@D)
	$(CXX) $(KERNEL_CXXFLAGS) -ffunction-sections -fdata-sections $(GUEST_DEBUG) -c -o $@ $<

$(TEST_STARTUP_OBJ): $(BUILD)/Linux/KernelTest/%.o: %.UCPP Makefile
	mkdir -p $(@D)
	$(CXX) $(KERNEL_CXXFLAGS) -ffunction-sections -fdata-sections $(GUEST_DEBUG) -DUNHOLYOS_BOOT_TESTS -c -o $@ $<

$(BUILD)/Adam/ABlkDev/Mount.o: private CXXFLAGS += -fno-omit-frame-pointer -fno-optimize-sibling-calls
$(COMPILER_CXX_OBJ): $(BUILD)/%.o: %.UCPP Makefile
	mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(GUEST_DEBUG) -fPIC -fcf-protection=none -c -o $@ $<

$(COMPILER_OBJECT): $(COMPILER_CXX_OBJ) $(COMPILER_ASM_OBJ) $(KERNEL_SOURCE_LISTS) $(ADAM_SOURCE_LISTS)
	$(LD) -m elf_x86_64 -r --no-relax --force-group-allocation -o $@ $(filter %.o,$^)

$(COMPILER_MODULE): $(COMPILER_OBJECT) $(COMPILER_BINDINGS) $(BIN_TOOL)
	$(BIN_TOOL) $(COMPILER_OBJECT) $(COMPILER_BINDINGS) $@

$(BUILD)/Kernel/Kernel.elf: $(ASM_OBJ) $(CXX_OBJ)
$(BUILD)/Linux/KernelTest.elf: $(subst $(BUILD)/Kernel/KStart32.asm.o,$(BUILD)/Linux/KStart32Test.asm.o,$(TEST_ASM_OBJ)) $(TEST_CXX_OBJ)
$(BUILD)/Kernel/Kernel.elf $(BUILD)/Kernel/KernelHD.elf \
$(BUILD)/Linux/KernelTest.elf $(BUILD)/Linux/KernelHDTest.elf: Kernel/Kernel.ld $(KERNEL_SOURCE_LISTS) $(ADAM_SOURCE_LISTS) $(BIN_TOOL) Linux/MakeBootMedia.mk
	mkdir -p $(@D)
	$(LINK_KERNEL)

$(KERNEL): $(BUILD)/Kernel/Kernel.elf
$(TEST_KERNEL): $(BUILD)/Linux/KernelTest.elf
$(HDD_KERNEL): $(BUILD)/Kernel/KernelHD.elf
$(HDD_TEST_KERNEL): $(BUILD)/Linux/KernelHDTest.elf
$(KERNEL) $(TEST_KERNEL) $(HDD_KERNEL) $(HDD_TEST_KERNEL):
	mkdir -p $(@D)
	$(BIN_TOOL) --kernel-image $< $@

include Linux/MakeBootstrap.mk
include Linux/MakeTestBoot.mk

include Linux/MakeBootTools.mk

$(OPT_PASS_TEST): Linux/Fixtures/OptPass012Probe.cpp Compiler/OptPass012.UCPP Compiler/CompilerA.UHPP Compiler/CompilerB.UHPP Kernel/KernelB.UHPP $(KERNEL_A_HEADERS) $(BUILD)/Kernel/KMathA.asm.o
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -ffunction-sections -fdata-sections -Wl,--gc-sections -o $@ -x c++ $(filter %.cpp %.UCPP,$^) -x none $(filter %.o,$^)

.PHONY: test-opt-pass012
test-opt-pass012: $(OPT_PASS_TEST)
	$(OPT_PASS_TEST)

OPT_REG_SOURCES := Compiler/CInit.UCPP Compiler/OptPass3.UCPP Compiler/OptPass4.UCPP Compiler/OptLib.UCPP Kernel/QSort.UCPP \
	Linux/Fixtures/OptMemory.cpp Compiler/CompilerA.UHPP Compiler/CompilerB.UHPP Kernel/KernelB.UHPP $(KERNEL_A_HEADERS)

$(OPT_PASS3_TEST): Linux/Fixtures/OptPass3Probe.cpp $(OPT_REG_SOURCES)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -ffunction-sections -fdata-sections -Wl,--gc-sections -o $@ -x c++ $(filter %.cpp %.UCPP,$^)

.PHONY: test-opt-pass3
test-opt-pass3: $(OPT_PASS3_TEST)
	$(OPT_PASS3_TEST)

$(OPERAND_LOWERING_TEST): Linux/Fixtures/OperandLoweringProbe.cpp Compiler/BackLib.UCPP Compiler/OptPass5.UCPP Compiler/OptPass4.UCPP Compiler/CompilerA.UHPP Compiler/CompilerB.UHPP $(KERNEL_A_HEADERS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -ffunction-sections -fdata-sections -Wl,--gc-sections -o $@ -x c++ $(filter %.cpp %.UCPP,$^)

.PHONY: test-operand-lowering
test-operand-lowering: $(OPERAND_LOWERING_TEST)
	$(OPERAND_LOWERING_TEST)

$(OPT_PASS6_TEST): Linux/Fixtures/OptPass6Probe.cpp Compiler/OptPass6.UCPP Compiler/BackLib.UCPP $(OPT_REG_SOURCES)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -ffunction-sections -fdata-sections -Wl,--gc-sections -o $@ -x c++ $(filter %.cpp %.UCPP,$^)

.PHONY: test-opt-pass6
test-opt-pass6: $(OPT_PASS6_TEST)
	$(OPT_PASS6_TEST)

test: test-opt-pass6

$(BRANCH_LAYOUT_TEST): Linux/Fixtures/BranchLayoutProbe.cpp Compiler/OptPass789A.UCPP Compiler/CompilerA.UHPP Compiler/CompilerB.UHPP $(KERNEL_A_HEADERS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -ffunction-sections -fdata-sections -Wl,--gc-sections -o $@ -x c++ $(filter %.cpp %.UCPP,$^)

.PHONY: test-branch-layout
test-branch-layout: $(BRANCH_LAYOUT_TEST)
	$(BRANCH_LAYOUT_TEST)

test: test-branch-layout

$(KERNEL_MAP): $(BUILD)/Kernel/Kernel.elf $(BIN_TOOL)
$(TEST_KERNEL_MAP): $(BUILD)/Linux/KernelTest.elf $(BIN_TOOL)
$(HDD_KERNEL_MAP): $(BUILD)/Kernel/KernelHD.elf $(BIN_TOOL)
$(KERNEL_MAP) $(TEST_KERNEL_MAP) $(HDD_KERNEL_MAP): $(REFERENCE_MAPS)
$(KERNEL_MAP) $(TEST_KERNEL_MAP) $(HDD_KERNEL_MAP):
	$(BIN_TOOL) --kernel-map $< $@ $(ADDR2LINE) $(DOC_LINK_SYMBOLS)

$(COMPILER_MAP): $(COMPILER_OBJECT) $(COMPILER_BINDINGS) $(BIN_TOOL) $(REFERENCE_MAPS)
	$(BIN_TOOL) --compiler-map $< $(COMPILER_BINDINGS) $@ $(ADDR2LINE) $(DOC_LINK_SYMBOLS)

$(HOST_MODULE_CPP) $(NATIVE_IMPORT_CPP): $(BUILD)/Linux/Fixtures/%.cpp.o: Linux/Fixtures/%.cpp
	mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -fPIC -fcf-protection=none -c -o $@ $<

$(HOST_MODULE_ASM) $(NATIVE_IMPORT_ASM) $(NATIVE_IMPORT_REFERENCE_OBJECT) $(LATE_IMPORT_CONSUMER_OBJECT) $(LATE_IMPORT_PROVIDER_OBJECT) $(LOAD_API_CONSUMER_OBJECT): $(BUILD)/Linux/Fixtures/%.asm.o: Linux/Fixtures/%.asm
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -f elf64 -o $@ $<

$(BUILD)/Adam/DolDoc/DocPutKey.o $(BUILD)/Adam/DolDoc/DocPutKeyDesc.o: Adam/DolDoc/DocPutKey.UHPP
$(BUILD)/Adam/ABlkDev/FileMgr.o $(BUILD)/Adam/DolDoc/DocPopUpGet.o: Adam/ABlkDev/FileMgr.UHPP
$(BUILD)/Adam/DolDoc/DocPopUp.o $(BUILD)/Adam/DolDoc/DocPopUpGet.o: Adam/DolDoc/DocPopUp.UHPP
$(BUILD)/Adam/ABlkDev/FileMgr.o $(BUILD)/Kernel/BlkDev/DskCDDVDImage.o: Kernel/BlkDev/DskCDDVDImage.UHPP

$(HOST_MODULE_OBJECT): $(HOST_MODULE_CPP) $(HOST_MODULE_ASM)
	$(LD) -m elf_x86_64 -r --no-relax --force-group-allocation -o $@ $^

$(HOST_MODULE): $(HOST_MODULE_OBJECT) $(HOST_MODULE_BINDINGS) $(BIN_TOOL)
	$(BIN_TOOL) $(HOST_MODULE_OBJECT) $(HOST_MODULE_BINDINGS) $@

$(NATIVE_IMPORT_OBJECT): $(NATIVE_IMPORT_CPP) $(NATIVE_IMPORT_ASM)
	$(LD) -m elf_x86_64 -r --no-relax --force-group-allocation -o $@ $^

$(NATIVE_IMPORT): $(NATIVE_IMPORT_OBJECT) $(NATIVE_IMPORT_BINDINGS) $(BIN_TOOL)
	$(BIN_TOOL) $(NATIVE_IMPORT_OBJECT) $(NATIVE_IMPORT_BINDINGS) $@

$(NATIVE_IMPORT_REFERENCE): $(NATIVE_IMPORT_REFERENCE_OBJECT) $(NATIVE_IMPORT_REFERENCE_BINDINGS) $(BIN_TOOL)
	$(BIN_TOOL) $(NATIVE_IMPORT_REFERENCE_OBJECT) $(NATIVE_IMPORT_REFERENCE_BINDINGS) $@

$(LATE_IMPORT_CONSUMER): $(LATE_IMPORT_CONSUMER_OBJECT) Linux/Fixtures/LateImportConsumer.bindings $(BIN_TOOL)
	$(BIN_TOOL) $(LATE_IMPORT_CONSUMER_OBJECT) Linux/Fixtures/LateImportConsumer.bindings $@

$(LATE_IMPORT_PROVIDER): $(LATE_IMPORT_PROVIDER_OBJECT) Linux/Fixtures/LateImportProvider.bindings $(BIN_TOOL)
	$(BIN_TOOL) $(LATE_IMPORT_PROVIDER_OBJECT) Linux/Fixtures/LateImportProvider.bindings $@

$(LOAD_API_CONSUMER): $(LOAD_API_CONSUMER_OBJECT) Linux/Fixtures/LoadApiConsumer.bindings $(BIN_TOOL)
	$(BIN_TOOL) $(LOAD_API_CONSUMER_OBJECT) Linux/Fixtures/LoadApiConsumer.bindings $@

$(FAT_DISK): $(FAT_TOOL)
	$(FAT_TOOL) $@

$(FAT_INVALID_DISK): $(FAT_TOOL)
	$(FAT_TOOL) $@ invalid

$(FAT_WRITE_DISK): $(FAT_TOOL)
	$(FAT_TOOL) $@ writable

$(AC_INSTALL_DISK): $(FAT_TOOL) $(AC_DEFS) $(AC_WORDS)
	$(FAT_TOOL) $@ dictionary $(AC_DEFS) $(AC_WORDS)

$(AC_GEN_DISK): $(FAT_TOOL) $(AC_GEN_INPUT) Linux/Fixtures/ACDictGen.HC
	$(FAT_TOOL) $@ generator $(AC_GEN_INPUT) Linux/Fixtures/ACDictGen.HC

$(TEST_ISO) $(STARTUP_TEST_ISO) $(FAT_TEST_ISO) $(ATA_TEST_ISO) $(FAT_WRITE_ISO) \
$(FAT_FORMAT_ISO) $(FAT_STREAM_ISO) $(FAT_TREE_ISO) $(BREAK_TEST_ISO) \
$(MATH_TEST_ISO) $(MUSIC_PRECISION_ISO) $(WAVEFORM_TEST_ISO) $(SND_WAVE_TEST_ISO) \
$(SOUND_EFFECTS_TEST_ISO) $(FRAME_PTR_TEST_ISO) $(STRINGS_TEST_ISO) \
$(HOST_MODULE_TEST_ISO) $(NATIVE_IMPORT_TEST_ISO) $(LATE_IMPORT_TEST_ISO) $(LOAD_API_TEST_ISO) $(LOAD_PASS2_TEST_ISO) $(COMPILER_DEFINES_TEST_ISO) $(STRING_DEFINES_TEST_ISO) $(SYSTEM_DEFINES_TEST_ISO) $(COLOR_CONVERSIONS_TEST_ISO) $(FORMAT_MISSING_ARGS_TEST_ISO) $(INTERNAL_TYPES_TEST_ISO) $(CLASS_RECORDS_TEST_ISO): $(COMPILER_RESOURCE) $(COMPILER_MODULE)

$(HOST_MODULE_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(HOST_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(HOST_MODULE)

$(NATIVE_IMPORT_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(NATIVE_IMPORT) $(CALL_ABI_PROBE) $(PORT_HASH_ABI_PROBE) $(D3_VECTOR_PROBE) $(KERNEL_FIELD_PROBE) $(BIT_TABLE_PROBE) $(HASH_LIST_PROBES) $(MEMORY_LABEL_PROBE) $(AP_ENTRY_PROBE) $(FILE_WRITE_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(NATIVE_IMPORT) --file $(CALL_ABI_PROBE) --file $(PORT_HASH_ABI_PROBE) --file $(D3_VECTOR_PROBE) --file $(KERNEL_FIELD_PROBE) --file $(BIT_TABLE_PROBE) $(foreach probe,$(HASH_LIST_PROBES),--file $(probe)) --file $(MEMORY_LABEL_PROBE) --file $(AP_ENTRY_PROBE) --file $(FILE_WRITE_PROBE)

$(LATE_IMPORT_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(LATE_IMPORT_CONSUMER) $(LATE_IMPORT_PROVIDER)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(LATE_IMPORT_CONSUMER) --file $(LATE_IMPORT_PROVIDER)

$(LOAD_API_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(LOAD_API_CONSUMER) $(LATE_IMPORT_PROVIDER) $(LOAD_API_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(LOAD_API_CONSUMER) --file $(LATE_IMPORT_PROVIDER) --file $(LOAD_API_PROBE)

$(LOAD_PASS2_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(LATE_IMPORT_CONSUMER) $(LATE_IMPORT_PROVIDER) $(LOAD_PASS2_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(LATE_IMPORT_CONSUMER) --file $(LATE_IMPORT_PROVIDER) --file $(LOAD_PASS2_PROBE)

$(COMPILER_DEFINES_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(COMPILER_DEFINES_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(COMPILER_DEFINES_PROBE)

$(STRING_DEFINES_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(STRING_DEFINES_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(STRING_DEFINES_PROBE)

$(SYSTEM_DEFINES_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(SYSTEM_DEFINES_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(SYSTEM_DEFINES_PROBE))

$(COLOR_CONVERSIONS_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(COLOR_CONVERSIONS_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(COLOR_CONVERSIONS_PROBE)

$(FORMAT_MISSING_ARGS_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(FORMAT_MISSING_ARGS_PROBES)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(FORMAT_MISSING_ARGS_PROBES))

$(INTERNAL_TYPES_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(INTERNAL_TYPES_PROBE) $(FILE_WRITE_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(INTERNAL_TYPES_PROBE) --file $(FILE_WRITE_PROBE)

CLASS_RECORDS_PROBES := $(CLASS_RECORDS_PROBE) Linux/Fixtures/ClassOffsetProbe.HC Linux/Fixtures/ZeroSizeMemberProbe.HC \
	Linux/Fixtures/ClassLocationProbe.HC Linux/Fixtures/WallPaperStatsProbe.HC \
	Linux/Fixtures/HeapHelpersProbe.HC Linux/Fixtures/ButtonControlsProbe.HC \
	Linux/Fixtures/ClassDeclProbe.HC Linux/Fixtures/ClassDeclModuleProbe.HC \
	Linux/Fixtures/ClassScalarWidthsProbe.HC Linux/Fixtures/ClassScalarModuleProbe.HC \
	Linux/Fixtures/ClassReturnProbe.HC Linux/Fixtures/ClassReturnModuleProbe.HC
$(CLASS_RECORDS_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(CLASS_RECORDS_PROBES)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(CLASS_RECORDS_PROBES))

FUNCTION_RECORDS_EXTRA_PROBES := $(addprefix Linux/Fixtures/,MemberListProbe.HC LexStreamProbe.HC PrsLibProbe.HC AOTBlocksProbe.HC AsmResolveProbe.HC AsmOperandProbe.HC AsmInstProbe.HC AsmInitProbe.HC CompilerHeapProbe.HC AsmHeapProbe.HC OptLibProbe.HC OptBrProbe.HC CmpJoinProbe.HC BackLibProbe.HC BackMovProbe.HC TraceRecordsProbe.HC OptStackProbe.HC OptRegsProbe.HC OptAddrProbe.HC OptTreeProbe.HC OptFlowProbe.HC BackMulProbe.HC BackAddProbe.HC BackTplProbe.HC BackFpProbe.HC BackEquProbe.HC BackBrProbe.HC BackLogicProbe.HC BackJumpProbe.HC BackQueProbe.HC BackMaskProbe.HC BackCaseProbe.HC OptEmitProbe.HC OptCodeProbe.HC OptPatchProbe.HC PrsExprProbe.HC PrsDeclProbe.HC PrsInitProbe.HC PrsCallProbe.HC PrsFlowProbe.HC PrsCasesProbe.HC PrsGlblProbe.HC PrsGuardProbe.HC PrsBlockProbe.HC PrsInlineProbe.HC PrsBufProbe.HC PrsLinkProbe.HC PrsUnitProbe.HC PrsRecoverProbe.HC PrsExecProbe.HC PrsEvalProbe.HC AsmFixProbe.HC FunctionPtrCastProbe.HC \
	FunctionPtrCastRejectProbe.HC) $(COMPILER_TERMINAL_EXTRA)
FUNCTION_RECORDS_EXTRA_PROBES += Linux/Fixtures/AsmAbortProbe.HC Linux/Fixtures/SwitchRangeProbe.HC
FUNCTION_RECORDS_EXTRA_PROBES += Linux/Fixtures/PrsAbortProbe.HC
FUNCTION_RECORDS_EXTRA_PROBES += Linux/Fixtures/SwitchAbortProbe.HC Linux/Fixtures/CatchReturnProbe.HC
$(FUNCTION_RECORDS_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(COMPILER_RESOURCE) $(COMPILER_MODULE) \
		$(FUNCTION_RECORDS_PROBE) $(FUNCTION_RECORD_LAYOUT_PROBE) $(PARAMETER_SEPARATOR_PROBE) \
		$(VAR_INIT_STRING_PROBE) $(VAR_INIT_RUNTIME_PROBE) $(FILE_WRITE_PROBE) $(ARRAY_CAST_PROBE) $(MIXED_CHAIN_PROBE) $(TOP_STMT_PROBE) $(FUNCTION_RECORDS_EXTRA_PROBES)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home \
		--file $(FUNCTION_RECORDS_PROBE) --file $(FUNCTION_RECORD_LAYOUT_PROBE) --file $(PARAMETER_SEPARATOR_PROBE) \
		--file $(VAR_INIT_STRING_PROBE) --file $(VAR_INIT_RUNTIME_PROBE) --file $(FILE_WRITE_PROBE) \
		--file $(ARRAY_CAST_PROBE) --file $(MIXED_CHAIN_PROBE) --file $(TOP_STMT_PROBE) $(addprefix --file ,$(FUNCTION_RECORDS_EXTRA_PROBES))

$(LIST_UTILITIES_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(LIST_UTILITIES_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(LIST_UTILITIES_PROBE)

include Linux/MakeStorageTests.mk

$(FILE_BMP_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(FILE_BMP_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(FILE_BMP_PROBES))

$(FILE_DIFF_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(FILE_DIFF_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(FILE_DIFF_PROBE))

$(DOC_CALLBACKS_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(DOC_CALLBACKS_PROBE) $(TASK_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE) Doc/EdPullDown.DD
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --compress-at Doc/EdPullDown.DD.Z Doc/EdPullDown.DD $(addprefix --file ,$(DOC_CALLBACKS_PROBE) $(TASK_PROBES)) \
		$(foreach src,$(DOC_TERM_SOURCES),--compress-at Doc/Source/$(src).Z $(DOC_LINK_ROOT)$(src))

$(CLUSTER_ENTRY_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(CLUSTER_ENTRY_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(CLUSTER_ENTRY_PROBES))

$(FAT_CLUSTER_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(FAT_CLUSTER_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(FAT_CLUSTER_PROBES))

$(DISK_CHECK_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(DISK_CHECK_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(DISK_CHECK_PROBES))

$(DISK_CACHE_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(DISK_CACHE_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(DISK_CACHE_PROBES))

$(FAT_SECTOR_CACHE_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(FAT_SECTOR_CACHE_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(FAT_SECTOR_CACHE_PROBE))

$(STORAGE_LIFECYCLE_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(STORAGE_LIFECYCLE_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(STORAGE_LIFECYCLE_PROBE))

$(FILE_BACKED_REDSEA_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(FILE_BACKED_REDSEA_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(FILE_BACKED_REDSEA_PROBES))

$(OPTIMIZER_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(OPTIMIZER_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(OPTIMIZER_PROBE)

$(OPTIMIZER_AOT_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(OPTIMIZER_PROBE) $(OPTIMIZER_AOT_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(OPTIMIZER_PROBE) --file $(OPTIMIZER_AOT_PROBE)

$(REGISTER_ALLOCATION_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(REGISTER_ALLOCATION_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(REGISTER_ALLOCATION_PROBES))

$(REGISTER_ALLOCATION_AOT_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(REGISTER_ALLOCATION_COMMON) $(REGISTER_ALLOCATION_AOT_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(REGISTER_ALLOCATION_COMMON) $(REGISTER_ALLOCATION_AOT_PROBES))

$(ADDRESS_FOLD_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(ADDRESS_FOLD_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(ADDRESS_FOLD_PROBES))

$(ADDRESS_FOLD_AOT_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(ADDRESS_FOLD_SHARED) $(ADDRESS_FOLD_AOT_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(ADDRESS_FOLD_SHARED) $(ADDRESS_FOLD_AOT_PROBE))

$(BACKEND_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(BACKEND_PROBES) $(STREAM_DOC_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(BACKEND_PROBES) $(STREAM_DOC_PROBES))

BACKEND_AOT_PROBES := $(firstword $(BACKEND_PROBES)) $(BACKEND_AOT_PROBE) $(FLOAT_CONVERT_PROBE) $(FLOAT_CONVERT_AOT_PROBE) $(FLOAT_POOL_PROBE) $(FLOAT_POOL_AOT_PROBE) $(FLOAT_FOLD_PROBE) $(FLOAT_FOLD_AOT_PROBE) $(FLOAT_PROMOTE_PROBE) $(FLOAT_PROMOTE_AOT_PROBE) $(DIV_FAULT_PROBE) $(DIV_FAULT_AOT_PROBE)
BACKEND_AOT_PROBES += $(foreach stem,Intrinsic OperandPair FoldedPair DeltaFlag BitArgument UnaryInput LiteralIntrinsic FloatStack FloatOrder FloatNeg LogicalValue CompareValue DivideValue PointerStore,Linux/Fixtures/$(stem)Probe.HC Linux/Fixtures/$(stem)AOTProbe.HC)
$(BACKEND_AOT_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(BACKEND_AOT_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(BACKEND_AOT_PROBES))

$(ADAM_MATH_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(ADAM_MATH_SOURCE) $(ADAM_MATH_PROBE) Linux/Fixtures/MathEntryProbe.HC $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(ADAM_MATH_PROBE) --file Linux/Fixtures/MathEntryProbe.HC

$(ADAM_MATH_AOT_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(ADAM_MATH_SOURCE) $(ADAM_MATH_PROBE) $(ADAM_MATH_AOT_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(ADAM_MATH_PROBE) --file $(ADAM_MATH_AOT_PROBE)

$(ADAM_MEM_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(ADAM_MEM_SOURCE) $(ADAM_MEM_PROBE) Linux/Fixtures/HeapEntryProbe.HC Linux/Fixtures/HeapFrames.HC $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(ADAM_MEM_PROBE) --file Linux/Fixtures/HeapEntryProbe.HC --file Linux/Fixtures/HeapFrames.HC

$(ADAM_MEM_AOT_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(ADAM_MEM_SOURCE) $(ADAM_MEM_PROBE) $(ADAM_MEM_AOT_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(ADAM_MEM_PROBE) --file $(ADAM_MEM_AOT_PROBE)

$(ADAM_TASK_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(ADAM_MEM_SOURCE) $(ADAM_TASK_SOURCE) $(ADAM_TASK_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(ADAM_TASK_PROBE)

$(ADAM_TASK_AOT_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(ADAM_MEM_SOURCE) $(ADAM_TASK_SOURCE) $(ADAM_TASK_PROBE) $(ADAM_TASK_AOT_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(ADAM_TASK_PROBE) --file $(ADAM_TASK_AOT_PROBE)

$(ADAM_STARTUP_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) Doc/Tips.DD $(ADAM_STARTUP_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --file-at Doc/Tips.DD Doc/Tips.DD --dir Home $(addprefix --file ,$(ADAM_STARTUP_PROBES))

$(ENDIAN_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(ENDIAN_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(ENDIAN_PROBE)

$(DOC_TREE_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(DOC_TREE_PROBE) $(DOC_TREE_AOT_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(DOC_TREE_PROBE) $(DOC_TREE_AOT_PROBE))

$(DOC_FIND_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(DOC_FIND_PROBE) $(DOC_RENUM_ASM_PROBE) $(DOC_CODE_TOOLS_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(DOC_FIND_PROBE)) --file $(DOC_RENUM_ASM_PROBE) $(addprefix --file ,$(DOC_CODE_TOOLS_PROBE))

$(DOC_UNDO_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(DOC_UNDO_PROBE) Linux/Fixtures/DocPage.HC $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(DOC_UNDO_PROBE)) --file Linux/Fixtures/DocPage.HC

$(KEY_MAP_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(KEY_MAP_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(KEY_MAP_PROBE)

$(GOD_INPUT_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(GOD_INPUT_PROBE) $(GOD_HELP) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --file-at $(GOD_HELP) $(GOD_HELP) --dir Home $(addprefix --file ,$(GOD_INPUT_PROBE))

$(GOD_VOCAB_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(GOD_VOCAB_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(GOD_VOCAB_PROBE)

$(GOD_DOODLE_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(GOD_DOODLE_PROBE) $(GOD_HELP) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --file-at $(GOD_HELP) $(GOD_HELP) --dir Home --file $(GOD_DOODLE_PROBE)

VGA_PLANE_PROBES := Linux/Fixtures/VGAPlanes.HC Linux/Fixtures/VGAOverlapProbe.HC \
	Linux/Fixtures/VGAUncachedOverlapProbe.HC Linux/Fixtures/VGAApertureProbe.HC \
	Linux/Fixtures/VGARunsProbe.HC
$(RAW_VGA_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(RAW_VGA_PROBE) $(VGA_PLANE_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(RAW_VGA_PROBE) $(addprefix --file ,$(VGA_PLANE_PROBES))

$(RAW_REPORT_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(RAW_REPORT_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(foreach probe,$(RAW_REPORT_PROBES),--file $(probe))

$(HELP_IDX_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(HELP_IDX_PROBE) Doc/HelpSystem.DD $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --file-at Doc/HelpSystem.DD Doc/HelpSystem.DD --dir Home --file $(HELP_IDX_PROBE)

$(GOD_BIBLE_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(GOD_BIBLE_PROBE) $(BIBLE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --compress-at $(BIBLE).Z $(BIBLE) --dir Home --file $(GOD_BIBLE_PROBE)

$(GOD_SONG_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(GOD_SONG_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(GOD_SONG_PROBE))

$(REGISTRY_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(REGISTRY_PROBE) $(REGISTRY_BOOT) $(REGISTRY_DEMO) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --compress-at Home/Registry.HC.Z $(REGISTRY_BOOT) $(addprefix --file ,$(REGISTRY_PROBE)) --file-at $(REGISTRY_DEMO) $(REGISTRY_DEMO)

$(ONCE_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(ONCE_PROBE) $(ONCE_HOME) $(ONCE_BOOT) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --compress-at Home/Registry.HC.Z $(ONCE_BOOT) --file-at Home/Once.HC $(ONCE_HOME) --file $(ONCE_PROBE)

include Linux/MakeHomeStartup.mk

$(STOCK_ONCE_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) Once.HC Misc/OSInstall.HC Doc/Install.DD $(STARTUP_TIPS) $(HELP_DOCS) $(AC_STANDBY) $(STOCK_TOUR) $(PERSONAL_DOCS) $(INPUT_TRAINING_PROBE) $(FILE_EDITOR_PROBE) $(AC_INDEX_PROBE) $(AC_DICT_PROBE) $(AC_WORDS) $(AC_DEFS) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --compress-at $(AC_STANDBY).Z $(AC_STANDBY) --dir Home --file Once.HC --file $(INPUT_TRAINING_PROBE) --file $(FILE_EDITOR_PROBE) \
		--compress-at ACIndex.TXT.Z $(AC_INDEX_PROBE) --file $(AC_DICT_PROBE) $(AC_DICT_ARGS) $(PERSONAL_DOC_ARGS) \
		--file-at Misc/OSInstall.HC Misc/OSInstall.HC --compress-at Doc/Install.DD.Z Doc/Install.DD \
		$(foreach asset,$(STARTUP_TIPS) $(HELP_DOCS) $(STOCK_TOUR),--file-at $(asset) $(asset))

$(POPUP_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(POPUP_PROBE) $(POPUP_DEMO) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(foreach file,$(POPUP_PROBE),--file $(file)) --file-at $(POPUP_DEMO) $(POPUP_DEMO)

$(INS_REG_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(INS_REG_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(INS_REG_PROBE)

$(STARTUP_EXEC_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(STARTUP_EXEC_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(STARTUP_EXEC_PROBE)

$(DEV_INFO_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(PCI_DEV_FILE) $(DEV_INFO_PROBES) Adam/DevInfo.HC $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --compress-at $(PCI_DEV_FILE).Z $(PCI_DEV_FILE) --file-at Adam/DevInfo.HC Adam/DevInfo.HC --dir Home $(addprefix --file ,$(DEV_INFO_PROBES))

$(CPU_REP_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(CPU_REP_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(CPU_REP_PROBES))

$(UASM_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(UASM_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(UASM_PROBES))

$(UASM_AOT_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(UASM_PROBES) $(UASM_AOT_PROBE) $(ASM16_ABSOLUTE_PROBE) $(ASM_FORWARD_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file Linux/Fixtures/UAsmProbe.HC --file $(ASM_DATA_LIST_PROBE) --file $(ASM_MEMBER_OFFSET_PROBE) --file $(ASM_DIRECTIVE_PROBE) --file $(ASM16_ABSOLUTE_PROBE) --file $(ASM_FORWARD_PROBE) --file $(ASM_FLOAT_PROBE) --file $(ASM_CALL_PROBE) --file $(RIP_ADDRESS_PROBE) --file Linux/Fixtures/CompilerTablesProbe.HC $(addprefix --file ,$(UASM_AOT_PROBE))

$(NESTED_REDSEA_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(NESTED_REDSEA_PROBES) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(NESTED_REDSEA_PROBES))

$(FAT32_IMAGE_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(FAT32_IMAGE_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(FAT32_IMAGE_PROBE)

$(OPTICAL_IMAGE_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(OPTICAL_IMAGE_PROBES) $(FILE_BACKED_REDSEA_TEST_ISO) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(OPTICAL_IMAGE_PROBES)) --file-at Embedded.ISO.C $(FILE_BACKED_REDSEA_TEST_ISO)

$(FAT_WRITE_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(FAT_WRITE_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(FAT_WRITE_PROBE)

$(FAT_READONLY_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(FAT_READONLY_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(FAT_READONLY_PROBE)

$(FAT_FORMAT_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(FAT_FORMAT_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(FAT_FORMAT_PROBE)

$(REDSEA_FORMAT_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(REDSEA_FORMAT_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(REDSEA_FORMAT_PROBE)

.PHONY: test-redsea-format
test-redsea-format: $(BOOT_TEST) $(REDSEA_FORMAT_ISO) $(FAT_WRITE_DISK)
	$(BOOT_TEST) --redsea-format "$(QEMU)" $(REDSEA_FORMAT_ISO) $(FAT_WRITE_DISK) $(BUILD)/redsea-format

test: test-redsea-format

$(ATA_PARTITIONS_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(ATA_PARTITIONS_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(ATA_PARTITIONS_PROBE))

.PHONY: test-ata-partitions
test-ata-partitions: $(BOOT_TEST) $(ATA_PARTITIONS_ISO) $(FAT_WRITE_DISK)
	$(BOOT_TEST) --ata-partitions "$(QEMU)" $(ATA_PARTITIONS_ISO) $(FAT_WRITE_DISK)

test: test-ata-partitions

$(ATA_WHOLE_ISO): $(ATA_WHOLE_PROBE)
$(ATA_EXT_ISO): $(ATA_EXT_PROBE)
$(ATA_WHOLE_ISO) $(ATA_EXT_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(filter $(ATA_WHOLE_PROBE) $(ATA_EXT_PROBE),$^))

.PHONY: test-ata-whole-device
test-ata-whole-device: $(BOOT_TEST) $(ATA_WHOLE_ISO) $(ATA_EXT_ISO)
	$(BOOT_TEST) --ata-whole-device "$(QEMU)" $(ATA_WHOLE_ISO)
	$(BOOT_TEST) --ata-lba48 "$(QEMU)" $(ATA_EXT_ISO)

test: test-ata-whole-device

$(DSK_PRT_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(DSK_PRT_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(DSK_PRT_PROBE)

.PHONY: test-dsk-prt
test-dsk-prt: $(BOOT_TEST) $(DSK_PRT_ISO)
	$(BOOT_TEST) --dsk-prt "$(QEMU)" $(DSK_PRT_ISO)

test: test-dsk-prt

$(ATA_REPORT_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(ATA_REPORT_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(ATA_REPORT_PROBE))

.PHONY: test-ata-report
test-ata-report: $(BOOT_TEST) $(ATA_REPORT_ISO)
	$(BOOT_TEST) --ata-report "$(QEMU)" $(ATA_REPORT_ISO)

test: test-ata-report

.PHONY: test-mount test-mount-whole test-mount-partition
test-mount: test-mount-whole test-mount-partition

test-mount-whole test-mount-partition: $(BOOT_TEST) $(TEST_ISO)
	$(BOOT_TEST) --$(@:test-%=%) "$(QEMU)" $(TEST_ISO)

test: test-mount-whole test-mount-partition

$(FAT_STREAM_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(FAT_STREAM_PROBES)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(FAT_STREAM_PROBES))

$(FAT_TREE_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(FAT_TREE_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(FAT_TREE_PROBE)

$(FAT_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(FAT_PROBES)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(FAT_PROBES))

$(ATA_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(FAT_PROBES) $(ATA_PROBES)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(FAT_PROBES) $(ATA_PROBES))

$(BREAK_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(BREAK_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(BREAK_PROBE))

$(MATH_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(MATH_PROBE) $(FILE_WRITE_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(MATH_PROBE) --file $(FILE_WRITE_PROBE)

include Linux/MakeDocConversion.mk

$(DOC_PLAIN_TOGGLE_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(DOC_PLAIN_TOGGLE_PROBES) Doc/FileMgrPullDown.DD
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file-at Doc/FileMgrPullDown.DD Doc/FileMgrPullDown.DD $(foreach probe,$(DOC_PLAIN_TOGGLE_PROBES),--file $(probe))

$(DOC_RUN_KEY_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(DOC_RUN_KEY_PROBE) $(DOC_SAVE_KEY_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(DOC_RUN_KEY_PROBE) --file $(DOC_SAVE_KEY_PROBE)

$(DOC_SONG_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(DOC_SONG_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(foreach probe,$(DOC_SONG_PROBE),--file $(probe))

$(SOUND_EFFECTS_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(SOUND_EFFECTS_PROBE) $(FILE_WRITE_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home $(foreach probe,$(SOUND_EFFECTS_PROBE),--file $(probe)) --file $(FILE_WRITE_PROBE)

include Linux/MakeScreenCast.mk

$(MULTIPROC_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(ISO_TOOL) $(MULTIPROC_PROBES) Linux/Fixtures/IrqFrame.HC Linux/Fixtures/WinTimingProbe.HC Linux/Fixtures/MPPrintProbe.HC Linux/Fixtures/ODEProbe.HC $(ODE_TEMPLATE) $(MULTIPROC_DEMO)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home $(addprefix --file ,$(MULTIPROC_PROBES)) --file Linux/Fixtures/IrqFrame.HC --file Linux/Fixtures/WinTimingProbe.HC --file Linux/Fixtures/MPPrintProbe.HC --file-at Linux/Fixtures/ODEProbe.HC Linux/Fixtures/ODEProbe.HC --file-at $(ODE_TEMPLATE) $(ODE_TEMPLATE) $(foreach demo,$(MULTIPROC_DEMO),--file-at $(demo) $(demo))

$(SPRITE_MESH_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(ISO_TOOL) $(SPRITE_MESH_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home --file $(SPRITE_MESH_PROBE)

$(SPRITE_CURVES_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(ISO_TOOL) $(SPRITE_CURVES_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home $(addprefix --file ,$(SPRITE_CURVES_PROBE))

$(SPRITE_TEXT_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(ISO_TOOL) $(SPRITE_TEXT_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home $(addprefix --file ,$(SPRITE_TEXT_PROBE))

$(SPRITE_GEOMETRY_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(ISO_TOOL) $(SPRITE_GEOMETRY_PROBE) $(SPRITE_EXTENTS_DEMO)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home --file $(SPRITE_GEOMETRY_PROBE) \
		--file-at $(SPRITE_EXTENTS_DEMO) $(SPRITE_EXTENTS_DEMO)

$(SPRITE_INTERPOLATION_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(ISO_TOOL) $(SPRITE_INTERPOLATION_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home --file $(SPRITE_INTERPOLATION_PROBE)

$(DOC_SPRITE_HIT_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(ISO_TOOL) $(DOC_SPRITE_HIT_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home --file $(DOC_SPRITE_HIT_PROBE)

$(DOC_SPRITE_MESH_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(ISO_TOOL) $(DOC_SPRITE_MESH_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home --file $(DOC_SPRITE_MESH_PROBE)

$(GRAB_MOUSE_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(ISO_TOOL) $(GRAB_MOUSE_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home --file $(GRAB_MOUSE_PROBE)

$(SPRITE_CODE_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(ISO_TOOL) $(SPRITE_CODE_DEMO) $(SPRITE_CODE_PROBE) $(SPRITE_PARSE_PROBE) $(SPRITE_EDIT_PROBE) $(SPRITE_ED_HELP)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home --file $(SPRITE_CODE_PROBE) \
		--file $(SPRITE_PARSE_PROBE) $(addprefix --file ,$(SPRITE_EDIT_PROBE)) \
		$(SPRITE_ED_HELP_ARGS) --file-at $(SPRITE_CODE_DEMO) $(SPRITE_CODE_DEMO)

$(WAVEFORM_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(WAVEFORM_PROBE) $(FILE_WRITE_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home --file $(WAVEFORM_PROBE) --file $(FILE_WRITE_PROBE)

$(SND_WAVE_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(SND_PROBES) $(FILE_WRITE_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --dir Home $(addprefix --file ,$(SND_PROBES)) --file $(FILE_WRITE_PROBE)

$(MUSIC_PRECISION_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(MUSIC_PRECISION_PROBE) $(FILE_WRITE_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(MUSIC_PRECISION_PROBE) --file $(FILE_WRITE_PROBE)

$(STRINGS_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(STRINGS_PROBES) $(FILE_WRITE_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(STRINGS_PROBES) $(FILE_WRITE_PROBE))

include Compiler/Native/MakeNativeLink.mk
include Compiler/Native/MakeNativeKernelImage.mk
include Kernel/MakeKCfg.mk
include Linux/MakeDistro.mk
$(DOC_CALLBACKS_TEST_ISO): $(addprefix $(DOC_LINK_ROOT),$(DOC_TERM_SOURCES))

.PHONY: hard-drive test-hard-drive-boot test-partition-boot-install test-master-boot-install
hard-drive: $(HDD_IMAGE)
test-hard-drive-boot: $(HDD_TEST_IMAGE) $(BOOT_TEST)
	$(BOOT_TEST) --hard-drive "$(QEMU)" $(HDD_TEST_IMAGE) $(BUILD)/hard-drive-test

$(HD_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(COMPILER_MODULE) $(COMPILER_RESOURCE) \
		$(STARTUP_DOC) $(ADAM_STARTUP_SOURCES) $(ADAM_STARTUP_DOCS) $(GOD_VOCAB) Linux/Fixtures/HDInstallProbe.HC \
		$(HDD_TEST_KERNEL) $(HDD_PROBE) Linux/Fixtures/BootLabels.HC Linux/Fixtures/BootMakeAll.HC
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) \
		--dir Home --file Linux/Fixtures/HDInstallProbe.HC --file Linux/Fixtures/BootLabels.HC --file $(HDD_PROBE) \
		--file Linux/Fixtures/BootMakeAll.HC --file-at Kernel.BIN.C $(HDD_TEST_KERNEL)

test-partition-boot-install: $(HD_TEST_ISO) $(HDD_TEST_IMAGE) $(BOOT_TEST)
	$(BOOT_TEST) --partition-boot-install "$(QEMU)" $(HD_TEST_ISO) $(HDD_TEST_IMAGE) \
		$(word 3,$(HDD_LOADERS)) $(HDD_TEST_KERNEL) $(BUILD)/partition-boot-install

$(MHD_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(COMPILER_MODULE) $(COMPILER_RESOURCE) \
		$(STARTUP_DOC) $(ADAM_STARTUP_SOURCES) $(ADAM_STARTUP_DOCS) $(GOD_VOCAB) Linux/Fixtures/MHDInstallProbe.HC Linux/Fixtures/MHDCallers.HC
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) \
		--dir Home --file Linux/Fixtures/MHDInstallProbe.HC --file Linux/Fixtures/MHDCallers.HC

test-master-boot-install: $(MHD_TEST_ISO) $(HDD_TEST_IMAGE) $(BOOT_TEST)
	$(BOOT_TEST) --master-boot-install "$(QEMU)" $(MHD_TEST_ISO) $(HDD_TEST_IMAGE) $(BUILD)/master-boot-install

test: test-hard-drive-boot test-partition-boot-install test-master-boot-install

WORD_GRAPHICS_PROBES := Linux/Fixtures/RectProbe.HC Linux/Fixtures/BlotWordProbe.HC Linux/Fixtures/StoreOrderProbe.HC Linux/Fixtures/WindowCoverageProbe.HC
WORD_GRAPHICS_PROBES += Linux/Fixtures/BlotOrderProbe.HC Linux/Fixtures/BlotCornersProbe.HC
$(CHARACTER_GRAPHICS_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(GAME_DEMOS) $(CHARACTER_GRAPHICS_PROBE) $(WORD_GRAPHICS_PROBES) Linux/MakeDemoAssets.mk
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(CHARACTER_GRAPHICS_PROBE) $(foreach probe,$(WORD_GRAPHICS_PROBES),--file $(probe)) \
		$(foreach demo,$(GAME_DEMOS),--file-at $(demo) $(demo))

TEST_MODULES := $(MODULE_PROBE) $(MODULE_CALLER) $(RUNTIME_PROBE) $(FILE_READ_PROBE) \
	$(FILE_WRITE_PROBE) $(EXCEPT_PROBE) $(FORMAT_PROBE) $(HASH_CALLER) $(HASH_PROBE) \
	$(DOC_PROBE) $(COMPILER_RUNTIME_PROBE)

STARTUP_FILES := $(TEST_MODULES) $(LEX_PROBES) $(DOC_SOURCE_PROBES) $(CLASS_META_DEMO) Linux/Fixtures/ClassReportProbe.HC Linux/Fixtures/LastClassRun.HC \
	Linux/Fixtures/CurveFlagsProbe.HC Linux/Fixtures/FloodFillProbe.HC Linux/Fixtures/SpriteFloodProbe.HC Linux/Fixtures/FifoProbe.HC $(MATH_PROBE) $(MUSIC_PRECISION_PROBE) $(STRINGS_PROBES) Linux/Fixtures/HeapLayoutProbe.HC \
	$(PRINT_SOURCE_PROBES) $(STREAM_PROBES) $(ISO_PROBE) $(MEMORY_PROBES) $(CMP_PROBES) $(TIME_CLOCK_PROBE)

$(STARTUP_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_FIXTURE) $(STARTUP_FILES) $(STARTUP_DOC) $(DOC_BIN_DEMOS) $(DOC_BIN_LINK) $(GRAPHICS_DEMOS) $(GAME_DEMOS) $(QUEUE_PROBE) $(APP_FILES) $(FORM_DEMOS) $(SOUND_DEMOS) Linux/MakeDemoAssets.mk
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(STARTUP_FIXTURE) $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(addprefix --file ,$(STARTUP_FILES)) \
			$(foreach demo,$(DOC_BIN_DEMOS) $(GRAPHICS_DEMOS) $(GAME_DEMOS) $(CLASS_META_DEMO) $(APP_FILES) $(FORM_DEMOS) $(SOUND_DEMOS),--file-at $(demo) $(demo)) --file-at Demo/Graphics/DocBinLink.DD $(DOC_BIN_LINK) --file-at Doc/QueueProbe.HC $(QUEUE_PROBE)

test-host-modules: $(HOST_MODULE_TEST_ISO) $(BOOT_TEST) $(MAKE_BIN_TEST)
	$(MAKE_BIN_TEST) $(BIN_TOOL) $(HOST_MODULE_OBJECT) $(HOST_MODULE_BINDINGS) $(BUILD)/make-bin-test $(HOST_MODULE_CPP) $(HOST_MODULE_ASM)
	$(BOOT_TEST) --host-module "$(QEMU)" $(HOST_MODULE_TEST_ISO) $(HOST_MODULE)

test-native-imports: $(NATIVE_IMPORT_TEST_ISO) $(NATIVE_IMPORT_REFERENCE) $(BOOT_TEST)
	$(BOOT_TEST) --native-import "$(QEMU)" $(NATIVE_IMPORT_TEST_ISO) $(NATIVE_IMPORT)

test-late-imports: $(LATE_IMPORT_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --late-import "$(QEMU)" $(LATE_IMPORT_TEST_ISO) $(LATE_IMPORT_CONSUMER) $(LATE_IMPORT_PROVIDER)

test-load-api: $(LOAD_API_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --load-api "$(QEMU)" $(LOAD_API_TEST_ISO) $(LOAD_API_CONSUMER) $(LATE_IMPORT_PROVIDER)

test-load-pass2: $(LOAD_PASS2_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --load-pass2 "$(QEMU)" $(LOAD_PASS2_TEST_ISO) $(LATE_IMPORT_CONSUMER) $(LATE_IMPORT_PROVIDER)

test-compiler-defines: $(COMPILER_DEFINES_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --compiler-defines "$(QEMU)" $(COMPILER_DEFINES_TEST_ISO)

test-string-defines: $(STRING_DEFINES_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --string-defines "$(QEMU)" $(STRING_DEFINES_TEST_ISO)

test-system-defines: $(SYSTEM_DEFINES_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --system-defines "$(QEMU)" $(SYSTEM_DEFINES_TEST_ISO)

test-color-conversions: $(COLOR_CONVERSIONS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --color-conversions "$(QEMU)" $(COLOR_CONVERSIONS_TEST_ISO)

test-format-missing-args: $(FORMAT_MISSING_ARGS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --format-missing-args "$(QEMU)" $(FORMAT_MISSING_ARGS_TEST_ISO)

test-internal-types: $(INTERNAL_TYPES_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --internal-types "$(QEMU)" $(INTERNAL_TYPES_TEST_ISO)

include Compiler/MakeTests.mk

.PHONY: test-list-utilities
test-list-utilities: $(LIST_UTILITIES_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --list-utilities "$(QEMU)" $(LIST_UTILITIES_TEST_ISO)

.PHONY: test-strings
test-strings: $(STRINGS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --strings "$(QEMU)" $(STRINGS_TEST_ISO)

test: test-list-utilities test-storage-io test-storage-files test-storage-iso test-strings

.PHONY: test-file-bmp
test-file-bmp: $(FILE_BMP_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --file-bmp "$(QEMU)" $(FILE_BMP_TEST_ISO)

test: test-file-bmp

.PHONY: test-file-diff
test-file-diff: $(FILE_DIFF_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --file-diff "$(QEMU)" $(FILE_DIFF_TEST_ISO)

test: test-file-diff

.PHONY: test-doc-callbacks
test-doc-callbacks: $(DOC_CALLBACKS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-callbacks "$(QEMU)" $(DOC_CALLBACKS_TEST_ISO)
	$(BOOT_TEST) --doc-callbacks-aot "$(QEMU)" $(DOC_CALLBACKS_TEST_ISO)
	$(BOOT_TEST) --doc-dbl-buf "$(QEMU)" $(DOC_CALLBACKS_TEST_ISO)
	$(BOOT_TEST) --doc-key-swap "$(QEMU)" $(DOC_CALLBACKS_TEST_ISO)
	$(BOOT_TEST) --doc-char "$(QEMU)" $(DOC_CALLBACKS_TEST_ISO)
	$(BOOT_TEST) --doc-term-links "$(QEMU)" $(DOC_CALLBACKS_TEST_ISO)
	$(BOOT_TEST) --doc-global-links "$(QEMU)" $(DOC_CALLBACKS_TEST_ISO)
	$(BOOT_TEST) --doc-show-flags "$(QEMU)" $(DOC_CALLBACKS_TEST_ISO)

test: test-doc-callbacks

include Linux/MakeTaskTests.mk

.PHONY: test-cluster-entry
test-cluster-entry: $(CLUSTER_ENTRY_TEST_ISO) $(FAT_CLUSTER_TEST_ISO) $(DRIVE_INIT_ISO) $(FAT_WRITE_DISK) $(BOOT_TEST)
	$(BOOT_TEST) --cluster-entry "$(QEMU)" $(CLUSTER_ENTRY_TEST_ISO)
	$(BOOT_TEST) --fat32-cluster "$(QEMU)" $(FAT_CLUSTER_TEST_ISO) $(FAT_WRITE_DISK)
	$(BOOT_TEST) --drive-init "$(QEMU)" $(DRIVE_INIT_ISO) $(FAT_WRITE_DISK)

test: test-cluster-entry

.PHONY: test-disk-check
test-disk-check: $(DISK_CHECK_TEST_ISO) $(FAT_WRITE_DISK) $(BOOT_TEST)
	$(BOOT_TEST) --disk-check "$(QEMU)" $(DISK_CHECK_TEST_ISO) $(FAT_WRITE_DISK)

test: test-disk-check

test: test-disk-cache-single test-disk-cache-smp

.PHONY: test-fat-sector-cache
test-fat-sector-cache: $(FAT_SECTOR_CACHE_TEST_ISO) $(FAT_WRITE_DISK) $(BOOT_TEST)
	$(BOOT_TEST) --fat-sector-cache "$(QEMU)" $(FAT_SECTOR_CACHE_TEST_ISO) $(FAT_WRITE_DISK)

test: test-fat-sector-cache

.PHONY: test-storage-lifecycle
test-storage-lifecycle: $(STORAGE_LIFECYCLE_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --storage-lifecycle "$(QEMU)" $(STORAGE_LIFECYCLE_TEST_ISO)

test: test-storage-lifecycle

.PHONY: test-file-backed-redsea
test-file-backed-redsea: $(FILE_BACKED_REDSEA_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --file-backed-redsea "$(QEMU)" $(FILE_BACKED_REDSEA_TEST_ISO)

test: test-file-backed-redsea

.PHONY: test-optimizer
# Keep the host probes on the same shard as their guest tests. Listing
# them under test as well would build and run them twice across shards.
test-optimizer: $(OPTIMIZER_TEST_ISO) $(OPTIMIZER_AOT_TEST_ISO) $(BOOT_TEST) test-opt-pass012
	$(BOOT_TEST) --optimizer "$(QEMU)" $(OPTIMIZER_TEST_ISO)
	$(BOOT_TEST) --optimizer-aot "$(QEMU)" $(OPTIMIZER_AOT_TEST_ISO)

test: test-optimizer

.PHONY: test-register-allocation
test-register-allocation: $(REGISTER_ALLOCATION_TEST_ISO) $(REGISTER_ALLOCATION_AOT_TEST_ISO) $(BOOT_TEST) test-opt-pass3
	$(BOOT_TEST) --register-allocation "$(QEMU)" $(REGISTER_ALLOCATION_TEST_ISO)
	$(BOOT_TEST) --register-allocation-aot "$(QEMU)" $(REGISTER_ALLOCATION_AOT_TEST_ISO)
	$(BOOT_TEST) --inline-asm-registers "$(QEMU)" $(REGISTER_ALLOCATION_TEST_ISO)

test: test-register-allocation

.PHONY: test-address-fold
test-address-fold: $(ADDRESS_FOLD_TEST_ISO) $(ADDRESS_FOLD_AOT_TEST_ISO) $(BOOT_TEST) test-operand-lowering
	$(BOOT_TEST) --address-fold "$(QEMU)" $(ADDRESS_FOLD_TEST_ISO)
	$(BOOT_TEST) --address-fold-aot "$(QEMU)" $(ADDRESS_FOLD_AOT_TEST_ISO)

test: test-address-fold

.PHONY: test-backend
test-backend: $(BACKEND_TEST_ISO) $(BACKEND_AOT_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --backend "$(QEMU)" $(BACKEND_TEST_ISO)
	$(BOOT_TEST) --backend-aot "$(QEMU)" $(BACKEND_AOT_TEST_ISO)
	$(BOOT_TEST) --stream-doc "$(QEMU)" $(BACKEND_TEST_ISO)
	$(BOOT_TEST) --stream-doc-aot "$(QEMU)" $(BACKEND_TEST_ISO)

test: test-backend

.PHONY: test-adam-math
test-adam-math: $(ADAM_MATH_TEST_ISO) $(ADAM_MATH_AOT_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --adam-math "$(QEMU)" $(ADAM_MATH_TEST_ISO)
	$(BOOT_TEST) --adam-math-aot "$(QEMU)" $(ADAM_MATH_AOT_TEST_ISO)

test: test-adam-math

.PHONY: test-adam-mem
test-adam-mem: $(ADAM_MEM_TEST_ISO) $(ADAM_MEM_AOT_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --adam-mem "$(QEMU)" $(ADAM_MEM_TEST_ISO)
	$(BOOT_TEST) --adam-mem-aot "$(QEMU)" $(ADAM_MEM_AOT_TEST_ISO)
	$(BOOT_TEST) --adam-mem-large "$(QEMU)" $(ADAM_MEM_TEST_ISO)
	$(BOOT_TEST) --adam-mem-large-aot "$(QEMU)" $(ADAM_MEM_AOT_TEST_ISO)

test: test-adam-mem

.PHONY: test-adam-task
test-adam-task: $(ADAM_TASK_TEST_ISO) $(ADAM_TASK_AOT_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --adam-task "$(QEMU)" $(ADAM_TASK_TEST_ISO)
	$(BOOT_TEST) --adam-task-aot "$(QEMU)" $(ADAM_TASK_AOT_TEST_ISO)

test: test-adam-task

.PHONY: test-adam-startup
test-adam-startup: $(ADAM_STARTUP_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --adam-startup "$(QEMU)" $(ADAM_STARTUP_TEST_ISO)

test: test-adam-startup

.PHONY: test-endian
test-endian: $(ENDIAN_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --endian "$(QEMU)" $(ENDIAN_TEST_ISO)

test: test-endian

.PHONY: test-doc-tree
test-doc-tree: $(DOC_TREE_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-tree "$(QEMU)" $(DOC_TREE_TEST_ISO)
	$(BOOT_TEST) --doc-tree-aot "$(QEMU)" $(DOC_TREE_TEST_ISO)

test: test-doc-tree

.PHONY: test-key-map
test-key-map: $(KEY_MAP_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --key-map "$(QEMU)" $(KEY_MAP_TEST_ISO)

test: test-key-map

.PHONY: test-god-input
test-god-input: $(GOD_INPUT_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --timer-callbacks "$(QEMU)" $(GOD_INPUT_TEST_ISO)
	$(BOOT_TEST) --god-input "$(QEMU)" $(GOD_INPUT_TEST_ISO)
test: test-god-input

.PHONY: test-god-vocabulary
test-god-vocabulary: $(GOD_VOCAB_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --god-vocabulary "$(QEMU)" $(GOD_VOCAB_TEST_ISO)

test: test-god-vocabulary

.PHONY: test-god-song
test-god-song: $(GOD_SONG_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --song-tables "$(QEMU)" $(GOD_SONG_TEST_ISO)
	$(BOOT_TEST) --god-song "$(QEMU)" $(GOD_SONG_TEST_ISO)
test: test-god-song

.PHONY: test-god-bible
test-god-bible: $(GOD_BIBLE_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --god-bible "$(QEMU)" $(GOD_BIBLE_TEST_ISO)

test: test-god-bible

.PHONY: test-god-doodle
test-god-doodle: $(GOD_DOODLE_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --god-doodle "$(QEMU)" $(GOD_DOODLE_TEST_ISO)

test: test-god-doodle

.PHONY: test-help-idx
test-help-idx: $(HELP_IDX_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --help-idx "$(QEMU)" $(HELP_IDX_TEST_ISO)

test: test-help-idx

include Linux/MakeSourceMap.mk

.PHONY: test-raw-vga
test-raw-vga: $(RAW_VGA_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --raw-vga "$(QEMU)" $(RAW_VGA_TEST_ISO)

test: test-raw-vga

.PHONY: test-raw-reports
test-raw-reports: $(RAW_REPORT_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --raw-reports "$(QEMU)" $(RAW_REPORT_TEST_ISO)

test: test-raw-reports

.PHONY: test-debugger
test-debugger: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --debugger "$(QEMU)" $(TEST_ISO)
	$(BOOT_TEST) --unhandled-exception "$(QEMU)" $(TEST_ISO)

test: test-debugger

.PHONY: test-keyboard-shortcuts
test-keyboard-shortcuts: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --keyboard-shortcuts "$(QEMU)" $(TEST_ISO)

test: test-keyboard-shortcuts

.PHONY: test-keyboard-callbacks
test-keyboard-callbacks: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --keyboard-callbacks "$(QEMU)" $(TEST_ISO)

test: test-keyboard-callbacks

.PHONY: test-extended-ascii
test-extended-ascii: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --extended-ascii "$(QEMU)" $(TEST_ISO)

test: test-extended-ascii

.PHONY: test-mouse-grid
test-mouse-grid: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --mouse-grid "$(QEMU)" $(TEST_ISO)

test: test-mouse-grid

.PHONY: test-user-terminal
test-user-terminal: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --user-terminal "$(QEMU)" $(TEST_ISO)

test: test-user-terminal

.PHONY: test-reboot
test-reboot: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --reboot "$(QEMU)" $(TEST_ISO)
	$(BOOT_TEST) --reboot-smp "$(QEMU)" $(TEST_ISO)

test: test-reboot

.PHONY: test-registry
test-registry: $(REGISTRY_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --registry "$(QEMU)" $(REGISTRY_TEST_ISO)

test: test-registry

.PHONY: test-once
test-once: $(ONCE_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --once "$(QEMU)" $(ONCE_TEST_ISO)

test: test-once

STOCK_ONCE_TESTS := $(addprefix test-stock-once-,decline tour install)
.PHONY: test-stock-once $(STOCK_ONCE_TESTS)
test-stock-once: $(STOCK_ONCE_TESTS)
$(STOCK_ONCE_TESTS): test-stock-once-%: $(STOCK_ONCE_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --stock-once-$* "$(QEMU)" $(STOCK_ONCE_TEST_ISO)

.PHONY: test-tour-basics
test-tour-basics: $(STOCK_ONCE_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --tour-basics "$(QEMU)" $(STOCK_ONCE_TEST_ISO)

test: test-tour-basics

.PHONY: test-tour-links
test-tour-links: $(STOCK_ONCE_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --tour-links "$(QEMU)" $(STOCK_ONCE_TEST_ISO)

test: test-tour-links

.PHONY: test-doc-widget-content
test-doc-widget-content: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-widget-content "$(QEMU)" $(TEST_ISO)

test: test-doc-widget-content

.PHONY: test-doc-widget-controls
test-doc-widget-controls: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-widget-controls "$(QEMU)" $(TEST_ISO)

test: test-doc-widget-controls

.PHONY: test-sprite-resource-actions
test-sprite-resource-actions: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --sprite-resource-actions "$(QEMU)" $(TEST_ISO)

test: test-sprite-resource-actions

.PHONY: test-personal-menu
test-personal-menu: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --personal-menu "$(QEMU)" $(TEST_ISO)

test: test-personal-menu

.PHONY: test-file-manager
test-file-manager: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --file-manager "$(QEMU)" $(TEST_ISO)

test: test-file-manager

test: $(STOCK_ONCE_TESTS)

.PHONY: test-dictionary-install
test-dictionary-install: $(TEST_ISO) $(AC_INSTALL_DISK) $(BOOT_TEST)
	$(BOOT_TEST) --dictionary-install "$(QEMU)" $(TEST_ISO) $(AC_INSTALL_DISK)

test: test-dictionary-install

DICTIONARY_RECOVERY_TESTS := test-dictionary-retry test-dictionary-write-failure
.PHONY: test-dictionary-recovery $(DICTIONARY_RECOVERY_TESTS)
test-dictionary-recovery: $(DICTIONARY_RECOVERY_TESTS)

$(DICTIONARY_RECOVERY_TESTS): test-%: $(TEST_ISO) $(AC_INSTALL_DISK) $(BOOT_TEST)
	$(BOOT_TEST) --$* "$(QEMU)" $(TEST_ISO) $(AC_INSTALL_DISK)

test: $(DICTIONARY_RECOVERY_TESTS)

.PHONY: test-dictionary-generator
test-dictionary-generator: $(TEST_ISO) $(AC_GEN_DISK) $(BOOT_TEST)
	$(BOOT_TEST) --dictionary-generator-check "$(QEMU)" $(TEST_ISO) $(AC_GEN_DISK)
	$(BOOT_TEST) --dictionary-generator-holyc-check "$(QEMU)" $(TEST_ISO) $(AC_GEN_DISK)

test: test-dictionary-generator

.PHONY: test-popup-menus
test-popup-menus: $(POPUP_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --popup-menus "$(QEMU)" $(POPUP_TEST_ISO)

test: test-popup-menus

.PHONY: test-compiler-diagnostic
test-compiler-diagnostic: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --compiler-diagnostic "$(QEMU)" $(TEST_ISO)

test: test-compiler-diagnostic

.PHONY: test-memory-dump
$(MEMORY_DUMP_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(MEMORY_DUMP_PROBE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home --file $(MEMORY_DUMP_PROBE)

test-memory-dump: $(MEMORY_DUMP_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --memory-dump "$(QEMU)" $(MEMORY_DUMP_TEST_ISO)

test: test-memory-dump

.PHONY: test-extern-import-option
$(EXTERN_IMPORT_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(EXTERN_IMPORT_PROBES)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(foreach file,$(EXTERN_IMPORT_PROBES),--file $(file))

test-extern-import-option: $(EXTERN_IMPORT_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --extern-import-option "$(QEMU)" $(EXTERN_IMPORT_TEST_ISO)
	$(BOOT_TEST) --aot-local-extern "$(QEMU)" $(EXTERN_IMPORT_TEST_ISO)

test: test-extern-import-option

.PHONY: test-aot-data-heap
$(AOT_DATA_HEAP_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(AOT_DATA_HEAP_PROBES)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(foreach file,$(AOT_DATA_HEAP_PROBES),--file $(file))

test-aot-data-heap: $(AOT_DATA_HEAP_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --aot-data-heap "$(QEMU)" $(AOT_DATA_HEAP_TEST_ISO)
	$(BOOT_TEST) --aot-heap-static-init "$(QEMU)" $(AOT_DATA_HEAP_TEST_ISO)
	$(BOOT_TEST) --aot-zero-globals "$(QEMU)" $(AOT_DATA_HEAP_TEST_ISO)

test: test-aot-data-heap

.PHONY: test-compiler-warning
$(COMPILER_WARNING_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(COMPILER_RESOURCE) $(COMPILER_MODULE) $(COMPILER_WARNING_PROBES)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home $(foreach file,$(COMPILER_WARNING_PROBES),--file $(file))

test-compiler-warning: $(COMPILER_WARNING_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --compiler-warning "$(QEMU)" $(COMPILER_WARNING_TEST_ISO)

test: test-compiler-warning

.PHONY: test-compiler-parser-warning
test-compiler-parser-warning: $(COMPILER_WARNING_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --compiler-parser-warning "$(QEMU)" $(COMPILER_WARNING_TEST_ISO)
	$(BOOT_TEST) --parser-callers "$(QEMU)" $(COMPILER_WARNING_TEST_ISO)
	$(BOOT_TEST) --assembler-callers "$(QEMU)" $(COMPILER_WARNING_TEST_ISO)
	$(BOOT_TEST) --label-callers "$(QEMU)" $(COMPILER_WARNING_TEST_ISO)

test: test-compiler-parser-warning

.PHONY: test-progress
test-progress: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --progress "$(QEMU)" $(TEST_ISO)

test: test-progress

.PHONY: test-ins-reg
test-ins-reg: $(INS_REG_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --ins-reg "$(QEMU)" $(INS_REG_TEST_ISO)

test: test-ins-reg

.PHONY: test-startup-exec
test-startup-exec: $(STARTUP_EXEC_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --startup-exec "$(QEMU)" $(STARTUP_EXEC_TEST_ISO)

test: test-startup-exec

.PHONY: test-dev-info
test-dev-info: $(DEV_INFO_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --pci-lookup "$(QEMU)" $(DEV_INFO_TEST_ISO)
	$(BOOT_TEST) --dev-info "$(QEMU)" $(DEV_INFO_TEST_ISO)
	$(BOOT_TEST) --dev-info-source "$(QEMU)" $(DEV_INFO_TEST_ISO)
.PHONY: test-pci-bios
test-pci-bios: $(DEV_INFO_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --pci-bios "$(QEMU)" $(DEV_INFO_TEST_ISO)

test: test-dev-info test-pci-bios

.PHONY: test-cpu-rep
test-cpu-rep: $(CPU_REP_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --cpu-rep "$(QEMU)" $(CPU_REP_TEST_ISO)
	$(BOOT_TEST) --cpu-workers "$(QEMU)" $(CPU_REP_TEST_ISO)
test: test-cpu-rep

UASM_TESTS := test-uasm-funrep test-asm-directives test-asm-float test-asm-calls test-rip-address test-asm-grammar
.PHONY: test-uasm test-uasm-jit test-uasm-aot $(UASM_TESTS)
test-uasm: test-uasm-jit test-uasm-aot $(UASM_TESTS)

test-uasm-jit: $(UASM_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --uasm "$(QEMU)" $<

test-uasm-aot: $(UASM_AOT_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --uasm-aot "$(QEMU)" $<

$(UASM_TESTS): test-%: $(UASM_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --$* "$(QEMU)" $<

test: test-uasm-jit test-uasm-aot $(UASM_TESTS)

.PHONY: test-nested-redsea test-fat32-image test-optical-image
test-nested-redsea: $(NESTED_REDSEA_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --nested-redsea "$(QEMU)" $(NESTED_REDSEA_TEST_ISO)
	$(BOOT_TEST) --redsea-boot "$(QEMU)" $(NESTED_REDSEA_TEST_ISO) $(BUILD)/redsea-boot

test-fat32-image: $(FAT32_IMAGE_TEST_ISO) $(FAT_WRITE_DISK) $(BOOT_TEST)
	$(BOOT_TEST) --fat32-image "$(QEMU)" $(FAT32_IMAGE_TEST_ISO) $(FAT_WRITE_DISK)

test-optical-image: $(OPTICAL_IMAGE_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --optical-image "$(QEMU)" $(OPTICAL_IMAGE_TEST_ISO)

test: test-nested-redsea test-fat32-image test-optical-image

.PHONY: test-waveform
test-waveform: $(WAVEFORM_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --waveform "$(QEMU)" $(WAVEFORM_TEST_ISO)

test: test-waveform

.PHONY: test-snd-wave
test-snd-wave: $(SND_WAVE_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --snd-wave "$(QEMU)" $(SND_WAVE_TEST_ISO)
	$(BOOT_TEST) --snd-file "$(QEMU)" $(SND_WAVE_TEST_ISO)

test: test-snd-wave

.PHONY: test-frame-ptr
test-frame-ptr: $(FRAME_PTR_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --frame-ptr "$(QEMU)" $(FRAME_PTR_TEST_ISO)

.PHONY: test-hash-lookup
test-hash-lookup: $(FRAME_PTR_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --hash-lookup "$(QEMU)" $(FRAME_PTR_TEST_ISO)

.PHONY: test-processor-services
test-processor-services: $(PROCESSOR_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --processor-services "$(QEMU)" $(PROCESSOR_TEST_ISO)

test: test-frame-ptr test-hash-lookup test-processor-services

.PHONY: test-doc-plain-toggle
test-doc-plain-toggle: $(DOC_PLAIN_TOGGLE_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-plain-toggle "$(QEMU)" $(DOC_PLAIN_TOGGLE_TEST_ISO)

test: test-doc-plain-toggle

.PHONY: test-doc-run-key
test-doc-run-key: $(DOC_RUN_KEY_TEST_ISO) $(BOOT_TEST) $(TEST_ISO) $(FAT_WRITE_DISK)
	$(BOOT_TEST) --doc-run-key "$(QEMU)" $(DOC_RUN_KEY_TEST_ISO)
	$(BOOT_TEST) --editor-save "$(QEMU)" $(TEST_ISO) $(FAT_WRITE_DISK)

test: test-doc-run-key

.PHONY: test-doc-song
test-doc-song: $(DOC_SONG_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-song "$(QEMU)" $(DOC_SONG_TEST_ISO)

test: test-doc-song

.PHONY: test-sound-effects
test-sound-effects: $(SOUND_EFFECTS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --sound-effects "$(QEMU)" $(SOUND_EFFECTS_TEST_ISO)

test: test-sound-effects

.PHONY: test-host-disc
test-host-disc: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --host-disc "$(QEMU)" $(TEST_ISO)

test: test-host-disc

.PHONY: test-doc-graphics
test-doc-graphics: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-graphics "$(QEMU)" $(TEST_ISO)

test: test-doc-graphics

.PHONY: test-window-pixel-bounds
test-window-pixel-bounds: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --window-pixel-bounds "$(QEMU)" $(TEST_ISO) $(BUILD)/window-pixel-bounds

test: test-window-pixel-bounds

.PHONY: test-doc-highlight
test-doc-highlight: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-highlight "$(QEMU)" $(TEST_ISO)

test: test-doc-highlight

.PHONY: test-doc-clipboard
test-doc-clipboard: $(TEST_ISO) $(BOOT_TEST) host-paste
	$(BOOT_TEST) --doc-clipboard "$(QEMU)" $(TEST_ISO)

test: test-doc-clipboard

.PHONY: test-doc-macro
test-doc-macro: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-macro "$(QEMU)" $(TEST_ISO)

test: test-doc-macro

.PHONY: test-doc-find
test-doc-find: $(DOC_FIND_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-find "$(QEMU)" $(DOC_FIND_TEST_ISO)
	$(BOOT_TEST) --find-wizard "$(QEMU)" $(DOC_FIND_TEST_ISO)
	$(BOOT_TEST) --code-helpers "$(QEMU)" $(DOC_FIND_TEST_ISO)
	$(BOOT_TEST) --doc-renum-asm "$(QEMU)" $(DOC_FIND_TEST_ISO)

test: test-doc-find

.PHONY: test-doc-undo
test-doc-undo: $(DOC_UNDO_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-undo "$(QEMU)" $(DOC_UNDO_TEST_ISO)

test: test-doc-undo

.PHONY: test-doc-border-labels
test-doc-border-labels: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-border-labels "$(QEMU)" $(TEST_ISO)

test: test-doc-border-labels

.PHONY: test-doc-border-title
test-doc-border-title: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-border-title "$(QEMU)" $(TEST_ISO)

test: test-doc-border-title

.PHONY: test-terminal-file-menu
test-terminal-file-menu: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --terminal-file-menu "$(QEMU)" $(TEST_ISO)

test: test-terminal-file-menu

MULTIPROC_TESTS := test-multiproc-1 test-multiproc-2 test-multiproc-4
.PHONY: test-multiproc $(MULTIPROC_TESTS)
test-multiproc: $(MULTIPROC_TESTS)

$(MULTIPROC_TESTS): test-multiproc-%: $(MULTIPROC_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --multiproc "$(QEMU)" $< $*

test: $(MULTIPROC_TESTS)

.PHONY: test-sprite-mesh
test-sprite-mesh: $(SPRITE_MESH_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --sprite-mesh "$(QEMU)" $(SPRITE_MESH_TEST_ISO)

test: test-sprite-mesh

.PHONY: test-sprite-curves
test-sprite-curves: $(SPRITE_CURVES_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --sprite-curves "$(QEMU)" $(SPRITE_CURVES_TEST_ISO)

test: test-sprite-curves

.PHONY: test-sprite-text
test-sprite-text: $(SPRITE_TEXT_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --sprite-text "$(QEMU)" $(SPRITE_TEXT_TEST_ISO)

test: test-sprite-text

.PHONY: test-sprite-geometry
test-sprite-geometry: $(SPRITE_GEOMETRY_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --sprite-geometry "$(QEMU)" $(SPRITE_GEOMETRY_TEST_ISO)

test: test-sprite-geometry

.PHONY: test-sprite-interpolation
test-sprite-interpolation: $(SPRITE_INTERPOLATION_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --sprite-interpolation "$(QEMU)" $(SPRITE_INTERPOLATION_TEST_ISO)

test: test-sprite-interpolation

.PHONY: test-doc-sprite-hit
test-doc-sprite-hit: $(DOC_SPRITE_HIT_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-sprite-hit "$(QEMU)" $(DOC_SPRITE_HIT_TEST_ISO)

test: test-doc-sprite-hit

.PHONY: test-doc-sprite-mesh
test-doc-sprite-mesh: $(DOC_SPRITE_MESH_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --doc-sprite-mesh "$(QEMU)" $(DOC_SPRITE_MESH_TEST_ISO)

test: test-doc-sprite-mesh

.PHONY: test-grab-mouse
test-grab-mouse: $(GRAB_MOUSE_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --grab-mouse "$(QEMU)" $(GRAB_MOUSE_TEST_ISO)

test: test-grab-mouse

.PHONY: test-sprite-code
test-sprite-code: $(SPRITE_CODE_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --sprite-code "$(QEMU)" $(SPRITE_CODE_TEST_ISO)

test: test-sprite-code

.PHONY: test-sprite-drawing
test-sprite-drawing: $(SPRITE_CODE_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --sprite-drawing "$(QEMU)" $(SPRITE_CODE_TEST_ISO)

test: test-sprite-drawing

.PHONY: test-sprite-bitmap
test-sprite-bitmap: $(SPRITE_CODE_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --sprite-bitmap "$(QEMU)" $(SPRITE_CODE_TEST_ISO)

test: test-sprite-bitmap

.PHONY: test-sprite-mesh-editor
test-sprite-mesh-editor: $(SPRITE_CODE_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --sprite-mesh-editor "$(QEMU)" $(SPRITE_CODE_TEST_ISO)

test: test-sprite-mesh-editor

include Linux/MakeVMware.mk
include Linux/MakeEFI.mk
include Linux/MakeQemu.mk
include Linux/MakeCatalog.mk

include Linux/MakeDistroTests.mk

.PHONY: test-atapi-retry-read
test-atapi-retry-read: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --atapi-retry-read "$(QEMU)" $(ISO) $(BUILD)/atapi-retry-read
test: test-atapi-retry-read

.PHONY: test-ata-recovery
test-ata-recovery: $(ATA_TEST_ISO) $(FAT_DISK) $(BOOT_TEST)
	$(BOOT_TEST) --ata-retry-read "$(QEMU)" $(ATA_TEST_ISO) $(FAT_DISK)
	$(BOOT_TEST) --ata-retry-write "$(QEMU)" $(ATA_TEST_ISO) $(FAT_DISK)

test: test-ata-recovery

.PHONY: $(STARTUP_BOOT_TESTS) $(BOOT_CASES) test-boot test-boot-database test-boot-database-persistent \
	test-boot-demos test-boot-graphics test-boot-music test-compiler-failures \
	test-boot-storage test-break

$(STARTUP_BOOT_TESTS): test-boot-startup-%: $(STARTUP_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --boot-startup "$(QEMU)" $< $(TEST_KERNEL) $*

test-boot: $(BOOT_CASES)

$(BOOT_CASES): test-boot-case-%: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --boot-case "$(QEMU)" $< $(TEST_KERNEL) $*

.PHONY: $(COMPILER_FAILURE_TESTS) test-compiler-failures-adam test-compiler-failures-adam-graphics
test-compiler-failures-adam-graphics: $(GRAPHICS_FAILURE_TESTS)
test-compiler-failures: $(COMPILER_FAILURE_TESTS)

$(COMPILER_FAILURE_TESTS) test-compiler-failures-adam: test-compiler-failures-%: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --compiler-failures "$(QEMU)" $< $(TEST_KERNEL) $*

test-boot-graphics: $(CHARACTER_GRAPHICS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --character-graphics "$(QEMU)" $<
	$(BOOT_TEST) --rect "$(QEMU)" $<
	$(BOOT_TEST) --opaque-blot "$(QEMU)" $<
	$(BOOT_TEST) --store-order "$(QEMU)" $<
	$(BOOT_TEST) --window-coverage "$(QEMU)" $<

test-boot-music: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --music "$(QEMU)" $<

.PHONY: $(DEMO_BOOT_TESTS)
test-boot-demos: $(DEMO_BOOT_TESTS)

$(DEMO_BOOT_TESTS): test-demo-%: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --$* "$(QEMU)" $<

test-boot-database: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --database "$(QEMU)" $<

test-boot-database-persistent: $(TEST_ISO) $(FAT_WRITE_DISK) $(BOOT_TEST)
	$(BOOT_TEST) --database-persistent "$(QEMU)" $< $(FAT_WRITE_DISK)

test: test-host-modules test-native-imports test-late-imports test-load-api test-load-pass2 \
	test-compiler-defines test-string-defines test-system-defines test-color-conversions \
	test-format-missing-args test-internal-types test-class-records

-include $(CXX_OBJ:.o=.d) $(TEST_STARTUP_OBJ:.o=.d) $(TEST_PROBE_OBJ:.o=.d) \
	$(COMPILER_CXX_OBJ:.o=.d) $(HOST_MODULE_CPP:.o=.d) $(NATIVE_IMPORT_CPP:.o=.d)
