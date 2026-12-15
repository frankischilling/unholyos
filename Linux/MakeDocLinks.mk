# These files are opened by DolDoc. Keep them outside the guest startup paths.
DocLinkOriginals = $(wildcard $(1)*.HC $(1)*.HH $(1)*.PRJ $(1)*.DD) \
	$(foreach dir,$(wildcard $(1)*/),$(call DocLinkOriginals,$(dir)))
DOC_LINK_ROOT := Linux/Fixtures/DocLinkSources/
DOC_LINK_ORIGINALS := $(sort $(call DocLinkOriginals,$(DOC_LINK_ROOT)))
DOC_LINK_TOS_502 := Linux/Fixtures/DocLinkHistory/TOSMisc.HC
DOC_LINK_TOOL := $(BUILD)/Linux/DocLinkIndex
DOC_LINK_ANCHORS := Linux/DocLinkAnchors.tsv
DOC_LINK_INPUTS := $(BUILD)/Doc/Source/inputs.list
DOC_LINK_INDEXES := $(addprefix $(BUILD)/Doc/Source/,Symbols.TXT Topics.DD)
DOC_LINK_FILES := $(DOC_LINK_ORIGINALS) $(DOC_LINK_TOS_502) $(DOC_LINK_INDEXES) Linux/MakeDocLinks.mk
DOC_LINK_ARGS := $(foreach file,$(DOC_LINK_ORIGINALS),--compress-at Doc/Source/$(patsubst $(DOC_LINK_ROOT)%,%,$(file)).Z $(file)) \
	--compress-at Doc/Source/TempleOS-5.02/TOSMisc.HC.Z $(DOC_LINK_TOS_502) \
	$(foreach file,$(DOC_LINK_INDEXES),--compress-at Doc/Source/$(notdir $(file)).Z $(file))

$(DOC_LINK_TOOL): Linux/Bootstrap/DocLinkIndex.cpp
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

.PHONY: doc-link-inputs
$(DOC_LINK_INPUTS): doc-link-inputs
	mkdir -p $(@D)
	@printf '%s\n' $(DOC_LINK_ORIGINALS) > $@.tmp
	@if cmp -s $@.tmp $@; then rm $@.tmp; else mv $@.tmp $@; fi

$(DOC_LINK_INDEXES) &: $(DOC_LINK_TOOL) $(DOC_LINK_INPUTS) $(DOC_LINK_ORIGINALS) $(DOC_LINK_ANCHORS) $(NATIVE_MAP_SOURCES)
	mkdir -p $(@D)
	$(DOC_LINK_TOOL) $(DOC_LINK_ROOT) $(DOC_LINK_ANCHORS) $(DOC_LINK_INDEXES)
