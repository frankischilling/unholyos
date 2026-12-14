# The test driver spends most of its time waiting for QEMU.
BOOT_TEST_CXXFLAGS ?= $(HOSTCXXFLAGS:-O2=-O0)
BOOT_TEST_OBJECTS := $(BUILD)/Linux/TestBoot.o $(BUILD)/Linux/TestBootFont.o \
                     $(BUILD)/Linux/TestBootCompress.o

$(BOOT_TEST): $(BOOT_TEST_OBJECTS)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $^

$(BUILD)/Linux/TestBoot.o: Linux/TestBoot.cpp Linux/MakeTestBoot.mk
	mkdir -p $(@D)
	$(HOSTCXX) $(BOOT_TEST_CXXFLAGS) -MMD -MP -c -o $@ $<

$(BUILD)/Linux/TestBootFont.o: Kernel/FontStd.UCPP Linux/MakeTestBoot.mk
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -MMD -MP -x c++ -c -o $@ $<

$(BUILD)/Linux/TestBootCompress.o: Kernel/Compress.UCPP Linux/MakeTestBoot.mk
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -MMD -MP -x c++ -c -o $@ $<

-include $(BOOT_TEST_OBJECTS:.o=.d)
