ADAM_BLKDEV_ASM := Adam/ABlkDev/ADskA.asm Adam/ABlkDev/ADskB.asm Adam/ABlkDev/DskChk.asm
ADAM_BLKDEV_SRC := $(addprefix Adam/ABlkDev/,ADskA.UCPP ADskB.UCPP Mount.UCPP DskChk.UCPP DskPrt.UCPP)
COMPILER_BLKDEV_SRC := Adam/ABlkDev/FileMgr.UCPP
COMPILER_BLKDEV_ASM := Adam/ABlkDev/FileMgr.asm
