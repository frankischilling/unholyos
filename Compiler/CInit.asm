%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL CmpLoadDefinesHC,CmpFillTablesHC
EXTERN DefineLstLoadHC,CmpFillTablesCpp

CmpLoadDefinesHC:
	HC_DEFINE_LISTS cmp_define_lists,14
	RET
HOLYC_CPP CmpFillTablesHC,CmpFillTablesCpp,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
