%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL StreamDocHC,DocLineReadHC,DocLineWriteHC
GLOBAL DocCaptureUndoHC,DocUndoRestoreHC
EXTERN StreamDocCpp,DocLineReadCpp,DocLineWriteCpp
EXTERN _Z14DocCaptureUndoR4CDocb,_Z14DocUndoRestoreR4CDoc

HOLYC_CPP StreamDocHC,StreamDocCpp,1
HOLYC_CPP DocLineReadHC,DocLineReadCpp,3
HOLYC_CPP DocLineWriteHC,DocLineWriteCpp,3
HOLYC_CPP DocCaptureUndoHC,_Z14DocCaptureUndoR4CDocb,2,1
HOLYC_CPP DocUndoRestoreHC,_Z14DocUndoRestoreR4CDoc,1
SPRITE_DRAW_IMPORT StreamDocLock,DocLockHC,1
SPRITE_DRAW_IMPORT StreamDocUnlock,DocUnlockHC,1
SPRITE_DRAW_IMPORT DocLineReadDoc,DocReadHC,2
SPRITE_DRAW_IMPORT DocLineTop,DocTopHC,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
