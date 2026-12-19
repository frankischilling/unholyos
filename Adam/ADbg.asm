%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL ClassRep2HC,ClassRepHC,ClassRepDHC,UpdateRegVarImgHC,FunRepHC,UfHC
EXTERN ClassRep2Cpp,ClassRepCpp,ClassRepDCpp,UpdateRegVarImgCpp,FunRepCpp,UfCpp

SECTION .text
BITS 64

HOLYC_CPP ClassRep2HC,ClassRep2Cpp,8
HOLYC_CPP ClassRepHC,ClassRepCpp,5
HOLYC_CPP ClassRepDHC,ClassRepDCpp,5
HOLYC_CPP UpdateRegVarImgHC,UpdateRegVarImgCpp,3
HOLYC_CPP FunRepHC,FunRepCpp,4
HOLYC_CPP UfHC,UfCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
