%include "Kernel/KernelA.inc"

GLOBAL DocGetStr2HC
EXTERN DocGetStr2Cpp

SECTION .text
BITS 64
HOLYC_CPP DocGetStr2HC,DocGetStr2Cpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
