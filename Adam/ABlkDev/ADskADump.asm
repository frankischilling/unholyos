BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL DBlkHC,DClusHC,DumpHC
EXTERN DBlkCpp,DClusCpp,DumpCpp
HOLYC_CPP DBlkHC,DBlkCpp,2
HOLYC_CPP DClusHC,DClusCpp,3
HOLYC_CPP DumpHC,DumpCpp,2
SPRITE_DRAW_IMPORT DumpBlkRead,BlkReadHC,4
SPRITE_DRAW_IMPORT DumpBlkWrite,BlkWriteHC,4
SPRITE_DRAW_IMPORT ClusNumNextCpp,ClusNumNextHC,3
SPRITE_DRAW_IMPORT ClusReadCpp,ClusReadHC,4
SPRITE_DRAW_IMPORT ClusWriteCpp,ClusWriteHC,4
SPRITE_DRAW_IMPORT DumpFileRead,FileReadHC,3
SPRITE_DRAW_IMPORT DumpView,ViewHC,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
