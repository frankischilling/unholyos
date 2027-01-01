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
BOOT_TOOLS += $(DEBUG_DISTRO_TOOL) $(REFERENCE_CODE_TOOL)
HOST_DVD := $(addprefix $(HOST_BOOT)/,DskISORedSea.o DskISORedSeaImage.o)
BOOT_TOOL_OBJECTS := $(addsuffix .o,$(BOOT_TOOLS)) $(HOST_DVD) $(HOST_COMPRESS)
BOOT_TOOL_OBJECTS += $(HOST_BOOT)/NativeKernelImage.o

$(TEST_PLAN).o: Linux/TestPlan.cpp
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

$(ISO_TOOL): $(HOST_DVD)
$(DEBUG_DISTRO_TOOL): $(HOST_BOOT)/NativeKernelImage.o
$(ISO_TOOL) $(FAT_TOOL) $(EXPAND_ARCHIVE) $(SUPPLEMENTAL_TOOL) $(DOC_LINK_TOOL): $(HOST_COMPRESS)

-include $(BOOT_TOOL_OBJECTS:.o=.d)
