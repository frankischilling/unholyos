%include "Kernel/KernelA.inc"

GLOBAL FindWizHC
EXTERN FindWizCpp

SECTION .text
BITS 64
HOLYC_CPP FindWizHC,FindWizCpp,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
