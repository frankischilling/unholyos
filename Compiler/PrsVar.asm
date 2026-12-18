BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL PrsVarInitHC
EXTERN PrsVarInitCpp
HOLYC_CPP PrsVarInitHC,PrsVarInitCpp,8

GLOBAL PrsVarInit2HC
EXTERN PrsVarInit2Cpp
HOLYC_CPP PrsVarInit2HC,PrsVarInit2Cpp,8

GLOBAL PrsGlblInitHC
EXTERN PrsGlblInitCpp
HOLYC_CPP PrsGlblInitHC,PrsGlblInitCpp,3

GLOBAL PrsStaticInitHC
EXTERN PrsStaticInitCpp
HOLYC_CPP PrsStaticInitHC,PrsStaticInitCpp,3

GLOBAL PrsArrayDimsHC
EXTERN PrsArrayDimsCpp
HOLYC_CPP PrsArrayDimsHC,PrsArrayDimsCpp,3

GLOBAL PrsTypeHC
EXTERN PrsTypeCpp
HOLYC_CPP PrsTypeHC,PrsTypeCpp,9

GLOBAL PrsDotDotDotHC
EXTERN PrsDotDotDotCpp
HOLYC_CPP PrsDotDotDotHC,PrsDotDotDotCpp,3

GLOBAL PrsVarLstHC
EXTERN PrsVarLstCpp
HOLYC_CPP PrsVarLstHC,PrsVarLstCpp,4

SECTION .note.GNU-stack noalloc noexec nowrite progbits
