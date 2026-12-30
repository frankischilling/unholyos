%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL DocInitHC
EXTERN DefineLstLoadHC,DocInitTables

SECTION .text
BITS 64

DocInitHC:
	HC_DEFINE_LISTS doc_define_lists,3
HOLYC_COMMAND DocInitHC.tables,DocInitTables,0,1,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
