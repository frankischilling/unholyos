%include "Kernel/KernelA.inc"

GLOBAL FHC,RHC,FDHC,RDHC
EXTERN FCpp,RCpp,FDCpp,RDCpp

SECTION .text
BITS 64

HOLYC_CPP FHC,FCpp,2
HOLYC_CPP RHC,RCpp,3
HOLYC_CPP FDHC,FDCpp,2
HOLYC_CPP RDHC,RDCpp,3

SECTION .note.GNU-stack noalloc noexec nowrite progbits
