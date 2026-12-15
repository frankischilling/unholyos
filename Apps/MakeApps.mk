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
