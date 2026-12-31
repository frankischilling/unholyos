%include "Kernel/KernelA.inc"

GLOBAL DocInitHC
EXTERN DefineLstLoadHC,DocInit

SECTION .text
BITS 64

DocInitHC:
	HC_DEFINE_LISTS doc_define_lists,3
HOLYC_COMMAND DocInitHC.tables,DocInit,0,1,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
