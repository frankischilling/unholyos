%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL GrBlotHC,GrBitMap4ToBitMap8HC,DCDiffHC
EXTERN GrBlotGuestCpp,GrBitMap4ToBitMap8,DCDiffGuestCpp

HOLYC_CPP GrBlotHC,GrBlotGuestCpp,4
HOLYC_CPP GrBitMap4ToBitMap8HC,GrBitMap4ToBitMap8,4
HOLYC_CPP DCDiffHC,DCDiffGuestCpp,2
