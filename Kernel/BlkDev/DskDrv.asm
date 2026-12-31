%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL DrvMakeFreeSlotHC,DrvNextFreeLetHC
EXTERN DrvMakeFreeSlotCpp,DrvNextFreeLetCpp
GLOBAL Drv2LetHC,Let2LetHC,Let2BlkDevTypeHC,DrvMapHC,DrvTextAttrGetHC
GLOBAL DskCacheInvalidateHC,DskChgHC,DrvHC,DrvModelNumHC,DrvSerialNumHC,DrvRepHC
EXTERN DrvChkHC,Let2LetCpp,Let2BlkDevTypeCpp,DrvMapCpp,DrvTextAttrGetCpp
EXTERN DskCacheInvalidateGuestCpp,DskChgGuestCpp,DrvGuestCpp
EXTERN DrvModelNumGuestCpp,DrvSerialNumGuestCpp,DrvRepGuestCpp
GLOBAL DrvFATBlkAllocHC,DrvFATBlkCleanHC,DrvFATBlkSetHC
EXTERN DrvFATBlkAllocCpp,DrvFATBlkCleanCpp,DrvFATBlkSetCpp
EXTERN BlkWriteHC,ThrowHC,SysTryHC,SysUntryHC

SECTION .text
BITS 64

; Let2Let resolves a zero argument through Drv2Let. Keep that call on
; the guest stack if the current drive has gone away.
%macro DRV_CURRENT 0
	CMP	BYTE [RSP+8],0
	JNE	%%ready
	MOV	RAX,[FS:CTask_CUR_DV]
	TEST	RAX,RAX
	JZ	%%check
	CMP	DWORD [RAX+CDrv_DV_SIGNATURE],DRV_SIGNATURE_VAL
	JE	%%ready
%%check:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	BYTE 0
	CALL	Let2LetHC
	LEAVE
%%ready:
%endmacro

; Raise each error after releasing the locks and returning to the HolyC frame.
DrvMakeFreeSlotHC:
	DRV_CURRENT
	HC_FRAME_SETUP 1
	CALL	DrvMakeFreeSlotCpp
	TEST	RAX,RAX
	JNZ	HC_RETURN_1
	PUSH	BYTE 0
	PUSH	DWORD 'Drv'
	CALL	ThrowHC
	UD2

DrvNextFreeLetHC:
	DRV_CURRENT
	HC_FRAME_SETUP 1
	CALL	DrvNextFreeLetCpp
	TEST	RAX,RAX
	JNZ	HC_RETURN_1
	PUSH	BYTE 0
	PUSH	DWORD 'Drv'
	CALL	ThrowHC
	UD2

; A drive error raised here belongs to the caller in DskDrv.HC.
; A nested block error already has this frame below BlkRead or BlkWrite.
%macro FAT_RESULT 1
	TEST	RAX,RAX
	JZ	HC_RETURN_%1
	PUSH	BYTE 0
	PUSH	RAX
	CALL	ThrowHC
	UD2
%endmacro

DrvFATBlkAllocHC:
	HC_FRAME_SETUP 1
	MOV	RSI,RBP
	LEA	RDX,[REL .execute]
	CALL	DrvFATBlkAllocCpp
	FAT_RESULT 1
	HC_COMMAND_EXECUTE HC_CALL_USER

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

Drv2LetHC:
	MOV	RAX,[RSP+8]
	TEST	RAX,RAX
	JNZ	.check
	MOV	RAX,[FS:CTask_CUR_DV]
	TEST	RAX,RAX
	JZ	.invalid
.check:
	CMP	DWORD [RAX+CDrv_DV_SIGNATURE],DRV_SIGNATURE_VAL
	JNE	.invalid
	MOVZX	EAX,BYTE [RAX+CDrv_DRV_LET]
	RET	8
.invalid:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	BYTE 1
	PUSH	RAX
	CALL	DrvChkHC
	LEAVE
	JMP	.check

Let2LetHC:
	CMP	BYTE [RSP+8],0
	JNE	.letter
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	QWORD [FS:CTask_CUR_DV]
	CALL	Drv2LetHC
	LEAVE
	CMP	AL,'a'
	JB	.done
	CMP	AL,'z'
	JA	.done
	SUB	AL,'a'-'A'
.done:
	RET	8
.letter:
	HC_FRAME_SETUP 1
	CALL	Let2LetCpp
	JMP	HC_RETURN_1

HOLYC_CPP Let2BlkDevTypeHC,Let2BlkDevTypeCpp,1,0,DRV_CURRENT
HOLYC_COMMAND DskCacheInvalidateHC,DskCacheInvalidateGuestCpp,1,0,HC_CALL_DISK
HOLYC_COMMAND DskChgHC,DskChgGuestCpp,1
HOLYC_CPP DrvMapHC,DrvMapCpp,2,0,DRV_CURRENT
HOLYC_COMMAND DrvHC,DrvGuestCpp,1,0,HC_CALL_USER
HOLYC_COMMAND DrvSerialNumHC,DrvSerialNumGuestCpp,1
HOLYC_COMMAND DrvModelNumHC,DrvModelNumGuestCpp,1
HOLYC_CPP DrvTextAttrGetHC,DrvTextAttrGetCpp,1,0,DRV_CURRENT
HOLYC_COMMAND DrvRepHC,DrvRepGuestCpp,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
