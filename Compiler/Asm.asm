%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL PrsAsmImmHC,PrsAsmArgHC,AsmMakeArgMaskHC,AsmStoreNumHC,PrsBinFileHC
GLOBAL PrsAsmInstHC,PrsAsmDefineHC,PrsAsmBlkHC
EXTERN PrsAsmInstCpp,PrsAsmDefineCpp,PrsAsmBlkCpp
EXTERN PrsAsmImmCpp,PrsAsmArgCpp,AsmMakeArgMaskCpp,AsmStoreNumCpp,PrsBinFileCpp

HOLYC_CPP PrsAsmImmHC,PrsAsmImmCpp,2,1
HOLYC_CPP PrsAsmArgHC,PrsAsmArgCpp,3
HOLYC_CPP AsmMakeArgMaskHC,AsmMakeArgMaskCpp,2
HOLYC_CPP AsmStoreNumHC,AsmStoreNumCpp,4,1
HOLYC_CPP PrsAsmInstHC,PrsAsmInstCpp,3,1
HOLYC_CPP PrsAsmDefineHC,PrsAsmDefineCpp,2
HOLYC_CPP PrsBinFileHC,PrsBinFileCpp,1
HOLYC_CPP PrsAsmBlkHC,PrsAsmBlkCpp,2
