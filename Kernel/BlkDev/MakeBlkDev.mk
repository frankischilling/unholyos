KERNEL_BLKDEV_SRC := $(addprefix Kernel/BlkDev/, \
	DskATA.UCPP DskAHCI.UCPP DskATAId.UCPP DskAddDev.UCPP DskCDDVD.UCPP DskDrv.UCPP DskBlkDev.UCPP \
	FileSysRedSea.UCPP FileSysFAT.UCPP FileSysISO.UCPP DskFile.UCPP DskCFile.UCPP DskCopy.UCPP \
	DskStrA.UCPP DskStrB.UCPP DskDirA.UCPP DskDirB.UCPP DskDirContext.UCPP DskFind.UCPP \
	DskBlk.UCPP DskClus.UCPP DskCache.UCPP DskFmt.UCPP)
