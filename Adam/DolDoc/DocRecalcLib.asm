%include "Kernel/KernelA.inc"

GLOBAL DocUpdateTaskDocsHC
EXTERN DocUpdateTaskDocs

SECTION .text
BITS 64
HOLYC_COMMAND DocUpdateTaskDocsHC,DocUpdateTaskDocs,1,0,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
