GRAPHICS_DEMOS := Demo/Graphics/3DPoly.HC Demo/Graphics/Box.HC Demo/Graphics/Doodle.HC \
	Demo/Graphics/Symmetry.HC Demo/Graphics/CommonAncestor.HC Demo/Graphics/Shading.HC Demo/Graphics/ScrnCapture.HC Demo/Graphics/BSpline.HC \
	Demo/PullDownMenu.HC Demo/ExtChars.HC Demo/Prompt.HC Demo/Progress.HC Demo/Graphics/Blot.HC Demo/Graphics/WinZBuf.HC Demo/Graphics/PanText.HC Demo/Graphics/Palette.HC Demo/Graphics/Grid.HC Demo/Graphics/Lines.HC Demo/Graphics/Transform.HC $(addprefix Demo/Lectures/,GraphicsCPULoad.HC MiniGrLib.HC ScrnMemory.HC) $(SPRITE_EXTENTS_DEMO) $(SPRITE_CODE_DEMO)
GRAPHICS_DEMOS += Demo/Graphics/Shadow.HC Demo/Graphics/CharAnimation.HC Demo/Graphics/FontEd.HC
GRAPHICS_DEMOS += Demo/Graphics/SpritePlot.HC Demo/Graphics/SpritePlot3D.HC Demo/Graphics/Speedline.HC Demo/Graphics/NetOfDots.HC
GRAPHICS_DEMOS += Demo/Graphics/EdSprite.HC Demo/Graphics/Balloon.HC Demo/Graphics/Elephant.HC
GRAPHICS_DEMOS += Demo/Graphics/SpriteRaw.HC Demo/Graphics/Collision.HC
GRAPHICS_DEMOS += Demo/Graphics/Lattice.HC
GRAPHICS_DEMOS += Demo/Graphics/LowPassFilter.HC Demo/Graphics/Bounce.HC Demo/Graphics/ScrollBars.HC
GRAPHICS_DEMOS += Demo/Graphics/Pick.HC Demo/Graphics/Pick3D.HC Demo/Graphics/LightTable.HC
GRAPHICS_DEMOS += Demo/Graphics/RotateTank.HC
GRAPHICS_DEMOS += Demo/Graphics/WallPaperFish.HC
GRAPHICS_DEMOS += Demo/Graphics/WallPaperCtrl.HC
GRAPHICS_DEMOS += Demo/Graphics/Slider.HC
GRAPHICS_DEMOS += Demo/Graphics/Cartesian.HC
GRAPHICS_DEMOS += Demo/Graphics/PoleZeros.HC
GRAPHICS_DEMOS += Demo/Graphics/Life.HC
GRAPHICS_DEMOS += Demo/Graphics/PredatorPrey.HC
GRAPHICS_DEMOS += Demo/Graphics/Hanoi.HC Demo/Graphics/MouseDemo.HC
GRAPHICS_DEMOS += Demo/Graphics/MathAudioDemo.HC
GRAPHICS_DEMOS += Demo/Graphics/SunMoon.HC

DISTRO_AC_WORDS := Adam/AutoComplete/ACWords.DATA.Z
DISTRO_AC_DEFS := $(BUILD)/Adam/AutoComplete/ACDefs.DATA
EXPAND_ARCHIVE := $(BUILD)/Linux/Bootstrap/ExpandArchive

$(EXPAND_ARCHIVE): Linux/Bootstrap/ExpandArchive.cpp Linux/BootMedia.hpp Kernel/Compress.cpp Kernel/Compress.hpp
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ Linux/Bootstrap/ExpandArchive.cpp Kernel/Compress.cpp

$(DISTRO_AC_DEFS): Adam/AutoComplete/ACDefs.DATA.Z $(EXPAND_ARCHIVE)
	mkdir -p $(@D)
	$(EXPAND_ARCHIVE) $< $@.tmp
	mv $@.tmp $@

DISTRO_MEDIA := $(COMPILER_MODULE) $(COMPILER_RESOURCE) $(ADAM_STARTUP_SOURCES) $(ADAM_STARTUP_DOCS) $(GOD_VOCAB) $(SPRITE_ED_HELP) $(PERSONAL_DOCS) \
	$(STARTUP_DOC) $(STARTUP_TIPS) $(HELP_DOCS) $(DISTRO_AC_WORDS) $(DISTRO_AC_DEFS) $(PCI_DEV_FILE) $(GRAPHICS_DEMOS) $(GAME_DEMOS) $(CLASS_META_DEMO) $(APP_FILES) $(FORM_DEMOS) $(SOUND_DEMOS) $(REGISTRY_DEMO) $(GOD_HELP) $(BIBLE) $(MULTIPROC_DEMO) $(ODE_TEMPLATE) $(DISK_DEMOS) Demo/RevFileDemo/Rev.HC Demo/RevFileDemo/DemoPoemBwd.DD
