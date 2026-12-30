%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL UndefinedExternHC
GLOBAL LexExceptHC:function (LexBootDbg-LexExceptHC)
GLOBAL LexPutTokenHC,LexPutLineHC,LexPutPosHC,LexWarnHC
EXTERN UndefinedExternCpp,LexExceptEntryCpp
EXTERN LexPutTokenCpp,LexPutLineCpp,LexPutPosCpp,LexWarnCpp

HOLYC_CPP LexPutTokenHC,LexPutTokenCpp,1
HOLYC_CPP LexPutLineHC,LexPutLineCpp,2
HOLYC_CPP LexPutPosHC,LexPutPosCpp,1
HOLYC_CPP LexWarnHC,LexWarnCpp,2
LexExceptHC:
	HC_FRAME_SETUP 2
	CALL	LexExceptEntryCpp
	HC_FRAME_LEAVE
	RET	16

GLOBAL LexExceptHC.raise
EXTERN RaiseHolyC

; Keep the throw return address in LexExcept. RSI points to the
; linked parser frames, which KExcept walks before entering the catch.
LexExceptHC.raise:
	PUSH	RBP
	MOV	RBP,RSI
	CALL	RaiseHolyC
	UD2

GLOBAL LexBootDbg:function (LexBootDbg.end-LexBootDbg)
EXTERN DbgHC

; Dbg takes the HolyC message and number and pops both on G.
LexBootDbg:
	PUSH	0
	PUSH	RDI
	CALL	DbgHC
	RET
.end:

GLOBAL UnusedExternWarningHC
EXTERN UnusedExternWarningCpp
HOLYC_CPP UnusedExternWarningHC,UnusedExternWarningCpp,2

GLOBAL ParenWarningHC
EXTERN ParenWarningCpp
HOLYC_CPP ParenWarningHC,ParenWarningCpp,1

GLOBAL ICClassPutHC
EXTERN ICClassPutCpp
HOLYC_CPP ICClassPutHC,ICClassPutCpp,1

GLOBAL ICArgPutHC
EXTERN ICArgPutCpp
HOLYC_CPP ICArgPutHC,ICArgPutCpp,2

GLOBAL ICPutHC
EXTERN ICPutCpp
HOLYC_CPP ICPutHC,ICPutCpp,2

UndefinedExternHC:
	PUSH	RBP
	MOV	RBP,RSP
	MOV	RDI,[RBP+8]
	AND	RSP,-16
	CALL	UndefinedExternCpp
	MOV	RDI,'UndefExt'
	CALL	RaiseHolyC
	UD2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
