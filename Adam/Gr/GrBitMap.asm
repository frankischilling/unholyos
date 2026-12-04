%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL GrBlotHC,GrBitMap4ToBitMap8HC
EXTERN GrBlotGuestCpp,GrBitMap4ToBitMap8

HOLYC_CPP GrBlotHC,GrBlotGuestCpp,4
HOLYC_CPP GrBitMap4ToBitMap8HC,GrBitMap4ToBitMap8,4
