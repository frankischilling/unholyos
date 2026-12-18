%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL CmpLoadDefinesHC,CmpFillTablesHC
EXTERN CmpLoadDefinesCpp,CmpFillTablesCpp

HOLYC_CPP CmpLoadDefinesHC,CmpLoadDefinesCpp,0
HOLYC_CPP CmpFillTablesHC,CmpFillTablesCpp,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
