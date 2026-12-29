%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL DrvFATBlkAllocHC,DrvFATBlkCleanHC,DrvFATBlkSetHC
EXTERN DrvFATBlkAllocCpp,DrvFATBlkCleanCpp,DrvFATBlkSetCpp
EXTERN BlkWriteHC,RaiseHolyC

SECTION .text
BITS 64

; A drive error raised here belongs to the caller in DskDrv.HC.
; A nested block error already has this frame below BlkRead or BlkWrite.
%macro FAT_RESULT 1
	TEST	RAX,RAX
	JZ	HC_RETURN_%1
	MOV	RDI,RAX
	CALL	RaiseHolyC
	UD2
%endmacro

DrvFATBlkAllocHC:
	HC_FRAME_SETUP 1
	MOV	RSI,RBP
	LEA	RDX,[REL .execute]
	CALL	DrvFATBlkAllocCpp
	FAT_RESULT 1
	HC_COMMAND_EXECUTE

DrvFATBlkCleanHC:
	HC_FRAME_SETUP 2
	MOV	RDX,RBP
	LEA	RCX,[REL .write]
	CALL	DrvFATBlkCleanCpp
	FAT_RESULT 2
.write:
	; BlkWrite returns its HolyC result in RAX. RDX also tells this
	; caller whether an idle ATA error left the selected copy stale.
	PUSH	RBP
	MOV	RBP,RSI
	PUSH	BYTE 1
	PUSH	QWORD [R8+8]
	PUSH	QWORD [R8]
	PUSH	RDI
	CALL	BlkWriteHC
	ADD	RAX,RDX
	POP	RBP
	RET

DrvFATBlkSetHC:
	HC_FRAME_SETUP 3
	MOV	RCX,RBP
	LEA	R8,[REL .execute]
	CALL	DrvFATBlkSetCpp
	FAT_RESULT 3
	HC_COMMAND_EXECUTE

SECTION .note.GNU-stack noalloc noexec nowrite progbits
