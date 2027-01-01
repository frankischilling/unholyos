# The test driver spends most of its time waiting for QEMU.
BOOT_TEST_CXXFLAGS ?= $(HOSTCXXFLAGS:-O2=-O0)
BOOT_TEST_DRIVERS := $(BUILD)/Linux/TestBoot.o $(BUILD)/Linux/TestDistroBoot.o \
                     $(BUILD)/Linux/TestBootChecks.o $(BUILD)/Linux/TestProbeCatalog.o
BOOT_TEST_OBJECTS := $(BOOT_TEST_DRIVERS) $(BUILD)/Linux/TestBootFont.o \
                     $(HOST_COMPRESS) $(HOST_DVD)

$(BOOT_TEST): $(BOOT_TEST_OBJECTS)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $^

$(BOOT_TEST_DRIVERS): $(BUILD)/Linux/%.o: Linux/%.cpp Linux/MakeTestBoot.mk
	mkdir -p $(@D)
	$(HOSTCXX) $(BOOT_TEST_CXXFLAGS) -MMD -MP -c -o $@ $<

$(BUILD)/Linux/TestBootFont.o: Kernel/FontStd.UCPP Linux/MakeTestBoot.mk
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -MMD -MP -x c++ -c -o $@ $<

-include $(filter-out $(HOST_COMPRESS:.o=.d),$(BOOT_TEST_OBJECTS:.o=.d))

# Bling starts a new random frame if its first 20 rows exceed 100 ms.
# ProfilerProbe needs an idle interrupt during its 60 ms sleep. Run these
# after the other guests, in this order if they ever share a shard.
ifeq ($(CI_SHARD),1)
# PredatorPrey keeps four CPUs busy finishing the queued plots after exit.
# Protect the 30-second mount, dictionary and keyboard boot windows.
test-mount-whole test-mount-partition test-dictionary-install test-keyboard-shortcuts: | $(filter test-predator-prey-4,$(MAKECMDGOALS))
test-bling: | $(filter-out test-bling test-bling-include test-cpu-rep,$(MAKECMDGOALS))
test-bling-include: | $(filter-out test-bling-include test-cpu-rep,$(MAKECMDGOALS))
test-cpu-rep: | $(filter-out test-cpu-rep,$(MAKECMDGOALS))
endif
