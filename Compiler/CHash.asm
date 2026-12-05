%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL HashTableSize2HC
EXTERN HashTableSize2Cpp

HOLYC_CPP HashTableSize2HC,HashTableSize2Cpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
