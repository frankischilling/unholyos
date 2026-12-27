%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL UndefinedExternHC,LexExceptHC
GLOBAL LexPutTokenHC,LexPutLineHC,LexPutPosHC,LexWarnHC
EXTERN UndefinedExternCpp,LexExceptEntryCpp
EXTERN LexPutTokenCpp,LexPutLineCpp,LexPutPosCpp,LexWarnCpp

HOLYC_CPP LexPutTokenHC,LexPutTokenCpp,1
HOLYC_CPP LexPutLineHC,LexPutLineCpp,2
HOLYC_CPP LexPutPosHC,LexPutPosCpp,1
HOLYC_CPP LexWarnHC,LexWarnCpp,2
HOLYC_CPP LexExceptHC,LexExceptEntryCpp,2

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
	UD2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
