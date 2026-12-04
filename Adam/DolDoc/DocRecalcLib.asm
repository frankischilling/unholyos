%include "Kernel/KernelA.inc"

GLOBAL DocUpdateTaskDocsHC
EXTERN DocUpdateTaskDocs

SECTION .text
BITS 64
HOLYC_CPP DocUpdateTaskDocsHC,DocUpdateTaskDocs,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
