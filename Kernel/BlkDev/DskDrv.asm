%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL DrvFATBlkAllocHC,DrvFATBlkCleanHC,DrvFATBlkSetHC
EXTERN DrvFATBlkAllocCpp,DrvFATBlkCleanCpp,DrvFATBlkSetCpp
EXTERN BlkReadHC,BlkWriteHC,DrvChkHC,RaiseHolyC

SECTION .text
BITS 64

; A private CDrv uses the public block calls. Keep the HolyC caller on
; the stack while a transfer yields or throws. Mounted drives finish in C++.
%macro FAT_RESULT 1
	TEST	RAX,RAX
	JZ	HC_RETURN_%1
	CMP	RAX,1
	JE	%%transfer
	MOV	RDI,RAX
	CALL	RaiseHolyC
	UD2
%%transfer:
%endmacro
%macro FAT_TRANSFER 2
	MOV	RCX,[RBP+16]
	MOV	RAX,[RCX+CDrv_CUR_FAT_BLK_NUM]
	ADD	RAX,[RCX+%2]
	PUSH	BYTE 1
	PUSH	RAX
	PUSH	QWORD [RCX+CDrv_CUR_FAT_BLK]
	PUSH	RCX
	CALL	%1
%endmacro
DrvFATBlkAllocHC:
	HC_FRAME_SETUP 1
	PUSH	BYTE 1
	PUSH	RDI
	CALL	DrvChkHC
	MOV	RDI,RAX
	CALL	DrvFATBlkAllocCpp
	FAT_RESULT 1
	FAT_TRANSFER BlkReadHC,CDrv_FAT1
	JMP	HC_RETURN_1

DrvFATBlkCleanHC:
	HC_FRAME_SETUP 2
	CALL	DrvFATBlkCleanCpp
	FAT_RESULT 2
	MOV	RCX,[RBP+16]
	MOV	RAX,[RCX+CDrv_FAT1]
	CMP	RAX,[RCX+CDrv_FAT2]
	JE	.single
	CMP	QWORD [RBP+24],1
	JE	.second
	FAT_TRANSFER BlkWriteHC,CDrv_FAT1
	CMP	QWORD [RBP+24],0
	JE	HC_RETURN_2
.second:
	FAT_TRANSFER BlkWriteHC,CDrv_FAT2
	JMP	.clean
.single:
	FAT_TRANSFER BlkWriteHC,CDrv_FAT1
.clean:
	MOV	RCX,[RBP+16]
	LOCK BTR QWORD [RCX+CDrv_FAT_BLK_DIRTY],0
	JMP	HC_RETURN_2

DrvFATBlkSetHC:
	HC_FRAME_SETUP 3
	CALL	DrvFATBlkSetCpp
	FAT_RESULT 3
	; The requested sector in RDX becomes visible after Clean, before Read.
	PUSH	RDX
	PUSH	QWORD [RBP+32]
	PUSH	QWORD [RBP+16]
	CALL	DrvFATBlkCleanHC
	MOV	RCX,[RBP+16]
	POP	QWORD [RCX+CDrv_CUR_FAT_BLK_NUM]
	MOV	RAX,[RBP+32]
	TEST	RAX,RAX
	JZ	.first
	CMP	RAX,3
	JE	.first
	FAT_TRANSFER BlkReadHC,CDrv_FAT2
	JMP	HC_RETURN_3
.first:
	FAT_TRANSFER BlkReadHC,CDrv_FAT1
	JMP	HC_RETURN_3

SECTION .note.GNU-stack noalloc noexec nowrite progbits
