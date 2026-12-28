%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL LexFilePushHC,LexFilePopHC,LexDollarHC,LexIncludeStrHC,LexDocReadHC,LexInStrHC
EXTERN LexFilePushCpp,LexFilePopCpp,LexDollarCpp,LexIncludeStrCpp,LexInStrCpp
EXTERN LexDocNewCpp,LexDocLoadCpp,FileReadHC
GLOBAL CmpCtrlNewHC,CmpCtrlDelHC,CmpCtrlSizeHC,LexHC,LexGetCharHC,LexFirstRemHC,LexAttachDocHC
GLOBAL PrsKeyWordHC,LexSkipEolHC
EXTERN CmpCtrlNewCpp,CmpCtrlDelCpp,CmpCtrlSizeCpp,LexEntryCpp,_Z10LexGetCharR8CCmpCtrl,LexFirstRemCpp,LexAttachDocCpp
EXTERN PrsKeyWordCpp,LexSkipEolCpp

HOLYC_CPP LexFilePushHC,LexFilePushCpp,1
HOLYC_CPP LexFilePopHC,LexFilePopCpp,1
HOLYC_CPP CmpCtrlNewHC,CmpCtrlNewCpp,3
HOLYC_CPP CmpCtrlDelHC,CmpCtrlDelCpp,1
HOLYC_CPP CmpCtrlSizeHC,CmpCtrlSizeCpp,1
HOLYC_CPP LexDollarHC,LexDollarCpp,3
HOLYC_CPP LexGetCharHC,_Z10LexGetCharR8CCmpCtrl,1
HOLYC_CPP LexSkipEolHC,LexSkipEolCpp,1
HOLYC_CPP LexFirstRemHC,LexFirstRemCpp,3
HOLYC_CPP LexIncludeStrHC,LexIncludeStrCpp,4
; FileRead's diagnostics walk the HolyC frames of both document calls.
LexDocReadHC:
	HC_FRAME_SETUP 2
	CALL	LexDocNewCpp
	TEST	RAX,RAX
	JZ	.done
	SUB	RSP,16
	MOV	[RSP+8],RAX
	MOV	QWORD [RSP],0
	MOV	RAX,RSP
	PUSH	0
	PUSH	RAX
	PUSH	QWORD [RBP+16]
	CALL	FileReadHC
	MOV	RSI,RAX
	POP	RDX
	POP	RDI
	CALL	LexDocLoadCpp
.done:
	HC_FRAME_LEAVE
	RET	16

LexAttachDocHC:
	HC_FRAME_SETUP 6
	TEST	RDX,RDX
	JNZ	.borrow
	TEST	RCX,RCX
	JZ	.attach
	PUSH	32	; DOCF_DBL_DOLLARS
	PUSH	RCX
	CALL	LexDocReadHC
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RDX,RAX
	MOV	ECX,1
	MOV	R8,[RBP+48]
	MOV	R9,[RBP+56]
	JMP	.attach
.borrow:
	XOR	ECX,ECX
.attach:
	CALL	LexAttachDocCpp
	HC_FRAME_LEAVE
	RET	48

HOLYC_CPP LexInStrHC,LexInStrCpp,4
HOLYC_COMMAND LexHC,LexEntryCpp,1
HOLYC_CPP PrsKeyWordHC,PrsKeyWordCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
