%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL GrBitMap4ToBitMap8HC
EXTERN GrBitMap4ToBitMap8

HOLYC_CPP GrBitMap4ToBitMap8HC,GrBitMap4ToBitMap8,4
