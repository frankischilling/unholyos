%include "Kernel/KernelA.inc"

SECTION .text
BITS 64

%ifdef DOCNEW_KERNEL
GLOBAL DocLockHC,DocUnlockHC,IsEditableTextHC,DocEntryNewBaseHC,DocEntryNewTagHC
GLOBAL DocEntrySizeHC,DocRemSoftNewLinesHC,DocRstHC,DocDelHC,DocSizeHC,DocNewHC
EXTERN DocLockCpp,DocUnlockCpp,IsEditableTextCpp
EXTERN DocEntryNewBaseCpp,DocEntryNewTagCpp
EXTERN DocEntrySizeCpp,DocRemSoftNewLinesCpp,DocRstCpp,DocDelFrameCpp,DocSizeCpp,DocNewFrameCpp

HC_KERNEL_FRAMES EXTERN
HOLYC_CPP DocLockHC,DocLockCpp,1
HOLYC_CPP DocUnlockHC,DocUnlockCpp,1
HOLYC_CPP IsEditableTextHC,IsEditableTextCpp,1,1
HOLYC_COMMAND DocEntryNewBaseHC,DocEntryNewBaseCpp,6,0,HC_CALL_USER
HOLYC_COMMAND DocEntryNewTagHC,DocEntryNewTagCpp,3,0,HC_CALL_USER
HOLYC_CPP DocEntrySizeHC,DocEntrySizeCpp,2
HOLYC_COMMAND DocRemSoftNewLinesHC,DocRemSoftNewLinesCpp,2,0,HC_CALL_USER
HOLYC_COMMAND DocRstHC,DocRstCpp,2,0,HC_CALL_USER
HOLYC_COMMAND DocDelHC,DocDelFrameCpp,1,0,HC_CALL_USER
HOLYC_CPP DocSizeHC,DocSizeCpp,1
HOLYC_COMMAND DocNewHC,DocNewFrameCpp,2,0,HC_CALL_USER
%undef HC_SHARED_RETURNS
%else
GLOBAL DocEntryDelHC,DocEntryCopyHC,DocInsEntryHC
GLOBAL DocUndoDelHC,DocUndoCntSetHC
EXTERN DocUndoDelCpp,_Z13DocUndoCntSetR4CDoc
EXTERN DocEntryDelCpp,DocEntryCopyCpp,DocInsEntryCpp

HOLYC_COMMAND DocEntryDelHC,DocEntryDelCpp,2,0,HC_CALL_USER
HOLYC_COMMAND DocUndoDelHC,DocUndoDelCpp,2,0,HC_CALL_USER
HOLYC_CPP DocUndoCntSetHC,_Z13DocUndoCntSetR4CDoc,1
HOLYC_COMMAND DocEntryCopyHC,DocEntryCopyCpp,2,0,HC_CALL_USER
HOLYC_COMMAND DocInsEntryHC,DocInsEntryCpp,2,0,HC_CALL_USER
%endif

SECTION .note.GNU-stack noalloc noexec nowrite progbits
