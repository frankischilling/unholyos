# Keep the existing object order and the kernel/compiler module split.
ADAM_BLKDEV_SRC := $(addprefix Adam/ABlkDev/,ADskA.cpp ADskB.cpp Mount.cpp DskChk.cpp DskPrt.cpp)
COMPILER_BLKDEV_SRC := Adam/ABlkDev/FileMgr.cpp
COMPILER_BLKDEV_ASM := Adam/ABlkDev/FileMgr.asm
