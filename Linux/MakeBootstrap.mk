# Compile once per host source so ccache can serve fresh CI workspaces.
# The guest links a separate freestanding copy of Kernel/Compress.UCPP.
HOST_BOOT := $(BUILD)/Linux/Bootstrap
EXPAND_ARCHIVE := $(HOST_BOOT)/ExpandArchive
SUPPLEMENTAL_TOOL := $(HOST_BOOT)/SupplementalMedia
HOST_COMPRESS := $(HOST_BOOT)/Compress.o
DEBUG_DISTRO_TOOL := $(HOST_BOOT)/MakeDebugDistro
DOC_LINK_TOOL := $(BUILD)/Linux/DocLinkIndex
BOOT_TOOLS := $(TEST_PLAN) $(DOC_LINK_TOOL) $(BIN_TOOL) $(ISO_TOOL) $(FAT_TOOL) $(EXPAND_ARCHIVE) $(SUPPLEMENTAL_TOOL)
REFERENCE_CODE_TOOL := $(HOST_BOOT)/TestReferenceCode
BOOT_TOOLS += $(DEBUG_DISTRO_TOOL) $(REFERENCE_CODE_TOOL) $(PROBE_PROJECT_TOOL)

# The host verifiers share the same native linker and image packer.
# Their freestanding counterparts use different flags in Compiler/Native.
NATIVE_COMDAT_TEST := $(BUILD)/Linux/TestNativeComdat
RAW_COMPILER_TEST := $(BUILD)/Linux/TestRawCompilerLink
NATIVE_KERNEL_IMAGE_TEST := $(BUILD)/Linux/TestNativeKernelImage
RAW_KERNEL_TEST := $(BUILD)/Linux/TestRawKernelLink
HOST_LINK_TESTS := $(MAKE_BIN_TEST) $(NATIVE_COMDAT_TEST) $(RAW_COMPILER_TEST) \
                   $(NATIVE_KERNEL_IMAGE_TEST) $(RAW_KERNEL_TEST)
BOOT_TOOLS += $(HOST_LINK_TESTS)

HOST_DVD := $(addprefix $(HOST_BOOT)/,DskISORedSea.o DskISORedSeaImage.o)
BOOT_TOOL_OBJECTS := $(addsuffix .o,$(BOOT_TOOLS)) $(HOST_DVD) $(HOST_COMPRESS)
BOOT_TOOL_OBJECTS += $(HOST_BOOT)/NativeKernelImage.o $(HOST_BOOT)/NativeLink.o

$(TEST_PLAN).o: Linux/TestPlan.cpp
$(addsuffix .o,$(HOST_LINK_TESTS)): $(BUILD)/Linux/%.o: Linux/%.cpp
$(HOST_BOOT)/NativeLink.o: Compiler/Native/NativeLink.UCPP
$(DOC_LINK_TOOL).o: Linux/Bootstrap/DocLinkIndex.cpp
$(HOST_DVD): $(HOST_BOOT)/%.o: Adam/Opt/Boot/%.UCPP
$(HOST_BOOT)/NativeKernelImage.o: Compiler/Native/NativeKernelImage.UCPP
$(HOST_COMPRESS): Kernel/Compress.UCPP
$(addsuffix .o,$(filter $(HOST_BOOT)/%,$(BOOT_TOOLS))): $(HOST_BOOT)/%.o: Linux/Bootstrap/%.cpp

# Optimizing the DVD verifier at -O2 costs more time than it saves on each runner.
$(SUPPLEMENTAL_TOOL).o: private HOSTCXXFLAGS := $(HOSTCXXFLAGS:-O2=-Og)

$(BOOT_TOOL_OBJECTS):
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -MMD -MP -x c++ -c -o $@ $<
$(BOOT_TOOL_OBJECTS): Linux/MakeBootstrap.mk

$(BOOT_TOOLS): %: %.o
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $^

$(MAKE_BIN_TEST) $(NATIVE_COMDAT_TEST) $(RAW_COMPILER_TEST) $(RAW_KERNEL_TEST): $(HOST_BOOT)/NativeLink.o
$(NATIVE_KERNEL_IMAGE_TEST) $(RAW_KERNEL_TEST): $(HOST_BOOT)/NativeKernelImage.o
$(ISO_TOOL): $(HOST_DVD)
$(DEBUG_DISTRO_TOOL): $(HOST_BOOT)/NativeKernelImage.o
$(ISO_TOOL) $(FAT_TOOL) $(EXPAND_ARCHIVE) $(SUPPLEMENTAL_TOOL) $(DOC_LINK_TOOL): $(HOST_COMPRESS)

-include $(BOOT_TOOL_OBJECTS:.o=.d)
