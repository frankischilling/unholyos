COMPRESS_TEST := $(BUILD)/Linux/TestCompress
STR_COMPARE_TEST := $(BUILD)/Linux/TestStrCompare
DATE_TEST := $(BUILD)/Linux/TestKDate
CMOS_TEST := $(BUILD)/Linux/TestCMOS
TOSZ_TOOL := $(BUILD)/Linux/TOSZ
TOSZ_DOWNLOAD_TOOL := $(BUILD)/Downloads/Linux/TOSZ
TOSZ_TEST := $(BUILD)/Linux/TestTOSZ
TOSZ_PROGRAMS := $(TOSZ_TOOL) $(TOSZ_DOWNLOAD_TOOL) $(TOSZ_TEST)
TOSZ_COMMON := $(BUILD)/Linux/TOSZCommon.o
TOSZ_MEDIA := $(BUILD)/Linux/TOSZMedia.o $(BUILD)/Linux/TOSZCompress.o
TOSZ_OBJECTS := $(addsuffix .o,$(TOSZ_PROGRAMS)) $(TOSZ_COMMON) $(TOSZ_MEDIA)

$(TOSZ_TOOL).o: Linux/TOSZ.CPP
$(TOSZ_DOWNLOAD_TOOL).o: Downloads/Linux/TOSZ.CPP
$(TOSZ_TEST).o: Linux/TestTOSZ.cpp
$(TOSZ_COMMON): Linux/TOSZCommon.cpp
$(BUILD)/Linux/TOSZMedia.o: Linux/TOSZMedia.cpp
$(BUILD)/Linux/TOSZCompress.o: Kernel/Compress.UCPP
$(TOSZ_OBJECTS):
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -ffp-contract=off -MMD -MP -x c++ -c -o $@ $<
$(TOSZ_OBJECTS): Linux/MakeBootTools.mk

$(TOSZ_PROGRAMS): %: %.o
	$(HOSTCXX) $(HOSTCXXFLAGS) -ffp-contract=off -o $@ $^
$(TOSZ_TOOL) $(TOSZ_DOWNLOAD_TOOL): $(TOSZ_COMMON)
$(TOSZ_PROGRAMS): $(TOSZ_MEDIA)

-include $(TOSZ_OBJECTS:.o=.d)

.PHONY: host-tools test-tosz Linux/make_tosz Downloads/Linux/make_tosz
Linux/make_tosz: $(TOSZ_TOOL)
Downloads/Linux/make_tosz: $(TOSZ_DOWNLOAD_TOOL)
host-tools: $(TOSZ_TOOL) $(TOSZ_DOWNLOAD_TOOL)
test-tosz: $(TOSZ_TOOL) $(TOSZ_DOWNLOAD_TOOL) $(TOSZ_TEST)
	$(TOSZ_TEST) $(TOSZ_TOOL) $(TOSZ_DOWNLOAD_TOOL) $(STARTUP_FIXTURE) Linux/Fixtures/KDbg.HC.Z

test: test-tosz

GOD_WORD_TOOLS := $(addprefix $(BUILD)/,Linux/GodWords Linux/GodWords100 Linux/gw Downloads/Linux/gw)
GOD_PASSAGE := $(BUILD)/Linux/GodPassage
GOD_TEXT_TEST := $(BUILD)/Linux/TestGodText

$(BUILD)/Linux/Bible.TXT: Misc/Bible.TXT
	mkdir -p $(@D)
	cp $< $@

$(BUILD)/Linux/LinuxDict.TXT $(BUILD)/Downloads/Linux/LinuxDict.TXT: Home/Supplemental/Sup1Words/LinuxDict.TXT
	mkdir -p $(@D)
	cp $< $@

$(GOD_PASSAGE): | $(BUILD)/Linux/Bible.TXT
$(filter $(BUILD)/Linux/%,$(GOD_WORD_TOOLS)): | $(BUILD)/Linux/LinuxDict.TXT
$(BUILD)/Downloads/Linux/gw: | $(BUILD)/Downloads/Linux/LinuxDict.TXT
$(GOD_WORD_TOOLS) $(GOD_PASSAGE) $(GOD_TEXT_TEST): $(BUILD)/%: %.cpp Linux/GodText.hpp
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

.PHONY: test-god-text
host-tools: $(GOD_WORD_TOOLS) $(GOD_PASSAGE)
test-god-text: $(GOD_TEXT_TEST) $(GOD_PASSAGE) $(GOD_WORD_TOOLS)
	$^

test: test-god-text

$(COMPRESS_TEST): Linux/TestCompress.cpp Linux/BootMedia.hpp Kernel/Compress.UCPP \
	Kernel/Compress.UHPP $(KERNEL_A_HEADERS) Kernel/KernelB.UHPP
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ -x c++ Linux/TestCompress.cpp Kernel/Compress.UCPP

$(STR_COMPARE_TEST): Linux/TestStrCompare.cpp $(BUILD)/Kernel/StrA.asm.o
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -fno-pie -no-pie -mno-red-zone -o $@ $^

$(DATE_TEST): Linux/TestKDate.cpp $(BUILD)/Kernel/KDate.o $(KERNEL_A_HEADERS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -fno-pie -no-pie -Wl,--gc-sections -o $@ Linux/TestKDate.cpp $(BUILD)/Kernel/KDate.o

$(CMOS_TEST): Linux/TestCMOS.cpp Kernel/KDate.UCPP $(KERNEL_A_HEADERS) Kernel/KernelB.UHPP
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -MMD -MP -o $@ $<

-include $(CMOS_TEST).d

.PHONY: test-boot-tools
test-boot-tools: $(COMPRESS_TEST) $(STR_COMPARE_TEST) $(DATE_TEST) $(CMOS_TEST)
	$(COMPRESS_TEST) $(STARTUP_FIXTURE) Linux/Fixtures/KDbg.HC.Z
	$(STR_COMPARE_TEST)
	$(DATE_TEST)
	$(CMOS_TEST)
