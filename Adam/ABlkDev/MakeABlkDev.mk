ADAM_BLKDEV_ASM := Adam/ABlkDev/ADskA.asm
ADAM_BLKDEV_SRC := Adam/ABlkDev/ADskA.UCPP
COMPILER_BLKDEV_SRC := $(addprefix Adam/ABlkDev/,ADskB.UCPP Mount.UCPP DskPrt.UCPP DskChk.UCPP FileMgr.UCPP)
COMPILER_BLKDEV_ASM := $(addprefix Adam/ABlkDev/,ADskB.asm Mount.asm DskPrt.asm DskChk.asm FileMgr.asm)
