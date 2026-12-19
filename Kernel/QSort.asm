%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL QSort2aHC,QSort2bHC
EXTERN QSort2aCpp,QSort2bCpp

SECTION .text
BITS 64
HOLYC_CPP QSort2aHC,QSort2aCpp,3
HOLYC_CPP QSort2bHC,QSort2bCpp,5

SECTION .note.GNU-stack noalloc noexec nowrite progbits
