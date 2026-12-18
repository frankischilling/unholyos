%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL PrsAsmImmHC,PrsAsmArgHC,AsmMakeArgMaskHC,AsmStoreNumHC,PrsBinFileHC
GLOBAL PrsAsmDefineHC
EXTERN PrsAsmDefineCpp
EXTERN PrsAsmImmCpp,PrsAsmArgCpp,AsmMakeArgMaskCpp,AsmStoreNumCpp,PrsBinFileCpp

HOLYC_CPP PrsAsmImmHC,PrsAsmImmCpp,2,1
HOLYC_CPP PrsAsmArgHC,PrsAsmArgCpp,3
HOLYC_CPP AsmMakeArgMaskHC,AsmMakeArgMaskCpp,2
HOLYC_CPP AsmStoreNumHC,AsmStoreNumCpp,4,1
HOLYC_CPP PrsAsmDefineHC,PrsAsmDefineCpp,2
HOLYC_CPP PrsBinFileHC,PrsBinFileCpp,1
