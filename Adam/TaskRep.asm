%include "Kernel/KernelA.inc"

BITS 64
GLOBAL TaskRepTaskGuestHC,TaskRepGuestHC
EXTERN TaskRepTaskCpp,TaskRepCpp

SECTION .text
HOLYC_CPP TaskRepTaskGuestHC,TaskRepTaskCpp,2
HOLYC_CPP TaskRepGuestHC,TaskRepCpp,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
