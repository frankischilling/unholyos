%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL LexExpressionHC,LexExpressionI64HC,LexExpressionF64HC
GLOBAL LexExpression2BinHC,IsLexExpression2BinHC
EXTERN LexExpressionCpp,LexExpressionI64Cpp,LexExpressionF64Cpp
EXTERN LexExpression2BinCpp,IsLexExpression2BinCpp

GLOBAL PrsAddOpHC
EXTERN PrsAddOpCpp
HOLYC_CPP PrsAddOpHC,PrsAddOpCpp,3

GLOBAL PrsExpression2HC
EXTERN PrsExpression2Cpp
HOLYC_CPP PrsExpression2HC,PrsExpression2Cpp,3

GLOBAL PrsExpressionHC
EXTERN PrsExpressionCpp
HOLYC_CPP PrsExpressionHC,PrsExpressionCpp,4

GLOBAL PrsSizeOfHC
EXTERN PrsSizeOfCpp
HOLYC_CPP PrsSizeOfHC,PrsSizeOfCpp,1

GLOBAL PrsOffsetOfHC
EXTERN PrsOffsetOfCpp
HOLYC_CPP PrsOffsetOfHC,PrsOffsetOfCpp,1

GLOBAL PrsFunCallHC
EXTERN PrsFunCallCpp
HOLYC_CPP PrsFunCallHC,PrsFunCallCpp,4

GLOBAL PrsUnaryTermHC
EXTERN PrsUnaryTermCpp
HOLYC_CPP PrsUnaryTermHC,PrsUnaryTermCpp,7

GLOBAL PrsUnaryModifierHC
EXTERN PrsUnaryModifierCpp
HOLYC_CPP PrsUnaryModifierHC,PrsUnaryModifierCpp,5

HOLYC_CPP LexExpression2BinHC,LexExpression2BinCpp,2
HOLYC_CPP IsLexExpression2BinHC,IsLexExpression2BinCpp,2
HOLYC_CPP LexExpressionHC,LexExpressionCpp,1
HOLYC_CPP LexExpressionI64HC,LexExpressionI64Cpp,1
HOLYC_CPP LexExpressionF64HC,LexExpressionF64Cpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
