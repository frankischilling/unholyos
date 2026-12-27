HOME_HOOKS := HomeLocalize HomeWrappers HomeKeyPlugIns HomeSys
HOME_ORIGINALS := $(addprefix Linux/Fixtures/DocLinkSources/,$(addsuffix .HC,MakeHome $(HOME_HOOKS)))
HOME_HOOK_PROBES := $(foreach hook,$(HOME_HOOKS),Linux/Fixtures/$(hook)Probe.HC)
MAKE_HOME_OVERRIDE_PROBE := Linux/Fixtures/MakeHomeOverrideProbe.HC

$(HOME_SYS_TEST_ISO): private HOME_EXTRA_ARGS := $(foreach hook,$(HOME_HOOKS),--file-at Home/$(hook).HC Linux/Fixtures/$(hook)Probe.HC)
$(MAKE_HOME_OVERRIDE_TEST_ISO): $(MAKE_HOME_OVERRIDE_PROBE)
$(MAKE_HOME_OVERRIDE_TEST_ISO): private HOME_EXTRA_ARGS := --file-at Home/MakeHome.HC $(MAKE_HOME_OVERRIDE_PROBE)

$(HOME_SYS_TEST_ISO) $(HOME_SYS_ROOT_TEST_ISO) $(MAKE_HOME_OVERRIDE_TEST_ISO): $(LOADER) $(TEST_KERNEL) $(ISO_TOOL) $(STARTUP_DOC) $(HOME_HOOK_PROBES) $(HOME_ORIGINALS) $(COMPILER_RESOURCE) $(COMPILER_MODULE) Linux/MakeHomeStartup.mk
	$(ISO_TOOL) $(LOADER) $(TEST_KERNEL) $@ $(COMPILER_ISO_ARGS) --compress-at $(STARTUP_DOC).Z $(STARTUP_DOC) --dir Adam/Opt --dir Home \
		$(foreach src,$(HOME_ORIGINALS),--compress-at Doc/Source/$(notdir $(src)).Z $(src)) \
		$(foreach hook,$(HOME_HOOKS),--compress-at $(hook).HC.Z Linux/Fixtures/$(hook)Probe.HC) $(HOME_EXTRA_ARGS)

.PHONY: test-home-startup
test-home-startup: $(HOME_SYS_TEST_ISO) $(HOME_SYS_ROOT_TEST_ISO) $(MAKE_HOME_OVERRIDE_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --home-startup "$(QEMU)" $(HOME_SYS_TEST_ISO)
	$(BOOT_TEST) --home-startup-root "$(QEMU)" $(HOME_SYS_ROOT_TEST_ISO)
	$(BOOT_TEST) --home-startup-override "$(QEMU)" $(MAKE_HOME_OVERRIDE_TEST_ISO)

test: test-home-startup
