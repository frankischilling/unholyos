%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL AsmPrsInsFlagsHC,AsmHashLoadHC
EXTERN AsmPrsInsFlagsCpp,AsmHashLoadCpp

HOLYC_CPP AsmPrsInsFlagsHC,AsmPrsInsFlagsCpp,2
HOLYC_CPP AsmHashLoadHC,AsmHashLoadCpp,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
