# One fresh VM per entry. Use -j1 for timing and -k for a coverage sweep.
CATALOG_DIR ?= $(BUILD)/catalog
CATALOG_SOURCES ?= $(wildcard Demo/Games/*.HC Demo/Graphics/*.HC) \
  Demo/Games/Stadium/Stadium.HC \
  $(addsuffix /Run.HC,$(addprefix Apps/,Titanium KeepAway X-Caliber ToTheFront Span Strut GrModels))
CATALOG_CASES := $(basename $(CATALOG_SOURCES))

.PHONY: catalog catalog-reference
catalog: $(addprefix catalog/,$(CATALOG_CASES))
catalog-reference: $(addprefix catalog-reference/,$(CATALOG_CASES))

.PHONY: $(addprefix catalog/,$(CATALOG_CASES)) $(addprefix catalog-reference/,$(CATALOG_CASES))
$(addprefix catalog/,$(CATALOG_CASES)): catalog/%: $(ISO) $(BOOT_TEST)
	$(BOOT_TEST) --catalog "$(QEMU)" "$<" "$(CATALOG_DIR)/unholy/$*" "$*.HC"

$(addprefix catalog-reference/,$(CATALOG_CASES)): catalog-reference/%: $(BOOT_TEST)
	$(BOOT_TEST) --catalog-reference "$(QEMU)" "$(TEMPLEOS_REFERENCE_ISO)" "$(CATALOG_DIR)/stock/$*" "$*.HC"

$(BUILD)/Linux/CatalogReport: Linux/CatalogReport.cpp
	mkdir -p $(@D)
	$(HOSTCXX) -std=c++20 -O2 -Wall -Wextra -Werror -o $@ $<

.PHONY: catalog-report
catalog-report: $(BUILD)/Linux/CatalogReport
	$< "$(CATALOG_DIR)" $(CATALOG_SOURCES)

$(BUILD)/Linux/TestColorPlanes: Linux/TestColorPlanes.cpp $(BUILD)/Adam/Gr/GrAsm.asm.o
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -no-pie -o $@ $^

.PHONY: test-color-planes
test-color-planes: $(BUILD)/Linux/TestColorPlanes
	$<
