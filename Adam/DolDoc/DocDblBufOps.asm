BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL DocDblBufStartHC,DocDblBufEndHC,DocDblBufSwapHC
EXTERN DocDblBufStartCpp,DocDblBufEndCpp,DocDblBufSwapCpp
HOLYC_CPP DocDblBufStartHC,DocDblBufStartCpp,1
HOLYC_CPP DocDblBufEndHC,DocDblBufEndCpp,1,1
HOLYC_CPP DocDblBufSwapHC,DocDblBufSwapCpp,1,1
SPRITE_DRAW_IMPORT DocPutCpp,DocPutHC,1
SPRITE_DRAW_IMPORT DocDisplayCpp,DocDisplayHC,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
