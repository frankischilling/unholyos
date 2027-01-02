%include "Kernel/KernelA.inc"

BITS 64
EXTERN _FREE,_MALLOC
SECTION .text
GLOBAL InstEntriesCompareHC,InstEntryFindHC,UAsmHashLoadHC
EXTERN InstEntriesCompareCpp,InstEntryFindCpp,UAsmHashLoadFrameCpp
GLOBAL UiHC,UHC,UnHC
EXTERN UiCpp,UCpp,UnBodyCpp,PrintWarnHC

HOLYC_CPP InstEntriesCompareHC,InstEntriesCompareCpp,2
HOLYC_CPP InstEntryFindHC,InstEntryFindCpp,3
HOLYC_COMMAND UAsmHashLoadHC,UAsmHashLoadFrameCpp,0,0,HC_CALL_PRINT_HEAP
HOLYC_CPP UiHC,UiCpp,5

; Keep the PrintWarn return address inside U or Un for Caller.
%macro UASM_LIST 1
	HC_FRAME_ENTER
	CMP	QWORD [RBP+32],16
	JNE	%%list
	PUSH	0
	LEA	RAX,[REL UAsmWarn16]
	PUSH	RAX
	CALL	PrintWarnHC
	ADD	RSP,16
%%list:
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RDX,[RBP+32]
	MOV	RCX,RBP
	LEA	R8,[REL .execute]
	HC_FRAME_CALL %1
	RET	24
	HC_COMMAND_EXECUTE HC_CALL_PRINT_HEAP
%endmacro

UHC:
	UASM_LIST UCpp

UnHC:
	UASM_LIST UnBodyCpp

SECTION .rodata
UAsmWarn16: DB "16-bit unassembly is not well supported.",10,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
