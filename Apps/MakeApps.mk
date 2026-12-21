PSALMODY_DVD_FILES := $(wildcard Apps/Psalmody/*.HC.Z Apps/Psalmody/Examples/*.HC.Z)
PSALMODY_SOURCES := $(wildcard Apps/Psalmody/*.HC Apps/Psalmody/Examples/*.HC) Apps/Psalmody/Help.DD
COMPRESSED_APP_SOURCES := $(wildcard Apps/Budget/*.HC) Apps/Budget/Accts.DD \
  $(filter-out $(patsubst %.Z,%,$(PSALMODY_DVD_FILES)),$(PSALMODY_SOURCES))

DISTRO_MEDIA += Apps/MakeApps.mk $(COMPRESSED_APP_SOURCES) $(PSALMODY_DVD_FILES)
DISTRO_ARGS += $(foreach asset,$(COMPRESSED_APP_SOURCES),--compress-at $(asset).Z $(asset)) \
  $(foreach asset,$(PSALMODY_DVD_FILES),--file-at $(asset) $(asset))

NEOFETCH_FILES := Apps/NeoFetch/NeoFetch.HC Doc/NeoFetch.DD
DISTRO_MEDIA += $(NEOFETCH_FILES)
DISTRO_ARGS += $(foreach asset,$(NEOFETCH_FILES),--file-at $(asset) $(asset))

ELIJAH_FILES := $(addprefix Apps/Elijah/,Run.HC Chat.HC holyllama.HC ELIJAH.HC MATH.HC BPE.HC \
  MODEL.HC HOLYQUANT.HC REFKV.HC SAMPLE.HC SIMD.HC BANNER.HC BANNER.BIN \
  elijah_bpe.bin elijah_sft_2048.bin LICENSE) Doc/Elijah.DD
DISTRO_MEDIA += $(ELIJAH_FILES)
DISTRO_ARGS += $(foreach asset,$(ELIJAH_FILES),--file-at $(asset) $(asset))
