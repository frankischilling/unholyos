%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL UndefinedExternHC,LexExceptHC
EXTERN UndefinedExternCpp,LexExceptCpp

HOLYC_CPP LexExceptHC,LexExceptCpp,2

UndefinedExternHC:
	MOV	RDI,[RSP]
	AND	RSP,-16
	CALL	UndefinedExternCpp

SECTION .note.GNU-stack noalloc noexec nowrite progbits
