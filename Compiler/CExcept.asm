%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL UndefinedExternHC,LexExceptHC
GLOBAL LexPutTokenHC,LexPutLineHC,LexPutPosHC,LexWarnHC
EXTERN UndefinedExternCpp,LexExceptCpp
EXTERN LexPutTokenCpp,LexPutLineCpp,LexPutPosCpp,LexWarnCpp

HOLYC_CPP LexPutTokenHC,LexPutTokenCpp,1
HOLYC_CPP LexPutLineHC,LexPutLineCpp,2
HOLYC_CPP LexPutPosHC,LexPutPosCpp,1
HOLYC_CPP LexWarnHC,LexWarnCpp,2
HOLYC_CPP LexExceptHC,LexExceptCpp,2

UndefinedExternHC:
	MOV	RDI,[RSP]
	AND	RSP,-16
	CALL	UndefinedExternCpp

SECTION .note.GNU-stack noalloc noexec nowrite progbits
