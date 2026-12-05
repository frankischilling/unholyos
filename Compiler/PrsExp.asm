%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL LexExpressionHC,LexExpressionI64HC,LexExpressionF64HC
EXTERN LexExpressionCpp,LexExpressionI64Cpp,LexExpressionF64Cpp

HOLYC_CPP LexExpressionHC,LexExpressionCpp,1
HOLYC_CPP LexExpressionI64HC,LexExpressionI64Cpp,1
HOLYC_CPP LexExpressionF64HC,LexExpressionF64Cpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