DISTRO_ARGS = $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) $(DISTRO_STANDBY_ARGS) --file-at Adam/AutoComplete/ACWords.DATA.Z $(DISTRO_AC_WORDS) --file-at Adam/AutoComplete/ACDefs.DATA $(DISTRO_AC_DEFS) --compress-at $(PCI_DEV_FILE).Z $(PCI_DEV_FILE) --compress-at $(BIBLE).Z $(BIBLE) $(SPRITE_ED_HELP_ARGS) $(PERSONAL_DOC_ARGS) --dir Home \
		$(foreach asset,$(STARTUP_TIPS) $(HELP_DOCS) $(GRAPHICS_DEMOS) $(GAME_DEMOS) $(CLASS_META_DEMO) $(APP_FILES) $(FORM_DEMOS) $(SOUND_DEMOS) $(REGISTRY_DEMO) $(GOD_HELP) $(MULTIPROC_DEMO) $(ODE_TEMPLATE) $(DISK_DEMOS),--file-at $(asset) $(asset)) \
		--file-at Demo/RevFileDemo/Rev.HC Demo/RevFileDemo/Rev.HC \
		--compress-at Demo/RevFileDemo/DemoPoemBwd.DD.Z Demo/RevFileDemo/DemoPoemBwd.DD
# Sup1Hymns/battlehymnsolo.HC imports the first binary from SpritePut.HC.Z.
DISTRO_MEDIA += $(DOC_BIN_DEMOS)
DISTRO_ARGS += $(foreach demo,$(DOC_BIN_DEMOS),--compress-at $(demo).Z $(demo))
include Linux/MakeSupplemental.mk
DISTRO_MEDIA += $(SUPPLEMENTAL_FILES) Linux/MakeSupplemental.mk Linux/SupplementalFiles.mk Linux/MakeDemoAssets.mk
DISTRO_ARGS += $(SUPPLEMENTAL_ARGS)
SUPPLEMENTAL_RAW_PROBE := Linux/Fixtures/SupplementalRawProbe.HC
SUPPLEMENTAL_CVT_CMP_PROBE := Linux/Fixtures/SupplementalCvtCmpProbe.HC
DISTRO_MEDIA += $(SUPPLEMENTAL_CVT_CMP_PROBE)
DISTRO_ARGS += --file-at $(SUPPLEMENTAL_CVT_CMP_PROBE) $(SUPPLEMENTAL_CVT_CMP_PROBE)
SUPPLEMENTAL_HYMN_CHECK := Linux/Fixtures/SupplementalHymnCheck.HC
DISTRO_MEDIA += $(SUPPLEMENTAL_HYMN_CHECK)
DISTRO_ARGS += --file-at $(SUPPLEMENTAL_HYMN_CHECK) $(SUPPLEMENTAL_HYMN_CHECK)
SUPPLEMENTAL_FILE_BMP_PROBE := Linux/Fixtures/SupplementalFileBMPProbe.HC
DISTRO_MEDIA += $(SUPPLEMENTAL_FILE_BMP_PROBE)
DISTRO_ARGS += --file-at $(SUPPLEMENTAL_FILE_BMP_PROBE) $(SUPPLEMENTAL_FILE_BMP_PROBE)
SUPPLEMENTAL_EDITING_PROBE := Linux/Fixtures/SupplementalEditingProbe.HC
DISTRO_MEDIA += $(SUPPLEMENTAL_EDITING_PROBE)
DISTRO_ARGS += --file-at $(SUPPLEMENTAL_EDITING_PROBE) $(SUPPLEMENTAL_EDITING_PROBE)
SUPPLEMENTAL_REINDENT_PROBE := Linux/Fixtures/SupplementalReindentProbe.HC
DISTRO_MEDIA += $(SUPPLEMENTAL_REINDENT_PROBE)
DISTRO_ARGS += --file-at $(SUPPLEMENTAL_REINDENT_PROBE) $(SUPPLEMENTAL_REINDENT_PROBE)
SUPPLEMENTAL_SPRITE_PROBE := Linux/Fixtures/SupplementalSpriteProbe.HC
DISTRO_MEDIA += $(SUPPLEMENTAL_SPRITE_PROBE)
DISTRO_ARGS += --file-at $(SUPPLEMENTAL_SPRITE_PROBE) $(SUPPLEMENTAL_SPRITE_PROBE)
SUPPLEMENTAL_KEY_HELP_PROBE := Linux/Fixtures/SupplementalKeyHelpProbe.HC
DISTRO_MEDIA += $(SUPPLEMENTAL_KEY_HELP_PROBE)
DISTRO_ARGS += --file-at $(SUPPLEMENTAL_KEY_HELP_PROBE) $(SUPPLEMENTAL_KEY_HELP_PROBE)
VOID_ARGS_PROBE := Linux/Fixtures/VoidArgsProbe.HC
DISTRO_MEDIA += $(VOID_ARGS_PROBE)
DISTRO_ARGS += --file-at $(VOID_ARGS_PROBE) $(VOID_ARGS_PROBE)
DISTRO_MEDIA += $(SUPPLEMENTAL_RAW_PROBE)
DISTRO_ARGS += --file-at $(SUPPLEMENTAL_RAW_PROBE) $(SUPPLEMENTAL_RAW_PROBE)
BINREP_PATCH_PROBE := Linux/Fixtures/BinRepPatchProbe.HC
DISTRO_MEDIA += $(BINREP_PATCH_PROBE)
DISTRO_ARGS += --file-at $(BINREP_PATCH_PROBE) $(BINREP_PATCH_PROBE)
DISTRO_MEDIA += Adam/DevInfo.HC
DISTRO_ARGS += --file-at Adam/DevInfo.HC "$(ADAM_STARTUP_ROOT)Adam/DevInfo.HC"
CORE_LANGUAGE_DEMOS := $(addprefix Demo/,DateTime.HC Define.HC Exceptions.HC KeyBitMap.HC MemDemo.HC MsgLoop.HC NullCase.HC ParenWarn.HC Print.HC RandDemo.HC ScrnCodes.HC SubSwitch.HC)
DISTRO_MEDIA += $(CORE_LANGUAGE_DEMOS)
DISTRO_ARGS += $(foreach source,$(CORE_LANGUAGE_DEMOS),--file-at $(source) $(source))
DISTRO_MEDIA += Demo/OnceDemo.HC
DISTRO_ARGS += --file-at Demo/OnceDemo.HC Demo/OnceDemo.HC
DISK_BLOCK_PROBE := Linux/Fixtures/DiskBlockExceptionProbe.HC Linux/Fixtures/DiskDumpProbe.HC
DISTRO_MEDIA += $(DISK_BLOCK_PROBE)
DISTRO_ARGS += $(foreach probe,$(DISK_BLOCK_PROBE),--file-at $(probe) $(probe))
DICTIONARY_MARKER_DEMO := Demo/SuggestSpelling.HC
DICTIONARY_MARKER_PROBE := Linux/Fixtures/DictionaryMarkerProbe.HC
DISTRO_MEDIA += $(DICTIONARY_MARKER_DEMO) $(DICTIONARY_MARKER_PROBE)
DISTRO_ARGS += $(foreach file,$(DICTIONARY_MARKER_DEMO) $(DICTIONARY_MARKER_PROBE),--file-at $(file) $(file))
DISTRO_MEDIA += Doc/Comm.HC
DISTRO_ARGS += --file-at Doc/Comm.HC Doc/Comm.HC
DISTRO_MEDIA += Misc/DoDistro.HC
DISTRO_ARGS += --compress-at Misc/DoDistro.HC.Z Misc/DoDistro.HC
DISTRO_MEDIA += Misc/OSTestSuite.HC
DISTRO_ARGS += --file-at Misc/OSTestSuite.HC Misc/OSTestSuite.HC
DISTRO_MEDIA += Demo/MultiCore/LoadTest.HC Demo/Templates/InEdUtil.IN
DISTRO_ARGS += --file-at Demo/MultiCore/LoadTest.HC Demo/MultiCore/LoadTest.HC --file-at Demo/Templates/InEdUtil.IN Demo/Templates/InEdUtil.IN
DISTRO_MEDIA += $(NATIVE_LINK_MODULE)
DISTRO_ARGS += --file-at Compiler/Native/NativeLink.BIN $(NATIVE_LINK_MODULE)
DISTRO_MEDIA += $(NATIVE_KERNEL_IMAGE_MODULE)
DISTRO_ARGS += --file-at Compiler/Native/NativeKernelImage.BIN $(NATIVE_KERNEL_IMAGE_MODULE)
DISTRO_MEDIA += Demo/Lectures/InterruptDemo.HC
DISTRO_ARGS += --file-at Demo/Lectures/InterruptDemo.HC Demo/Lectures/InterruptDemo.HC
PCI_INTERRUPT_FILES := Demo/Lectures/PCIInterrupts.HC Linux/Fixtures/PCIInterruptsProbe.HC
DISTRO_MEDIA += $(PCI_INTERRUPT_FILES)
DISTRO_ARGS += $(foreach asset,$(PCI_INTERRUPT_FILES),--file-at $(asset) $(asset))
COMPILER_LECTURES := $(addprefix Demo/Lectures/,NegDisp.HC Optimization.HC FixedPointAdvanced.HC MiniCompiler.HC AndNotMod.HC FixedPoint.HC) Demo/SubIntAccess.HC
ASSEMBLER_DEMOS := $(addprefix Demo/Asm/,AsmAndC1.HC AsmAndC2.HC AsmAndC3.HC AsmHelloWorld.HC BuzzFizz.HC DivByHand.HC MulByHand.HC PutDec.HC)
COMPILER_LECTURES += Demo/Carry.HC Demo/TimeIns.HC
DISTRO_MEDIA += $(COMPILER_LECTURES) $(ASSEMBLER_DEMOS)
DISTRO_ARGS += $(foreach asset,$(COMPILER_LECTURES) $(ASSEMBLER_DEMOS),--file-at $(asset) $(asset))
INFILE_DEMOS := $(addprefix Demo/InFile/,InDir.IN InEd.IN InPopUp.HC InPopUpWait.IN InProfile.IN InSetIP.HC)
DISTRO_MEDIA += $(INFILE_DEMOS)
DISTRO_ARGS += $(foreach asset,$(INFILE_DEMOS),--file-at $(asset) $(asset))
F64_FILE_DEMOS := $(addprefix Demo/SortFileDemo/,F64FileGen.HC F64FileSort.HC)
DISTRO_MEDIA += $(F64_FILE_DEMOS)
DISTRO_ARGS += $(foreach asset,$(F64_FILE_DEMOS),--file-at $(asset) $(asset))
DOLDOC_CONVERSION_DEMOS := $(addprefix Demo/ToHtmlToTXTDemo/,HtmlGen.HC TXTGen.HC ToHtml.HC)
DISTRO_MEDIA += $(DOLDOC_CONVERSION_DEMOS)
DISTRO_ARGS += $(foreach asset,$(DOLDOC_CONVERSION_DEMOS),--file-at $(asset) $(asset))
DOLDOC_DEMOS := $(addprefix Demo/DolDoc/,Data.HC DefineStr.HC FileRead.HC TextDemo.HC TreeDemo.HC)
DOLDOC_DEMOS += Demo/DolDoc/MenuSprite.HC Demo/DolDoc/NumBible.HC
DISTRO_MEDIA += $(DOLDOC_DEMOS)
DISTRO_ARGS += $(foreach asset,$(DOLDOC_DEMOS),--file-at $(asset) $(asset))
FILE_TEMPLATE_DEMOS := $(addprefix Demo/Templates/,Util1.HC Util2.HC)
FILE_MASK_RETRY_PROBE := Linux/Fixtures/FileMaskRetryProbe.HC
DISTRO_MEDIA += $(FILE_TEMPLATE_DEMOS) $(FILE_MASK_RETRY_PROBE)
DISTRO_ARGS += $(foreach asset,$(FILE_TEMPLATE_DEMOS) $(FILE_MASK_RETRY_PROBE),--file-at $(asset) $(asset))
LANGUAGE_TEMPLATE_DEMOS := $(addprefix Demo/Templates/,Lex1.HC Registry1.HC)
LANGUAGE_TEMPLATE_PROBE := Linux/Fixtures/LanguageTemplatesProbe.HC
DISTRO_MEDIA += $(LANGUAGE_TEMPLATE_DEMOS) $(LANGUAGE_TEMPLATE_PROBE)
DISTRO_ARGS += $(foreach asset,$(LANGUAGE_TEMPLATE_DEMOS) $(LANGUAGE_TEMPLATE_PROBE),--file-at $(asset) $(asset))
RANGE_DEMOS := Demo/MagicPairs.HC Demo/Templates/MultiCore1.HC
DISTRO_MEDIA += $(RANGE_DEMOS)
DISTRO_ARGS += $(foreach asset,$(RANGE_DEMOS),--file-at $(asset) $(asset))
DEBUGGER_DEMOS := Demo/DbgDemo.HC Demo/Spy.HC
DISTRO_MEDIA += $(DEBUGGER_DEMOS)
DISTRO_ARGS += $(foreach asset,$(DEBUGGER_DEMOS),--file-at $(asset) $(asset))
SEARCH_DEMOS := Demo/PhoneNumWords.HC Demo/DolDoc/UnusedDefine.HC Linux/Fixtures/SearchDemosProbe.HC
SEARCH_DEMOS += Demo/WordSearch.HC $(addprefix Apps/Vocabulary/,Load.HC Run.HC VocabQuiz.HC)
DISTRO_MEDIA += $(SEARCH_DEMOS)
DISTRO_ARGS += $(foreach asset,$(SEARCH_DEMOS),--file-at $(asset) $(asset))
WEB_LOG_DEMOS := $(addprefix Demo/WebLogDemo/,WebLogRep.HC WebLogScramble.HC \
	access_150211.LOG access_150212.LOG access_150213.LOG \
	access_170605.log access_170606.log access_170622.log)
