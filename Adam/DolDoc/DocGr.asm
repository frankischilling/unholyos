%include "Kernel/KernelA.inc"

GLOBAL PopUpColorHC,PopUpColorLightingHC,PopUpTransformHC
GLOBAL DitherColorDrawItHC,DitherColor2HC,PopUpColorDitherHC
EXTERN PopUpColorCpp,PopUpColorLightingCpp,PopUpTransformCpp
EXTERN DitherColorDrawItCpp,DitherColor2Cpp,PopUpColorDitherCpp

SECTION .text
BITS 64

GLOBAL DocGrCall1:function (DocGrCall1.end-DocGrCall1)
CALL_HOLYC_CALLBACK DocGrCall1,1
.end:

HOLYC_CPP PopUpColorHC,PopUpColorCpp,3
HOLYC_CPP PopUpColorLightingHC,PopUpColorLightingCpp,1
HOLYC_CPP PopUpTransformHC,PopUpTransformCpp,1,1
HOLYC_CPP DitherColorDrawItHC,DitherColorDrawItCpp,2
HOLYC_CPP DitherColor2HC,DitherColor2Cpp,1
HOLYC_CPP PopUpColorDitherHC,PopUpColorDitherCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
