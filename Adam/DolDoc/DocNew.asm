%include "Kernel/KernelA.inc"

SECTION .text
BITS 64

%ifdef DOCNEW_KERNEL
GLOBAL DocLockHC,DocUnlockHC,IsEditableTextHC,DocEntryNewBaseHC,DocEntryNewTagHC
GLOBAL DocEntrySizeHC,DocRemSoftNewLinesHC,DocRstHC,DocDelHC,DocSizeHC,DocNewHC
EXTERN DocLockCpp,DocUnlockCpp,IsEditableTextCpp
EXTERN DocEntryNewBaseCpp,DocEntryNewTagCpp
EXTERN DocEntrySizeCpp,DocRemSoftNewLinesCpp,DocRstCpp,DocDelCpp,DocSizeCpp,DocNewCpp

HC_KERNEL_FRAMES EXTERN
HOLYC_CPP DocLockHC,DocLockCpp,1
HOLYC_CPP DocUnlockHC,DocUnlockCpp,1
HOLYC_CPP IsEditableTextHC,IsEditableTextCpp,1,1
HOLYC_COMMAND DocEntryNewBaseHC,DocEntryNewBaseCpp,6,0,HC_CALL_USER
HOLYC_COMMAND DocEntryNewTagHC,DocEntryNewTagCpp,3,0,HC_CALL_USER
HOLYC_CPP DocEntrySizeHC,DocEntrySizeCpp,2
HOLYC_CPP DocRemSoftNewLinesHC,DocRemSoftNewLinesCpp,2
HOLYC_CPP DocRstHC,DocRstCpp,2
HOLYC_CPP DocDelHC,DocDelCpp,1
HOLYC_CPP DocSizeHC,DocSizeCpp,1
HOLYC_CPP DocNewHC,DocNewCpp,2
%undef HC_SHARED_RETURNS
%else
GLOBAL DocEntryDelHC,DocEntryCopyHC,DocInsEntryHC
GLOBAL DocUndoDelHC,DocUndoCntSetHC
EXTERN _Z10DocUndoDelP8CDocUndo,_Z13DocUndoCntSetR4CDoc
EXTERN _Z11DocEntryDelR4CDocR13CDocEntryBase
EXTERN _Z12DocEntryCopyR4CDocRK13CDocEntryBase
EXTERN _Z11DocInsEntryR4CDocR13CDocEntryBase

HOLYC_CPP DocEntryDelHC,_Z11DocEntryDelR4CDocR13CDocEntryBase,2
DocUndoDelHC:
	HC_FRAME_ENTER
	MOV	RDI,[RBP+24]	; DocNew.HC leaves the first CDoc * unnamed.
	HC_FRAME_CALL _Z10DocUndoDelP8CDocUndo
	RET	16
HOLYC_CPP DocUndoCntSetHC,_Z13DocUndoCntSetR4CDoc,1
HOLYC_CPP DocEntryCopyHC,_Z12DocEntryCopyR4CDocRK13CDocEntryBase,2
HOLYC_CPP DocInsEntryHC,_Z11DocInsEntryR4CDocR13CDocEntryBase,2
%endif

SECTION .note.GNU-stack noalloc noexec nowrite progbits
