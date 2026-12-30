%include "Kernel/KernelA.inc"

GLOBAL EdUndoFilterHC,DocGetStr2HC
EXTERN _Z12EdUndoFilterR4CDoc
EXTERN DocGetStr2Cpp,_MALLOC,_FREE

SECTION .text
BITS 64
HOLYC_CPP EdUndoFilterHC,_Z12EdUndoFilterR4CDoc,1
HOLYC_COMMAND DocGetStr2HC,DocGetStr2Cpp,1,0,HC_CALL_PRINT_HEAP
SPRITE_DRAW_IMPORT DocScanLineCpp,DocScanLineHC,4
SPRITE_DRAW_IMPORT DocBottomCpp,DocBottomHC,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
