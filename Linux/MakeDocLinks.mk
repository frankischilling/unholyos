# Preserve the archived path even when a program also needs the source in place.
DocLinkOriginals = $(wildcard $(1)*.HC $(1)*.HH $(1)*.PRJ $(1)*.DD) \
	$(foreach dir,$(wildcard $(1)*/),$(call DocLinkOriginals,$(dir)))
DOC_LINK_ROOT := Linux/Fixtures/DocLinkSources/
DOC_LINK_ORIGINALS := $(sort $(call DocLinkOriginals,$(DOC_LINK_ROOT)))
HOLYC_HEADERS := Kernel/KernelA.HH Compiler/CompilerA.HH Kernel/KernelB.HH \
                 Kernel/KernelC.HH Compiler/CompilerB.HH Kernel/KExts.HC Compiler/CExts.HC
DOC_LINK_ARCHIVED := $(patsubst $(DOC_LINK_ROOT)%,%,$(DOC_LINK_ORIGINALS))
HOLYC_PROJECTS := $(filter-out $(HOLYC_HEADERS),$(filter Kernel/% Compiler/%,$(DOC_LINK_ARCHIVED)))
HOLYC_PROJECT_LIST := $(BUILD)/Doc/Source/projects.list
DOC_LINK_ADAM_SOURCES := $(filter %.HC %.HH,$(call DocLinkOriginals,Adam/))
DOC_LINK_ADAM := $(filter-out $(DOC_LINK_ARCHIVED),$(DOC_LINK_ADAM_SOURCES))
# Preserve the sources already loaded by MakeAdam, including binary DolDoc data.
ADAM_PROJECTS := $(filter-out $(DOC_LINK_ADAM_SOURCES),$(filter Adam/%.HC Adam/%.HH,$(DOC_LINK_ARCHIVED)))
ADAM_PROJECT_LIST := $(BUILD)/Doc/Source/adam.list
NATIVE_HOME := MakeHome.HC HomeSys.HC HomeLocalize.HC HomeWrappers.HC HomeKeyPlugIns.HC
DOC_LINK_INSTALLED := $(NATIVE_HOME) Misc/OSInstall.HC Once.HC $(HOLYC_HEADERS) $(filter $(DOC_LINK_ARCHIVED),$(DOC_LINK_ADAM_SOURCES))
DOC_LINK_TOS_502 := Linux/Fixtures/DocLinkHistory/TOSMisc.HC
DOC_LINK_ANCHORS := Linux/DocLinkAnchors.tsv
DOC_LINK_INPUTS := $(BUILD)/Doc/Source/inputs.list
DOC_LINK_INDEXES := $(addprefix $(BUILD)/Doc/Source/,Symbols.TXT Topics.DD HelpFiles.TXT)
DOC_LINK_SYMBOLS := $(firstword $(DOC_LINK_INDEXES))
$(KERNEL_MAP) $(TEST_KERNEL_MAP) $(HDD_KERNEL_MAP) $(COMPILER_MAP): $(DOC_LINK_SYMBOLS)
DOC_LINK_LIST := $(BUILD)/Doc/Source/compress.list
DOC_LINK_FILES := $(DOC_LINK_ORIGINALS) $(DOC_LINK_TOS_502) $(DOC_LINK_INDEXES) $(DOC_LINK_LIST) Linux/MakeDocLinks.mk
DOC_LINK_ARGS := --compress-list $(DOC_LINK_LIST)

# Keep explicit archive links intact. Project includes use the original tree.
$(HOLYC_PROJECT_LIST): $(DOC_LINK_INPUTS) Linux/MakeDocLinks.mk
	@printf '%s\t%s\n' $(foreach file,$(HOLYC_PROJECTS),$(file).Z $(DOC_LINK_ROOT)$(file)) > $@

$(ADAM_PROJECT_LIST): $(DOC_LINK_INPUTS) $(DOC_LINK_ADAM_SOURCES) Adam/MakeAdam.mk Linux/MakeDocLinks.mk
	@printf '%s\t%s\n' $(foreach file,$(ADAM_PROJECTS),$(file).Z $(DOC_LINK_ROOT)$(file)) > $@

# Keep the full distribution command below Linux's per-argument limit.
$(DOC_LINK_LIST): $(DOC_LINK_INPUTS) Linux/MakeDocLinks.mk
	@printf '%s\t%s\n' $(foreach file,$(DOC_LINK_ORIGINALS),Doc/Source/$(patsubst $(DOC_LINK_ROOT)%,%,$(file)).Z $(file)) \
		Doc/Source/TempleOS-5.02/TOSMisc.HC.Z $(DOC_LINK_TOS_502) \
		$(foreach file,$(DOC_LINK_INDEXES),Doc/Source/$(notdir $(file)).Z $(file)) > $@

.PHONY: doc-link-inputs
$(DOC_LINK_INPUTS): doc-link-inputs
	mkdir -p $(@D)
	@printf '%s\n' $(DOC_LINK_ORIGINALS) $(DOC_LINK_ADAM) $(filter %.UHPP %.UCPP %.asm %.inc,$(NATIVE_MAP_SOURCES)) > $@.tmp
	@printf '%s\n' $(DOC_LINK_PROGRAMS) >> $@.tmp
	@if cmp -s $@.tmp $@; then rm $@.tmp; else mv $@.tmp $@; fi

$(DOC_LINK_INDEXES) &: $(DOC_LINK_TOOL) $(DOC_LINK_INPUTS) $(DOC_LINK_ORIGINALS) $(DOC_LINK_ADAM_SOURCES) $(DOC_LINK_ANCHORS) $(NATIVE_MAP_SOURCES) Compiler/Compiler.bindings Linux/MakeDocLinks.mk
	mkdir -p $(@D)
	$(DOC_LINK_TOOL) $(DOC_LINK_ROOT) $(DOC_LINK_ANCHORS) $(DOC_LINK_INDEXES) $(DOC_LINK_INPUTS) $(DOC_LINK_INSTALLED) --projects $(HOLYC_PROJECTS) $(ADAM_PROJECTS)
