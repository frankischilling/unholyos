%include "Kernel/KernelA.inc"

GLOBAL DocTagLen:function (DocTagLen.end-DocTagLen)
GLOBAL DocHighlightHC,DocRecalcHC,DocEntryRunHC
EXTERN DocHighlightCpp,DocRecalcCpp,DocEntryRun
GLOBAL DocWordWrapDelHC,DocRecalcXYHC,DocSplitTagHC,DocWordWrapAddHC,DocTmpAttrHC
EXTERN DocWordWrapDelCpp,DocRecalcXYCpp,DocSplitTagCpp,DocWordWrapAddCpp,DocTmpAttrCpp

SECTION .text
BITS 64

HOLYC_CPP DocHighlightHC,DocHighlightCpp,4
HOLYC_CPP DocWordWrapDelHC,DocWordWrapDelCpp,8
HOLYC_CPP DocRecalcXYHC,DocRecalcXYCpp,12
HOLYC_CPP DocSplitTagHC,DocSplitTagCpp,6
HOLYC_CPP DocWordWrapAddHC,DocWordWrapAddCpp,7
HOLYC_CPP DocTmpAttrHC,DocTmpAttrCpp,3
HOLYC_COMMAND DocRecalcHC,DocRecalcCpp,2,0,HC_CALL_USER
HOLYC_COMMAND DocEntryRunHC,DocEntryRun,4,0,HC_CALL_USER

; RDI points to a NUL-terminated DolDoc tag in RAM.
DocTagLen:
	MOV	RDX,RDI
	TEST	DIL,7
	JZ	.words
.prefix:
	CMP	BYTE [RDI],0
	JE	.done
	INC	RDI
	TEST	DIL,7
	JNZ	.prefix
.words:
	MOV	R8,0x0101010101010101
	MOV	R9,0x8080808080808080
.next:
	; An aligned load stays inside the current page.
	MOV	RAX,[RDI]
	MOV	RCX,RAX
	SUB	RAX,R8
	NOT	RCX
	AND	RAX,RCX
	AND	RAX,R9
	JNZ	.found
	ADD	RDI,8
	JMP	.next
.found:
	BSF	RAX,RAX
	SHR	RAX,3
	ADD	RDI,RAX
.done:
	MOV	RAX,RDI
	SUB	RAX,RDX
	RET
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
