%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
EXTERN _CALL
GLOBAL PrsAsmImmHC,PrsAsmArgHC,AsmMakeArgMaskHC,AsmStoreNumHC,PrsBinFileHC
GLOBAL PrsAsmInstHC,PrsAsmDefineHC,PrsAsmBlkHC
EXTERN PrsAsmInstCpp,PrsAsmDefineCpp,PrsAsmBlkCpp
EXTERN PrsAsmImmCpp,PrsAsmArgCpp,AsmMakeArgMaskCpp,AsmStoreNumCpp,PrsBinFileCpp

HOLYC_COMMAND PrsAsmImmHC,PrsAsmImmCpp,2,1,1
HOLYC_COMMAND PrsAsmArgHC,PrsAsmArgCpp,3
HOLYC_CPP AsmMakeArgMaskHC,AsmMakeArgMaskCpp,2
HOLYC_CPP AsmStoreNumHC,AsmStoreNumCpp,4,1
HOLYC_CPP PrsAsmInstHC,PrsAsmInstCpp,3,1
HOLYC_COMMAND PrsAsmDefineHC,PrsAsmDefineCpp,2,0,1
HOLYC_COMMAND PrsBinFileHC,PrsBinFileCpp,1
HOLYC_COMMAND PrsAsmBlkHC,PrsAsmBlkCpp,2
