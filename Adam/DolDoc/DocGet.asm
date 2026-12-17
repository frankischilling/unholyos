%include "Kernel/KernelA.inc"

GLOBAL EdUndoFilterHC,DocGetStr2HC
EXTERN _Z12EdUndoFilterR4CDoc
EXTERN DocGetStr2Cpp

SECTION .text
BITS 64
HOLYC_CPP EdUndoFilterHC,_Z12EdUndoFilterR4CDoc,1
HOLYC_CPP DocGetStr2HC,DocGetStr2Cpp,1
SPRITE_DRAW_IMPORT DocGetKeyCpp,DocGetKeyHC,1
SPRITE_DRAW_IMPORT DocScanLineCpp,DocScanLineHC,4
SPRITE_DRAW_IMPORT DocBottomCpp,DocBottomHC,1
SPRITE_DRAW_IMPORT DocEntryRunCpp,DocEntryRunHC,4
SPRITE_DRAW_IMPORT DocGetExit,ExitHC,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