WEB_LOG_PROBE := Linux/Fixtures/WebLogDemoProbe.HC
SPRITE_GAME_APPS := $(addprefix Apps/Strut/,Load.HC Run.HC Strut.HC) Demo/Games/Zing.HC Demo/Games/ElephantWalk.HC
DISTRO_MEDIA += $(SPRITE_GAME_APPS)
DISTRO_ARGS += $(foreach asset,$(SPRITE_GAME_APPS),--file-at $(asset) $(asset))
DISTRO_MEDIA += $(WEB_LOG_DEMOS) $(WEB_LOG_PROBE)
DISTRO_ARGS += $(foreach asset,$(WEB_LOG_DEMOS) $(WEB_LOG_PROBE),--file-at $(asset) $(asset))
HORIZONTAL_LINES_PROBE := Linux/Fixtures/HorizontalLinesProbe.HC
DISTRO_MEDIA += $(HORIZONTAL_LINES_PROBE)
DISTRO_ARGS += --file-at $(HORIZONTAL_LINES_PROBE) $(HORIZONTAL_LINES_PROBE)
DIAGONAL_LINES_PROBE := Linux/Fixtures/DiagonalLineProbe.HC
DISTRO_MEDIA += $(DIAGONAL_LINES_PROBE)
DISTRO_ARGS += --file-at $(DIAGONAL_LINES_PROBE) $(DIAGONAL_LINES_PROBE)
BITMAP_TRANSFORM_PROBE := Linux/Fixtures/BitmapTransformProbe.HC
DISTRO_MEDIA += $(BITMAP_TRANSFORM_PROBE)
DISTRO_ARGS += --file-at $(BITMAP_TRANSFORM_PROBE) $(BITMAP_TRANSFORM_PROBE)
WORD_DEFAULT_PROBE := Linux/Fixtures/WordDefaultProbe.HC
DISTRO_MEDIA += $(WORD_DEFAULT_PROBE)
DISTRO_ARGS += --file-at $(WORD_DEFAULT_PROBE) $(WORD_DEFAULT_PROBE)
FLOAT_EQUALITY_PROBE := Linux/Fixtures/FloatEqualityProbe.HC
DISTRO_MEDIA += $(FLOAT_EQUALITY_PROBE)
DISTRO_ARGS += --file-at $(FLOAT_EQUALITY_PROBE) $(FLOAT_EQUALITY_PROBE)
FLOOD_SPAN_PROBE := Linux/Fixtures/FloodSpanBench.HC
DISTRO_MEDIA += $(FLOOD_SPAN_PROBE)
DISTRO_ARGS += --file-at $(FLOOD_SPAN_PROBE) $(FLOOD_SPAN_PROBE)
SCREEN_COMPOSE_PROBE := Linux/Fixtures/ScreenComposeBench.HC
DISTRO_MEDIA += $(SCREEN_COMPOSE_PROBE)
DISTRO_ARGS += --file-at $(SCREEN_COMPOSE_PROBE) $(SCREEN_COMPOSE_PROBE)
SCHEDULED_FRAMES_PROBE := Linux/Fixtures/ScheduledFramesProbe.HC
DISTRO_MEDIA += $(SCHEDULED_FRAMES_PROBE)
DISTRO_ARGS += --file-at $(SCHEDULED_FRAMES_PROBE) $(SCHEDULED_FRAMES_PROBE)
REFERENCE_DOCS := $(addprefix Doc/,Asm.DD AutoComplete.DD Bit.DD BlkChain.DD Boot.DD CharOverview.DD Charter.DD \
	ChgLog.DD CompilerOverview.DD CutCorners.DD D3.DD Date.DD DbgFunSeg.DD \
	DbgOverview.DD Define.DD Demands.DD Directives.DD DolDocOverview.DD FAQ.DD \
	Features.DD FileLowLevel.DD Frame.DD Glossary.DD GraphicsOverview.DD GuideLines.DD \
	Hash.DD HelloWorld.DD HolyC.DD InFile.DD Install.DD Job.DD KeyAlloc.DD \
	KeyDev.DD Lex.DD MemOverview.DD Menus.DD Mouse.DD Msgs.DD MultiCore.DD \
	NewASCII.DD Once.DD Options.DD Pags.DD PreProcessor.DD Print.DD Que.DD \
	Quirks.DD RedSea.DD Reliability.DD Requirements.DD ScopingLinkage.DD Snd.DD StdOutTask.DD \
	StdTempleOSPC.DD Strategy.DD Streams.DD TOSZ.DD TimeCycles.DD TimeDate.DD TimeHPET.DD \
	TimeJiffy.DD Upgrade.DD WhyNotMore.DD Windows.DD)
