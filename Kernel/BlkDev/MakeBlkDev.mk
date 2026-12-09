KERNEL_BLKDEV_SRC := $(addprefix Kernel/BlkDev/, \
	DskATA.cpp DskATAId.cpp DskAddDev.cpp DskCDDVD.cpp DskDrv.cpp DskBlkDev.cpp \
	FileSysRedSea.cpp FileSysFAT.cpp FileSysISO.cpp DskFile.cpp DskCFile.cpp DskCopy.cpp \
	DskStrA.cpp DskStrB.cpp DskDirA.cpp DskDirB.cpp DskDirContext.cpp DskFind.cpp \
	DskBlk.cpp DskClus.cpp DskCache.cpp DskFmt.cpp)
