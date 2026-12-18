BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL PrsClassHC
EXTERN PrsClassCpp
HOLYC_CPP PrsClassHC,PrsClassCpp,4

GLOBAL PrsFunJoinHC
EXTERN PrsFunJoinCpp
HOLYC_CPP PrsFunJoinHC,PrsFunJoinCpp,4

SECTION .note.GNU-stack noalloc noexec nowrite progbits