REFERENCE_DOCS += Demo/AcctExample/PersonalMenu.DD Demo/AcctExample/PersonalNotes.DD \
	Demo/AcctExample/TOS/TOSPolicies.DD Demo/DolDoc/DemoDoc.DD \
	Demo/Games/Stadium/StadiumBG.DD Demo/InFile/InEd.DD \
	Demo/Lectures/64BitAsmQuiz.DD Demo/ToHtmlToTXTDemo/DemoInPage.DD
DISTRO_MEDIA += $(REFERENCE_DOCS)
DISTRO_ARGS += $(foreach doc,$(REFERENCE_DOCS),--compress-at $(doc).Z $(doc))
ACCOUNT_EXAMPLE := $(wildcard Demo/AcctExample/*.HC Demo/AcctExample/TOS/*.HC)
DISTRO_MEDIA += $(ACCOUNT_EXAMPLE)
DISTRO_ARGS += $(foreach source,$(ACCOUNT_EXAMPLE),--compress-at $(source).Z $(source))
HEAP_LOG_HC := Adam/Opt/Utils/HeapLog.HC
MEM_REP_HC := Adam/Opt/Utils/MemRep.HC
DISTRO_MEDIA += $(HEAP_LOG_HC) $(MEM_REP_HC) Doc/HeapDbg.DD
DISTRO_ARGS += $(foreach source,$(HEAP_LOG_HC) $(MEM_REP_HC),--file-at $(source) "$(ADAM_STARTUP_ROOT)$(source)") \
	--file-at Doc/HeapDbg.DD Doc/HeapDbg.DD
$(FRAME_PTR_TEST_ISO): $(HEAP_LOG_HC) $(MEM_REP_HC)
$(FRAME_PTR_TEST_ISO): private COMPILER_ISO_ARGS += $(foreach source,$(HEAP_LOG_HC) $(MEM_REP_HC),--file-at $(source) $(source))
RING3_DEMO := Demo/Lectures/Ring3.HC
DISTRO_MEDIA += $(RING3_DEMO)
DISTRO_ARGS += --file-at $(RING3_DEMO) $(RING3_DEMO)
COMPILER_DEMOS := Demo/CompileDemo.HC Demo/GlblVars.HC Demo/RadixSort.HC Demo/StkGrow.HC
DIRECTIVES_DEMO := Demo/Directives.HC
DISTRO_MEDIA += $(COMPILER_DEMOS) $(DIRECTIVES_DEMO)
DISTRO_ARGS += $(foreach asset,$(COMPILER_DEMOS),--file-at $(asset) $(asset))
DISTRO_ARGS += --compress-at $(DIRECTIVES_DEMO).Z $(DIRECTIVES_DEMO)
DVD_INSTALLER_HC := $(addprefix Adam/Opt/Boot/,BootDVD.HC BootDVDIns.HC DskISORedSea.HC)
HOME_BOOT_HC := $(addprefix Adam/Opt/Boot/,MakeBoot.HC BootHD.HC BootHDIns.HC \
	BootMHD.HC BootMHD2.HC BootMHDIns.HC BootRAM.HC)
HOME_UTILS_HC := $(addprefix Adam/Opt/Utils/,MakeUtils.HC Diff.HC Find.HC LineRep.HC \
	LinkChk.HC Merge.HC Profiler.HC StrUtils.HC DocUtils.HC ToDolDoc.HC ToTXT.HC TOS.HC)
DISTRO_MEDIA += $(DVD_INSTALLER_HC) $(HOME_BOOT_HC) $(HOME_UTILS_HC)
DISTRO_ARGS += $(foreach asset,$(DVD_INSTALLER_HC) $(HOME_BOOT_HC) $(HOME_UTILS_HC),\
	--file-at $(asset) "$(ADAM_STARTUP_ROOT)$(asset)")
DSK_PRT_HC := Adam/ABlkDev/DskPrt.HC
DSK_CHK_HC := Adam/ABlkDev/DskChk.HC
DISTRO_MEDIA += $(DSK_PRT_HC) $(DSK_CHK_HC)
DISTRO_ARGS += --file-at $(DSK_PRT_HC) "$(ADAM_STARTUP_ROOT)$(DSK_PRT_HC)" \
	--file-at $(DSK_CHK_HC) "$(ADAM_STARTUP_ROOT)$(DSK_CHK_HC)"
include Apps/MakeApps.mk
include Linux/MakeOriginalStartup.mk

HOME_DEFAULT_TOOLS_ISO := $(BUILD)/home-default-tools.iso
ACCOUNT_HOME_ISO := $(BUILD)/account-home.iso
ACCOUNT_HOME_FILES := $(ACCOUNT_EXAMPLE) $(filter Demo/AcctExample/%,$(REFERENCE_DOCS))
ACCOUNT_HOME_PROBE := Linux/Fixtures/AccountHomeProbe.HC
HOME_DEFAULT_TOOLS_PROBE := Linux/Fixtures/HomeDefaultToolsProbe.HC
POST_INSTALL_PROBE := Linux/Fixtures/PostInstallProbe.HC
MP_RADIX_TEST_ISO := $(BUILD)/mp-radix-test.iso
QSORT4_PROBE := Linux/Fixtures/QSort4Probe.HC
SCALED_INC_DEC_PROBE := Linux/Fixtures/ScaledIncDecProbe.HC
$(ISO) $(HDD_IMAGE) $(HOME_DEFAULT_TOOLS_ISO) $(ACCOUNT_HOME_ISO) $(MP_RADIX_TEST_ISO): $(AC_STANDBY)
$(ISO) $(HDD_IMAGE) $(HOME_DEFAULT_TOOLS_ISO) $(ACCOUNT_HOME_ISO) $(MP_RADIX_TEST_ISO): private DISTRO_STANDBY_ARGS := --compress-at $(AC_STANDBY).Z $(AC_STANDBY)

$(ISO) $(HOME_DEFAULT_TOOLS_ISO) $(ACCOUNT_HOME_ISO) $(MP_RADIX_TEST_ISO): $(KERNEL) $(NATIVE_MAP_FILES)
$(ISO) $(HOME_DEFAULT_TOOLS_ISO) $(ACCOUNT_HOME_ISO) $(MP_RADIX_TEST_ISO): private BOOT_KERNEL := $(KERNEL)
$(ISO) $(HOME_DEFAULT_TOOLS_ISO) $(ACCOUNT_HOME_ISO) $(MP_RADIX_TEST_ISO): private BOOT_MAP_ARGS := $(NATIVE_MAP_ARGS)
$(HOME_DEFAULT_TOOLS_ISO): $(HOME_DEFAULT_TOOLS_PROBE) $(POST_INSTALL_PROBE)
$(HOME_DEFAULT_TOOLS_ISO): private BOOT_FIXTURE_ARGS := --file $(HOME_DEFAULT_TOOLS_PROBE) --file $(POST_INSTALL_PROBE)
$(ACCOUNT_HOME_ISO): $(ACCOUNT_HOME_FILES) $(ACCOUNT_HOME_PROBE)
$(ACCOUNT_HOME_ISO): private BOOT_FIXTURE_ARGS := --file $(ACCOUNT_HOME_PROBE) $(foreach p,$(ACCOUNT_HOME_FILES),\
	--compress-at $(patsubst Demo/AcctExample/%,Home/%,$(p)).Z $(p))
$(MP_RADIX_TEST_ISO): $(QSORT4_PROBE) $(SCALED_INC_DEC_PROBE)
$(MP_RADIX_TEST_ISO): private BOOT_FIXTURE_ARGS := --file $(QSORT4_PROBE) --file $(SCALED_INC_DEC_PROBE)

# Diagnostic media keep the two startup terminals for the task and heap probes.
WIN_MOUSE_PROBES := $(addprefix Linux/Fixtures/,DocMouseReleaseProbe.HC \
	DocPendingReleaseProbe.HC ControlCaptureOriginProbe.HC MenuFocusProbe.HC \
	WindowPixelBoundsProbe.HC WindowBorderUnwindProbe.HC DocReleaseUnwindProbe.HC \
	WindowGrabUnwindProbe.HC WindowPointerProbe.HC)
$(TEST_ISO): $(TEST_KERNEL) $(TEST_NATIVE_MAP_FILES) Linux/Fixtures/ScreenProbe.HC Linux/Fixtures/FileMgrProbe.HC Linux/Fixtures/DVDInstallerProbe.HC $(WIN_MOUSE_PROBES)
$(TEST_ISO): private BOOT_KERNEL := $(TEST_KERNEL)
$(TEST_ISO): private BOOT_MAP_ARGS := $(TEST_NATIVE_MAP_ARGS)
$(TEST_ISO): private BOOT_FIXTURE_ARGS := --file-at Linux/Fixtures/ScreenProbe.HC Linux/Fixtures/ScreenProbe.HC \
	--file-at Linux/Fixtures/FileMgrProbe.HC Linux/Fixtures/FileMgrProbe.HC --file Linux/Fixtures/DVDInstallerProbe.HC \
	$(addprefix --file ,$(WIN_MOUSE_PROBES))
$(ISO) $(TEST_ISO) $(HOME_DEFAULT_TOOLS_ISO) $(ACCOUNT_HOME_ISO) $(MP_RADIX_TEST_ISO): $(LOADER) $(ISO_TOOL) $(DISTRO_MEDIA) Linux/MakeDistro.mk
	$(ISO_TOOL) $(LOADER) $(BOOT_KERNEL) $@ $(DISTRO_ARGS) $(BOOT_MAP_ARGS) $(BOOT_FIXTURE_ARGS) --dir Tmp/ScrnShots

.PHONY: test-home-default-tools
test-home-default-tools: $(HOME_DEFAULT_TOOLS_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --home-default-tools "$(QEMU)" $(HOME_DEFAULT_TOOLS_ISO) $(BUILD)/home-default-tools
test: test-home-default-tools

.PHONY: test-post-install
test-post-install: $(HOME_DEFAULT_TOOLS_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --post-install "$(QEMU)" $< $(BUILD)/post-install
test: test-post-install

.PHONY: test-account-home
test-account-home: $(ACCOUNT_HOME_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --account-home "$(QEMU)" $< $(BUILD)/account-home
test: test-account-home

TEXT_DESKTOP_ISO := $(BUILD)/text-desktop.iso
TEXT_DESKTOP_KERNEL := $(BUILD)/Kernel/KernelText.BIN.C

$(BUILD)/Kernel/KStart16Text.asm.o: Kernel/KStart16.asm Kernel/KernelA.inc Kernel/KCfg.inc Linux/MakeDistro.mk
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -DKCFG_TEXT_MODE=1 -g -F dwarf -f elf64 -o $@ $<

$(BUILD)/Kernel/KernelText.elf: $(subst $(BUILD)/Kernel/KStart16.asm.o,$(BUILD)/Kernel/KStart16Text.asm.o,$(ASM_OBJ)) $(CXX_OBJ) Kernel/Kernel.ld $(KERNEL_SOURCE_LISTS) $(BIN_TOOL) Linux/MakeBootMedia.mk
	$(LINK_KERNEL)

$(TEXT_DESKTOP_KERNEL): $(BUILD)/Kernel/KernelText.elf
	$(BIN_TOOL) --kernel-image $< $@

$(TEXT_DESKTOP_ISO): $(TEXT_DESKTOP_KERNEL) $(LOADER) $(ISO_TOOL) $(DISTRO_MEDIA) $(AC_STANDBY) Linux/MakeDistro.mk
	$(ISO_TOOL) $(LOADER) $(TEXT_DESKTOP_KERNEL) $@ $(DISTRO_ARGS) --compress-at $(AC_STANDBY).Z $(AC_STANDBY) --dir Tmp/ScrnShots

.PHONY: test-text-desktop
test-text-desktop: $(TEXT_DESKTOP_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --text-desktop "$(QEMU)" $< $(BUILD)/text-desktop

test: test-text-desktop

NO_MP_ISO := $(BUILD)/no-mp-test.iso
NO_MP_KERNEL := $(BUILD)/Kernel/KernelNoMP.BIN.C

$(BUILD)/Kernel/KStart32NoMP.asm.o: Kernel/KStart32.asm Kernel/KernelA.inc Kernel/KCfg.inc Linux/MakeDistro.mk
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -DKCFG_NO_MP=1 -f elf64 -o $@ $<

$(BUILD)/Kernel/KernelNoMP.elf: $(subst $(BUILD)/Kernel/KStart32.asm.o,$(BUILD)/Kernel/KStart32NoMP.asm.o,$(TEST_ASM_OBJ)) $(TEST_CXX_OBJ) Kernel/Kernel.ld $(KERNEL_SOURCE_LISTS) $(BIN_TOOL) Linux/MakeBootMedia.mk
	$(LINK_KERNEL)

$(NO_MP_KERNEL): $(BUILD)/Kernel/KernelNoMP.elf
	$(BIN_TOOL) --kernel-image $< $@

$(NO_MP_ISO): $(NO_MP_KERNEL) $(KCFG_BOOT_MEDIA) Linux/MakeDistro.mk
	$(ISO_TOOL) $(LOADER) $(NO_MP_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home

.PHONY: test-kernel-mp
test-kernel-mp: $(TEST_ISO) $(NO_MP_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --kernel-mp "$(QEMU)" $(TEST_ISO) one-cpu $(BUILD)/kernel-mp-one-cpu
	$(BOOT_TEST) --kernel-mp "$(QEMU)" $(TEST_ISO) smp $(BUILD)/kernel-mp-smp
	$(BOOT_TEST) --kernel-mp "$(QEMU)" $(NO_MP_ISO) no-mp $(BUILD)/kernel-no-mp

test: test-kernel-mp

DONT_PROBE_ISO := $(BUILD)/dont-probe-test.iso
DONT_PROBE_KERNEL := $(BUILD)/Kernel/KernelDontProbe.BIN.C

$(BUILD)/Kernel/KStart32DontProbe.asm.o: Kernel/KStart32.asm Kernel/KernelA.inc Kernel/KCfg.inc Linux/MakeDistro.mk
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -DKCFG_DONT_PROBE=1 -f elf64 -o $@ $<

$(BUILD)/Kernel/KernelDontProbe.elf: $(subst $(BUILD)/Kernel/KStart32.asm.o,$(BUILD)/Kernel/KStart32DontProbe.asm.o,$(TEST_ASM_OBJ)) $(TEST_CXX_OBJ) Kernel/Kernel.ld $(KERNEL_SOURCE_LISTS) $(BIN_TOOL) Linux/MakeBootMedia.mk
	$(LINK_KERNEL)

$(DONT_PROBE_KERNEL): $(BUILD)/Kernel/KernelDontProbe.elf
	$(BIN_TOOL) --kernel-image $< $@

$(DONT_PROBE_ISO): $(DONT_PROBE_KERNEL) $(KCFG_BOOT_MEDIA) Linux/MakeDistro.mk
	$(ISO_TOOL) $(LOADER) $(DONT_PROBE_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home

.PHONY: test-dont-probe
test-dont-probe: $(DONT_PROBE_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --dont-probe "$(QEMU)" $< $(DONT_PROBE_KERNEL) $(BUILD)/dont-probe

test: test-dont-probe

.PHONY: test-staff-mode
test-staff-mode: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --staff-mode "$(QEMU)" $(TEST_ISO) $(BUILD)/staff-mode

test: test-staff-mode

.PHONY: test-dvd-installer-source
test-dvd-installer-source: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --dvd-installer-source "$(QEMU)" $(TEST_ISO) $(BUILD)/dvd-installer-source
test: test-dvd-installer-source

DISC_PACKET_TEST := $(BUILD)/Linux/TestDiscPackets
$(DISC_PACKET_TEST): Linux/TestDiscPackets.cpp Kernel/BlkDev/DskCDDVDImage.hpp
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

.PHONY: test-disc-packets
test-disc-packets: $(DISC_PACKET_TEST)
	$(DISC_PACKET_TEST)
test: test-disc-packets

DSK_PRT_SOURCE_PROBE := Linux/Fixtures/DskPrtSourceProbe.HC
$(DSK_PRT_SOURCE_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(DSK_PRT_HC) $(DSK_PRT_PROBE) $(DSK_PRT_SOURCE_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home \
		--file-at $(DSK_PRT_HC) $(DSK_PRT_HC) --file-at $(DSK_PRT_PROBE) $(DSK_PRT_PROBE) \
		--file-at DskPrtProbe.HC $(DSK_PRT_SOURCE_PROBE)

.PHONY: test-dsk-prt-source
test-dsk-prt-source: $(BOOT_TEST) $(DSK_PRT_SOURCE_ISO)
	$(BOOT_TEST) --dsk-prt-source "$(QEMU)" $(DSK_PRT_SOURCE_ISO)
test: test-dsk-prt-source

DSK_CHK_SOURCE_PROBE := Linux/Fixtures/DskChkSourceProbe.HC
$(DSK_CHK_SOURCE_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(DSK_CHK_HC) $(DISK_CHECK_PROBE) $(DSK_CHK_SOURCE_PROBE) $(COMPILER_RESOURCE) $(COMPILER_MODULE)
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Home \
		--file-at $(DSK_CHK_HC) $(DSK_CHK_HC) --file-at $(DISK_CHECK_PROBE) $(DISK_CHECK_PROBE) \
		--file-at DskChkProbe.HC $(DSK_CHK_SOURCE_PROBE)

.PHONY: test-disk-check-source
test-disk-check-source: $(BOOT_TEST) $(DSK_CHK_SOURCE_ISO) $(FAT_WRITE_DISK)
	$(BOOT_TEST) --disk-check-source "$(QEMU)" $(DSK_CHK_SOURCE_ISO) $(FAT_WRITE_DISK)
test: test-disk-check-source

HDD_PROBE := Linux/Fixtures/HDBootProbe.HC
$(HDD_TEST_IMAGE): HDD_EXTRA_ARGS := --file-at HDBootProbe.HC $(HDD_PROBE)
$(HDD_TEST_IMAGE): $(HDD_TEST_KERNEL) $(HDD_PROBE)
$(HDD_TEST_IMAGE): private BOOT_KERNEL := $(HDD_TEST_KERNEL)
$(HDD_IMAGE): HDD_EXTRA_ARGS = $(subst $(KERNEL_MAP),$(HDD_KERNEL_MAP),$(NATIVE_MAP_ARGS))
$(HDD_IMAGE): $(HDD_KERNEL) $(HDD_KERNEL_MAP) $(filter-out $(KERNEL_MAP),$(NATIVE_MAP_FILES))
$(HDD_IMAGE): private BOOT_KERNEL := $(HDD_KERNEL)
$(HDD_IMAGE) $(HDD_TEST_IMAGE): $(FAT_TOOL) $(HDD_LOADERS) $(DISTRO_MEDIA) Linux/MakeDistro.mk
	$(FAT_TOOL) $@ boot $(HDD_BOOT_LETTER) $(HDD_LOADERS) $(BOOT_KERNEL) $(DISTRO_ARGS) $(HDD_EXTRA_ARGS)
