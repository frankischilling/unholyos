BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL DVDImageReadHC,DVDImageWriteHC,DVDImageWriteTaskHC
GLOBAL DVDImagePacketTaskHC
EXTERN DVDImagePacketTaskCpp
EXTERN DVDImageReadCpp,DVDImageWriteCpp,DVDImageWriteTaskCpp

HOLYC_COMMAND DVDImageReadHC,DVDImageReadCpp,2,0,HC_CALL_USER
HOLYC_COMMAND DVDImageWriteHC,DVDImageWriteCpp,3,0,HC_CALL_USER
HOLYC_COMMAND DVDImageWriteTaskHC,DVDImageWriteTaskCpp,1,0,HC_CALL_USER
HOLYC_CPP DVDImagePacketTaskHC,DVDImagePacketTaskCpp,1
SPRITE_DRAW_IMPORT DVDImageYield,YieldHC,0
SPRITE_DRAW_IMPORT Let2DrvCpp,Let2DrvHC,2
SPRITE_DRAW_IMPORT FCloseCpp,FCloseHC,1
SPRITE_DRAW_IMPORT FBlkReadCpp,FBlkReadHC,4
SPRITE_DRAW_IMPORT FBlkWriteCpp,FBlkWriteHC,4
SPRITE_DRAW_IMPORT FileAttrCpp,FileAttrHC,2
SPRITE_DRAW_IMPORT BlkDevInitCpp,BlkDevInitHC,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
