# Compile once per host source so ccache can serve fresh CI workspaces.
# The guest links a separate freestanding copy of Kernel/Compress.UCPP.
HOST_BOOT := $(BUILD)/Linux/Bootstrap
EXPAND_ARCHIVE := $(HOST_BOOT)/ExpandArchive
SUPPLEMENTAL_TOOL := $(HOST_BOOT)/SupplementalMedia
HOST_COMPRESS := $(HOST_BOOT)/Compress.o
BOOT_TOOLS := $(TEST_PLAN) $(BIN_TOOL) $(ISO_TOOL) $(FAT_TOOL) $(EXPAND_ARCHIVE) $(SUPPLEMENTAL_TOOL)
BOOT_TOOL_OBJECTS := $(addsuffix .o,$(BOOT_TOOLS)) $(HOST_BOOT)/DskISORedSea.o $(HOST_COMPRESS)

$(TEST_PLAN).o: Linux/TestPlan.cpp
$(HOST_BOOT)/DskISORedSea.o: Adam/Opt/Boot/DskISORedSea.UCPP
$(HOST_COMPRESS): Kernel/Compress.UCPP
$(addsuffix .o,$(filter $(HOST_BOOT)/%,$(BOOT_TOOLS))): $(HOST_BOOT)/%.o: Linux/Bootstrap/%.cpp

$(BOOT_TOOL_OBJECTS):
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -MMD -MP -x c++ -c -o $@ $<
$(BOOT_TOOL_OBJECTS): Linux/MakeBootstrap.mk

$(BOOT_TOOLS): %: %.o
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $^

$(ISO_TOOL): $(HOST_BOOT)/DskISORedSea.o
$(ISO_TOOL) $(FAT_TOOL) $(EXPAND_ARCHIVE) $(SUPPLEMENTAL_TOOL): $(HOST_COMPRESS)

-include $(BOOT_TOOL_OBJECTS:.o=.d)
