%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL HashEntrySize2HC,HashTableSize2HC
EXTERN HashEntrySize2Cpp,HashTableSize2Cpp

HOLYC_CPP HashEntrySize2HC,HashEntrySize2Cpp,1
HOLYC_CPP HashTableSize2HC,HashTableSize2Cpp,1

GLOBAL MapFileWriteHC
EXTERN MapFileWriteCpp
HOLYC_CPP MapFileWriteHC,MapFileWriteCpp,3

SECTION .note.GNU-stack noalloc noexec nowrite progbits
