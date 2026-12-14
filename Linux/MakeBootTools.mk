COMPRESS_TEST := $(BUILD)/Linux/TestCompress
STR_COMPARE_TEST := $(BUILD)/Linux/TestStrCompare
DATE_TEST := $(BUILD)/Linux/TestKDate
TOSZ_COMMON := Linux/TOSZCommon.cpp Linux/TOSZMedia.cpp Kernel/Compress.UCPP
TOSZ_HEADERS := Linux/TOSZ.hpp Linux/TOSZNotes.inc Linux/BootMedia.hpp Kernel/Compress.UHPP
TOSZ_TOOL := $(BUILD)/Linux/TOSZ
TOSZ_DOWNLOAD_TOOL := $(BUILD)/Downloads/Linux/TOSZ
TOSZ_TEST := $(BUILD)/Linux/TestTOSZ

$(TOSZ_TOOL): Linux/TOSZ.CPP $(TOSZ_COMMON) $(TOSZ_HEADERS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -ffp-contract=off -o $@ -x c++ $< $(TOSZ_COMMON)

$(TOSZ_DOWNLOAD_TOOL): Downloads/Linux/TOSZ.CPP $(TOSZ_COMMON) $(TOSZ_HEADERS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -ffp-contract=off -o $@ -x c++ $< $(TOSZ_COMMON)

$(TOSZ_TEST): Linux/TestTOSZ.cpp Linux/TOSZMedia.cpp Kernel/Compress.UCPP $(TOSZ_HEADERS)
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -ffp-contract=off -o $@ -x c++ Linux/TestTOSZ.cpp Linux/TOSZMedia.cpp Kernel/Compress.UCPP

.PHONY: host-tools test-tosz
host-tools: $(TOSZ_TOOL) $(TOSZ_DOWNLOAD_TOOL)
test-tosz: host-tools $(TOSZ_TEST)
	$(TOSZ_TEST) $(TOSZ_TOOL) $(TOSZ_DOWNLOAD_TOOL) $(STARTUP_FIXTURE) Linux/Fixtures/KDbg.HC.Z

test: test-tosz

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

.PHONY: test-boot-tools
test-boot-tools: $(COMPRESS_TEST) $(STR_COMPARE_TEST) $(DATE_TEST)
	$(COMPRESS_TEST) $(STARTUP_FIXTURE) Linux/Fixtures/KDbg.HC.Z
	$(STR_COMPARE_TEST)
	$(DATE_TEST)
