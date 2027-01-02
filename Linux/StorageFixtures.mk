TREE_ERROR_PROBES := $(addprefix Linux/Fixtures/,TreeErrorProbe.HC DirectoryCallers.HC DirTreeFrames.HC DirCommandFrames.HC FileMgrChain.HC DiskCallers.HC)
STORAGE_ISO_PROBES := $(addprefix Linux/Fixtures/,ISOCommands.HC ISOLayout.HC)
STORAGE_TOOL_PROBES := $(addprefix Linux/Fixtures/, \
	DriveServicesProbe.HC PathNamesProbe.HC DirectoryServicesProbe.HC \
	DirectoryListing.HC DirectoryCleanup.HC PathFrames.HC PathLookup.HC \
	$(notdir $(STORAGE_ISO_PROBES)) \
	FileUtilitiesProbe.HC FileReportsProbe.HC ArchiveStreamProbe.HC LinkUserStart.HC LinkChkProbe.HC \
	LinkHeapProbe.HC EdLiteProbe.HC ToDolDocProbe.HC ODEProbe.HC FindProbe.HC \
	DocUtilsProbe.HC StrUtilsProbe.HC UtilityFiles.HC TouchProbe.HC ScaleIndentAllocationProbe.HC \
	DocToTXTProbe.HC DocConversionAOTProbe.HC DocEntryLinkProbe.HC DocEntryLockProbe.HC \
	LinkNameFrames.HC) $(TREE_ERROR_PROBES)
STORAGE_FILE_PROBES := $(filter-out $(STORAGE_ISO_PROBES),$(STORAGE_TOOL_PROBES))
STORAGE_IO_PROBES := $(addprefix Linux/Fixtures/, \
	DirectoryPathErrorProbe.HC DocLoadStateProbe.HC FileErrorStateProbe.HC \
	ResidentFallback.HC ResidentFrames.HC RamDiskLifetime.HC RamDiskReset.HC RamDiskResetNative.HC Fat32RAM.HC \
	StreamOpenErrors.HC StreamOpenNative.HC StreamBuffer.HC StreamCalls.HC StreamRecovery.HC OpenCalls.HC \
	FatDriveCalls.HC InitCalls.HC DriveDelete.HC DriveCommands.HC DirectoryLookup.HC \
	LookupFrames.HC WriteFrames.HC PrivateImages.HC \
	WholeFileFull.HC WholeCalls.HC CopyCalls.HC DeleteCalls.HC RawSectorState.HC FatPrivate.HC \
	RAMWriteRetry.HC ACScanErrors.HC DictionaryErrors.HC PCIReportErrors.HC KCfgSizes.HC KCfgCasts.HC)

STORAGE_SERVICES_TEST_ISO := $(BUILD)/storage-services-test.iso
STORAGE_IO_TEST_ISO := $(BUILD)/storage-io-test.iso
STORAGE_TOOLS_TEST_ISO := $(BUILD)/storage-tools-test.iso
STORAGE_ISO_TEST_ISO := $(BUILD)/storage-iso-test.iso
STORAGE_FILES_TEST_ISO := $(BUILD)/storage-files-test.iso
TREE_ERRORS_TEST_ISO := $(BUILD)/tree-errors-test.iso

DISK_CACHE_PROBES := $(addprefix Linux/Fixtures/, \
	DiskSymbolsProbe.HC DiskCacheProbe.HC DiskCacheWrap.HC DiskCacheWait.HC \
	CacheChangeProbe.HC DVDReadAheadProbe.HC RedSeaCacheProbe.HC DiskUnlockProbe.HC \
	DiskCacheKeys.HC CacheFrames.HC DVDWindow.HC DVDWindowErrors.HC DiskCacheRestore.HC)
DISK_CACHE_TEST_ISO := $(BUILD)/disk-cache-test.iso

FAT_SECTOR_CACHE_PROBE := $(addprefix Linux/Fixtures/, \
	FatSectorCacheProbe.HC FatPendingProbe.HC FatExtentProbe.HC \
	DirectoryScanLockProbe.HC FatSectorCacheNativeProbe.HC Fat32WholeExtentProbe.HC \
	StreamOpenProbe.HC FatCursorProbe.HC CopyProtectProbe.HC MakeDirProtectProbe.HC \
	Fat32FreeGuardProbe.HC)
FAT_SECTOR_CACHE_TEST_ISO := $(BUILD)/fat-sector-cache-test.iso

STORAGE_LIFECYCLE_PROBE := $(addprefix Linux/Fixtures/, \
	DirectoryWalk.HC DirectoryCycles.HC MakeDirectories.HC WholeReads.HC StorageLifecycleProbe.HC DirectoryLockProbe.HC WholeFileReadProbe.HC \
	WholeFileExtentProbe.HC FileFindOrderProbe.HC FileNameDiagnosticProbe.HC \
	DirectoryPathProbe.HC FileWritePathProbe.HC KernelHelpersProbe.HC \
	DrivePathExceptionProbe.HC StorageLifecycleNativeProbe.HC \
	ResidentFileNativeProbe.HC DirRestoreProbe.HC MappedFileProbe.HC DriveAliases.HC)
STORAGE_LIFECYCLE_TEST_ISO := $(BUILD)/storage-lifecycle-test.iso

FILE_BACKED_REDSEA_PROBES := $(addprefix Linux/Fixtures/, \
	FileBackedRedSeaProbe.HC FileBackedRedSeaWriteProbe.HC ImageMountErrors.HC \
	MountFrames.HC FormatProgress.HC FileBackedRedSeaNativeProbe.HC)
FILE_BACKED_REDSEA_TEST_ISO := $(BUILD)/file-backed-redsea-test.iso

NESTED_REDSEA_PROBES := $(addprefix Linux/Fixtures/, \
	NestedRedSeaProbe.HC ImageTransfers.HC ImageReadEdges.HC ImageReset.HC ImageErrors.HC \
	RedSeaFreeListProbe.HC RedSeaBitmapProbe.HC \
	RedSeaISOImageProbe.HC NestedRedSeaSetup.HC NestedRedSeaNativeProbe.HC \
	RedSeaBootProbe.HC)
NESTED_REDSEA_TEST_ISO := $(BUILD)/nested-redsea-test.iso

FAT32_IMAGE_PROBE := Linux/Fixtures/Fat32ImageProbe.HC
FAT32_IMAGE_TEST_ISO := $(BUILD)/fat32-image-test.iso

OPTICAL_IMAGE_PROBES := Linux/Fixtures/OpticalImageProbe.HC Linux/Fixtures/OpticalLetters.HC
OPTICAL_IMAGE_TEST_ISO := $(BUILD)/optical-image-test.iso
