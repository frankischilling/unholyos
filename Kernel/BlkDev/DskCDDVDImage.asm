BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL DVDImageReadHC,DVDImageWriteHC,DVDImageWriteTaskHC
GLOBAL DVDImagePacketTaskHC
EXTERN DVDImagePacketTaskCpp
EXTERN DVDImageReadCpp,DVDImageWriteCpp,DVDImageWriteTaskCpp
EXTERN RaiseHolyC

DVDImageReadHC:
	HC_FRAME_SETUP 2
	CALL	DVDImageReadCpp
	TEST	RAX,RAX
	JZ	.done
	MOV	RDI,RAX
	CALL	RaiseHolyC
	UD2
.done:
	HC_FRAME_LEAVE
	RET	16

DVDImageWriteHC:
	HC_FRAME_SETUP 3
	CALL	DVDImageWriteCpp
	TEST	RAX,RAX
	JZ	.done
	MOV	RDI,RAX
	CALL	RaiseHolyC
	UD2
.done:
	HC_FRAME_LEAVE
	RET	24

HOLYC_CPP DVDImageWriteTaskHC,DVDImageWriteTaskCpp,1
HOLYC_CPP DVDImagePacketTaskHC,DVDImagePacketTaskCpp,1
SPRITE_DRAW_IMPORT DVDImageYield,YieldHC,0
SPRITE_DRAW_IMPORT Let2DrvCpp,Let2DrvHC,2
SPRITE_DRAW_IMPORT FCloseCpp,FCloseHC,1
SPRITE_DRAW_IMPORT FBlkReadCpp,FBlkReadHC,4
SPRITE_DRAW_IMPORT FBlkWriteCpp,FBlkWriteHC,4
SPRITE_DRAW_IMPORT FileAttrCpp,FileAttrHC,2
SPRITE_DRAW_IMPORT BlkDevInitCpp,BlkDevInitHC,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
