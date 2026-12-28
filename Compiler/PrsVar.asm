BITS 64
%include "Kernel/KernelA.inc"
SECTION .text
EXTERN _CALL

GLOBAL PrsVarInitHC
EXTERN PrsVarInitCpp
HOLYC_COMMAND PrsVarInitHC,PrsVarInitCpp,8,0,1

GLOBAL PrsVarInit2HC
EXTERN PrsVarInit2Cpp
HOLYC_COMMAND PrsVarInit2HC,PrsVarInit2Cpp,8

GLOBAL PrsGlblInitHC
EXTERN PrsGlblInitCpp
HOLYC_COMMAND PrsGlblInitHC,PrsGlblInitCpp,3

GLOBAL PrsStaticInitHC
EXTERN PrsStaticInitCpp
HOLYC_COMMAND PrsStaticInitHC,PrsStaticInitCpp,3

GLOBAL PrsArrayDimsHC
EXTERN PrsArrayDimsCpp
HOLYC_COMMAND PrsArrayDimsHC,PrsArrayDimsCpp,3

GLOBAL PrsTypeHC
EXTERN PrsTypeCpp
HOLYC_COMMAND PrsTypeHC,PrsTypeCpp,9

GLOBAL PrsDotDotDotHC
EXTERN PrsDotDotDotCpp
HOLYC_COMMAND PrsDotDotDotHC,PrsDotDotDotCpp,3

GLOBAL PrsVarLstHC
EXTERN PrsVarLstCpp
HOLYC_COMMAND PrsVarLstHC,PrsVarLstCpp,4,0,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
