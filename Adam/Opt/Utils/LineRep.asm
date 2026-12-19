%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL LineRep1HC,LineRep2HC,LineRepHC,SizeRep1HC,SizeRep2HC,SizeRepHC
EXTERN LineRep1Cpp,LineRep2Cpp,LineRepCpp,SizeRep1Cpp,SizeRep2Cpp,SizeRepCpp

SECTION .text
BITS 64
HOLYC_CPP LineRep1HC,LineRep1Cpp,1
HOLYC_CPP LineRep2HC,LineRep2Cpp,2
HOLYC_CPP LineRepHC,LineRepCpp,2
HOLYC_CPP SizeRep1HC,SizeRep1Cpp,2
HOLYC_CPP SizeRep2HC,SizeRep2Cpp,2
HOLYC_CPP SizeRepHC,SizeRepCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
