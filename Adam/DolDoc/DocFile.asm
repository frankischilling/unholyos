%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
%ifdef DOCFILE_KERNEL
GLOBAL DocLoadHC,DocLoadReadHC,DocSaveHC,DocWriteHC
GLOBAL DocReadHC,DocTypeHC,TypeHC
GLOBAL DocInsDocHC
EXTERN DocLoadGuestCpp,DocLoadReadCpp,DocSaveCpp,DocWriteGuestCpp
EXTERN DocReadFrameCpp,DocTypeCpp,TypeCpp
EXTERN DocInsDocCpp

HC_KERNEL_FRAMES EXTERN
HOLYC_COMMAND DocLoadHC,DocLoadGuestCpp,3
HOLYC_COMMAND DocLoadReadHC,DocLoadReadCpp,4,0,0,DocLoadHC
HOLYC_CPP DocSaveHC,DocSaveCpp,2
HOLYC_CPP DocWriteHC,DocWriteGuestCpp,2
HOLYC_COMMAND DocReadHC,DocReadFrameCpp,2
HOLYC_CPP DocInsDocHC,DocInsDocCpp,2
HOLYC_COMMAND DocTypeHC,DocTypeCpp,3
HOLYC_COMMAND TypeHC,TypeCpp,2
%undef HC_SHARED_RETURNS
%else
GLOBAL StreamDocHC,DocLineReadHC,DocLineWriteHC
GLOBAL DocCaptureUndoHC,DocUndoRestoreHC
EXTERN StreamDocCpp,DocLineReadCpp,DocLineWriteCpp
EXTERN DocReadHC
EXTERN _Z14DocCaptureUndoR4CDocb,_Z14DocUndoRestoreR4CDoc

HOLYC_COMMAND StreamDocHC,StreamDocCpp,1,0,HC_CALL_PRINT

; Keep DocRead directly under each line operation for FileRead diagnostics.
%macro DOC_LINE 1
	HC_FRAME_SETUP 3
	PUSH	10	; DOCF_PLAIN_TEXT_TABS|DOCF_NO_CURSOR
	PUSH	RDI
	CALL	DocReadHC
	MOV	RDI,RAX
	MOV	RSI,[RBP+24]
	MOV	RDX,[RBP+32]
	CALL	%1
	HC_FRAME_LEAVE
	RET	24
%endmacro
DocLineReadHC:
	DOC_LINE DocLineReadCpp
DocLineWriteHC:
	DOC_LINE DocLineWriteCpp

HOLYC_CPP DocCaptureUndoHC,_Z14DocCaptureUndoR4CDocb,2,1
HOLYC_CPP DocUndoRestoreHC,_Z14DocUndoRestoreR4CDoc,1
SPRITE_DRAW_IMPORT StreamDocLock,DocLockHC,1
SPRITE_DRAW_IMPORT StreamDocUnlock,DocUnlockHC,1
SPRITE_DRAW_IMPORT DocLineTop,DocTopHC,1
%endif

SECTION .note.GNU-stack noalloc noexec nowrite progbits
