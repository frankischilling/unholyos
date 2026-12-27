%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL DocTagLen:function (DocTagLen.end-DocTagLen)
GLOBAL DocCharDistHC,DocDelToNumHC,DocDelToEntryHC,DocBorderLstDrawHC
EXTERN DocCharDistCpp,DocDelToNum,DocDelToEntry,DocBorderLstDraw
GLOBAL DocWordWrapDelHC,DocRecalcXYHC,DocSplitTagHC,DocWordWrapAddHC,DocTmpAttrHC
EXTERN DocWordWrapDelCpp,DocRecalcXYCpp,DocSplitTagCpp,DocWordWrapAddCpp,DocTmpAttrCpp

SECTION .text
BITS 64

HOLYC_CPP DocWordWrapDelHC,DocWordWrapDelCpp,8
HOLYC_CPP DocRecalcXYHC,DocRecalcXYCpp,12
HOLYC_CPP DocSplitTagHC,DocSplitTagCpp,6
HOLYC_CPP DocWordWrapAddHC,DocWordWrapAddCpp,7
HOLYC_CPP DocTmpAttrHC,DocTmpAttrCpp,3
HOLYC_CPP DocCharDistHC,DocCharDistCpp,3
HOLYC_CPP DocDelToNumHC,DocDelToNum,2
HOLYC_CPP DocDelToEntryHC,DocDelToEntry,3
HOLYC_CPP DocBorderLstDrawHC,DocBorderLstDraw,1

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
