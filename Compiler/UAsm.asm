%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL InstEntriesCompareHC,InstEntryFindHC,UAsmHashLoadHC
EXTERN InstEntriesCompareCpp,InstEntryFindCpp,UAsmHashLoadCpp
GLOBAL UiHC,UHC,UnHC
EXTERN UiCpp,UCpp,UnBodyCpp,PrintWarnHC

HOLYC_CPP InstEntriesCompareHC,InstEntriesCompareCpp,2
HOLYC_CPP InstEntryFindHC,InstEntryFindCpp,3
HOLYC_CPP UAsmHashLoadHC,UAsmHashLoadCpp,0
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
	HC_FRAME_CALL %1
	RET	24
%endmacro

UHC:
	UASM_LIST UCpp

UnHC:
	UASM_LIST UnBodyCpp

SECTION .rodata
UAsmWarn16: DB "16-bit unassembly is not well supported.",10,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
