%include "Kernel/KernelA.inc"

GLOBAL TimeInsHC,MyPutKeyHC,MyPutSHC
EXTERN TimeInsCpp,MyPutKeyCpp,MyPutSCpp

SECTION .text
BITS 64

HOLYC_CPP TimeInsHC,TimeInsCpp,0
HOLYC_CPP MyPutKeyHC,MyPutKeyCpp,2,1
HOLYC_CPP MyPutSHC,MyPutSCpp,1,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
