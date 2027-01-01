%include "Kernel/KernelA.inc"

GLOBAL ChkDskConfirmHC,RedSeaChkDskLstHC,RedSeaChkDskHC
GLOBAL FAT32ChkDskLstHC,FAT32ChkDskHC,DskChkHC
GLOBAL RedSeaDrvViewHC,FAT32DrvViewHC,DrvViewHC,DskViewHC
GLOBAL RedSeaUnusedDrvSpaceHC,FAT32UnusedDrvSpaceHC,DrvUnusedHC
EXTERN ChkDskConfirmCpp,RedSeaChkDskLstCpp,RedSeaChkDskCpp
EXTERN FAT32ChkDskLstCpp,FAT32ChkDskCpp,DskChkCpp
EXTERN RedSeaDrvViewCpp,FAT32DrvViewCpp,DrvViewCpp,DskViewCpp
EXTERN RedSeaUnusedDrvSpaceCpp,FAT32UnusedDrvSpaceCpp,DrvUnusedCpp

EXTERN DrvMapRead,SysTryHC,SysUntryHC,DrvUnlockHC,_MALLOC,_FREE

; Each try belongs to the public function. SysTry saves the drive
; in RDI for the catch and the caller's frame in RBP.
%macro DRV_MAP_TRY 1
GLOBAL %1.read
.read:
	HC_INVOKE_SAVE_REGS HC_CALL_USER
	PUSH	RDI
	MOV	RDI,[RDI]
	LEA	RAX,[REL .untry]
	PUSH	RAX
	LEA	RAX,[REL .catch]
	PUSH	RAX
	CALL	SysTryHC
	MOV	RDI,[RSP]
	CALL	DrvMapRead
	JMP	.untry
.catch:
	PUSH	BYTE 0
	PUSH	RDI
	CALL	DrvUnlockHC
	RET
.untry:
	CALL	SysUntryHC
	ADD	RSP,8
	HC_INVOKE_POP HC_CALL_USER
%endmacro

SECTION .text
BITS 64
HOLYC_COMMAND ChkDskConfirmHC,ChkDskConfirmCpp,2,1,HC_CALL_PRINT
HOLYC_COMMAND RedSeaChkDskLstHC,RedSeaChkDskLstCpp,6,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND RedSeaChkDskHC,RedSeaChkDskCpp,3,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND FAT32ChkDskLstHC,FAT32ChkDskLstCpp,6,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND FAT32ChkDskHC,FAT32ChkDskCpp,3,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND DskChkHC,DskChkCpp,3,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND RedSeaDrvViewHC,RedSeaDrvViewCpp,1,0,HC_CALL_USER
DRV_MAP_TRY RedSeaDrvViewHC
HOLYC_COMMAND FAT32DrvViewHC,FAT32DrvViewCpp,1,0,HC_CALL_USER
DRV_MAP_TRY FAT32DrvViewHC
HOLYC_COMMAND DrvViewHC,DrvViewCpp,1,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND DskViewHC,DskViewCpp,1,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND RedSeaUnusedDrvSpaceHC,RedSeaUnusedDrvSpaceCpp,1,0,HC_CALL_USER
DRV_MAP_TRY RedSeaUnusedDrvSpaceHC
HOLYC_COMMAND FAT32UnusedDrvSpaceHC,FAT32UnusedDrvSpaceCpp,1,0,HC_CALL_USER
DRV_MAP_TRY FAT32UnusedDrvSpaceHC
HOLYC_COMMAND DrvUnusedHC,DrvUnusedCpp,1,0,HC_CALL_PRINT_HEAP

SECTION .note.GNU-stack noalloc noexec nowrite progbits
