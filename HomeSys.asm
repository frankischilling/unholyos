%include "Kernel/KernelA.inc"

GLOBAL UserStartUpHC,SrvStartUpHC
EXTERN UserStartUpCpp,SrvStartUpCpp

SECTION .text
BITS 64

HOLYC_CPP UserStartUpHC,UserStartUpCpp,0
HOLYC_CPP SrvStartUpHC,SrvStartUpCpp,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
