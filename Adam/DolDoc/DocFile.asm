%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
%ifdef DOCFILE_KERNEL
GLOBAL DocLoadHC,DocSaveHC,DocWriteHC
GLOBAL DocReadHC,DocTypeHC,TypeHC
GLOBAL DocInsDocHC
EXTERN DocLoadCpp,DocSaveCpp,DocWriteGuestCpp
EXTERN DocReadCpp,DocTypeCpp,TypeCpp
EXTERN DocInsDocCpp

HC_RETURN_TABLE 1
%define HC_SHARED_RETURNS
HOLYC_CPP DocLoadHC,DocLoadCpp,3
HOLYC_CPP DocSaveHC,DocSaveCpp,2
HOLYC_CPP DocWriteHC,DocWriteGuestCpp,2
HOLYC_CPP DocReadHC,DocReadCpp,2
HOLYC_CPP DocInsDocHC,DocInsDocCpp,2
HOLYC_CPP DocTypeHC,DocTypeCpp,3
HOLYC_CPP TypeHC,TypeCpp,2
%undef HC_SHARED_RETURNS
%else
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
%endif

SECTION .note.GNU-stack noalloc noexec nowrite progbits
