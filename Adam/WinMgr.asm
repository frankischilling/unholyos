%include "Kernel/KernelA.inc"

GLOBAL WinCursorPosSetHC
EXTERN WinCursorPosSetCpp

SECTION .text
BITS 64
HOLYC_CPP WinCursorPosSetHC,WinCursorPosSetCpp,4

SECTION .note.GNU-stack noalloc noexec nowrite progbits
