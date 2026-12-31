%include "Kernel/KernelA.inc"

BITS 64
EXTERN _FREE,_MALLOC
SECTION .text
GLOBAL UndefinedExternHC
GLOBAL LexExceptHC:function (LexBootDbg-LexExceptHC)
GLOBAL LexPutTokenHC,LexPutLineHC,LexPutPosHC,LexWarnHC
EXTERN UndefinedExternCpp,LexExceptEntryCpp
EXTERN LexPutTokenCpp,LexPutLineCpp,LexPutPosCpp,LexWarnCpp

HOLYC_COMMAND LexPutTokenHC,LexPutTokenCpp,1,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND LexPutLineHC,LexPutLineCpp,2,0,HC_CALL_USER
GLOBAL LexPutPosHC.execute
HOLYC_COMMAND LexPutPosHC,LexPutPosCpp,1,0,HC_CALL_PRINT_HEAP
GLOBAL LexWarnHC.execute
HOLYC_COMMAND LexWarnHC,LexWarnCpp,2,0,HC_CALL_PRINT_HEAP

LexExceptHC:
	HC_FRAME_SETUP 2
	CALL	LexExceptEntryCpp
	HC_FRAME_LEAVE
	RET	16

GLOBAL LexExceptHC.execute
	HC_COMMAND_EXECUTE HC_CALL_PRINT_HEAP
GLOBAL LexExceptHC.raise
EXTERN ThrowHC

; Keep the throw return address in LexExcept. RSI points to the
; linked parser frames, which KExcept walks before entering the catch.
LexExceptHC.raise:
	PUSH	RBP
	MOV	RBP,RSI
	PUSH	0
	PUSH	RDI
	CALL	ThrowHC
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
HOLYC_COMMAND UnusedExternWarningHC,UnusedExternWarningCpp,2,0,HC_CALL_PRINT_HEAP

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
	PUSH	0
	PUSH	RDI
	CALL	ThrowHC
	UD2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
