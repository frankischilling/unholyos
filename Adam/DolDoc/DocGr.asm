%include "Kernel/KernelA.inc"

GLOBAL PopUpColorHC,PopUpColorLightingHC,PopUpTransformHC
GLOBAL DitherColorDrawItHC,DitherColor2HC,PopUpColorDitherHC
EXTERN _FREE,_MALLOC
EXTERN PopUpColorCpp,PopUpColorLightingCpp,PopUpTransformCpp
EXTERN DitherColorDrawItCpp,DitherColor2Cpp,PopUpColorDitherCpp

SECTION .text
BITS 64

GLOBAL DocGrCall1:function (DocGrCall1.end-DocGrCall1)
CALL_HOLYC_CALLBACK DocGrCall1,1
.end:

HOLYC_COMMAND PopUpColorHC,PopUpColorCpp,3,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND PopUpColorLightingHC,PopUpColorLightingCpp,1,0,HC_CALL_PRINT_HEAP
HOLYC_CPP PopUpTransformHC,PopUpTransformCpp,1,1
HOLYC_CPP DitherColorDrawItHC,DitherColorDrawItCpp,2
HOLYC_CPP DitherColor2HC,DitherColor2Cpp,1
HOLYC_CPP PopUpColorDitherHC,PopUpColorDitherCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
