%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL HasLowerHC,HashFunSegFindHC,FunSegFindHC,FunSegCacheAddHC,FunSegCacheFindHC
GLOBAL StrPrintFunSegHC,SrcLineNumHC,SrcFileNameHC,SrcEdLinkHC,PutSrcLinkHC,EHC,ManHC
GLOBAL SrcLineEstimate:function (SrcLineEstimate.end-SrcLineEstimate)
EXTERN HasLowerCpp,HashFunSegFindCpp,FunSegFindCpp,FunSegCacheAddCpp,FunSegCacheFindCpp
EXTERN StrPrintFunSegCpp,SrcLineNumCpp,SrcFileNameCpp,SrcEdLink,PutSrcLinkCpp,ECpp,ManCpp

SECTION .text
BITS 64
HOLYC_CPP HasLowerHC,HasLowerCpp,1
HOLYC_CPP HashFunSegFindHC,HashFunSegFindCpp,5
HOLYC_CPP FunSegFindHC,FunSegFindCpp,2
HOLYC_CPP FunSegCacheAddHC,FunSegCacheAddCpp,2
HOLYC_CPP FunSegCacheFindHC,FunSegCacheFindCpp,2
HOLYC_CPP StrPrintFunSegHC,StrPrintFunSegCpp,4

; SrcLineNum passes the signed estimate to ClampI64. Keep the multiply
; and divide on the x87 stack through the implicit conversion to I64.
SrcLineEstimate:
	PUSH	RDI
	FILD	QWORD [RSP]
	MOV	[RSP],RSI
	FILD	QWORD [RSP]
	FMULP	ST1,ST0
	MOV	[RSP],RDX
	FILD	QWORD [RSP]
	FDIVP	ST1,ST0
	FISTTP	QWORD [RSP]
	POP	RAX
	RET
.end:

HOLYC_CPP SrcLineNumHC,SrcLineNumCpp,2
HOLYC_CPP SrcFileNameHC,SrcFileNameCpp,3
HOLYC_CPP SrcEdLinkHC,SrcEdLink,3
HOLYC_CPP PutSrcLinkHC,PutSrcLinkCpp,3
HOLYC_COMMAND EHC,ECpp,3,1
HOLYC_COMMAND ManHC,ManCpp,2,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
