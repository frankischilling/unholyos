%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
%ifdef DOCFILE_KERNEL
GLOBAL DocLoadHC,DocLoadReadHC,DocSaveHC,DocWriteHC
GLOBAL DocReadHC,DocReadHomeHC,DocTypeHC,TypeHC
GLOBAL DocInsDocHC
EXTERN DocLoadGuestCpp,DocLoadReadCpp,DocSaveFrameCpp,DocWriteGuestCpp
EXTERN DocReadFrameCpp,DocReadHomeCpp,DocTypeCpp,TypeCpp
EXTERN DocInsDocFrameCpp

HC_KERNEL_FRAMES EXTERN
; Direct heap calls in DocLoad and DocRead can run a user hook.
HOLYC_COMMAND DocLoadHC,DocLoadGuestCpp,3,0,HC_CALL_USER
HOLYC_COMMAND DocLoadReadHC,DocLoadReadCpp,4,0,HC_CALL_USER,DocLoadHC
HOLYC_COMMAND DocSaveHC,DocSaveFrameCpp,2,0,HC_CALL_USER
HOLYC_COMMAND DocWriteHC,DocWriteGuestCpp,2,0,HC_CALL_USER
HOLYC_COMMAND DocReadHC,DocReadFrameCpp,2,0,HC_CALL_USER
; Home overlays read the DVD source and retain a different save path.
HOLYC_COMMAND DocReadHomeHC,DocReadHomeCpp,3,0,HC_CALL_USER,DocReadHC
HOLYC_COMMAND DocInsDocHC,DocInsDocFrameCpp,2,0,HC_CALL_USER
HOLYC_COMMAND DocTypeHC,DocTypeCpp,3,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND TypeHC,TypeCpp,2
%undef HC_SHARED_RETURNS
%else
GLOBAL StreamDocHC,DocLineReadHC,DocLineWriteHC
GLOBAL DocCaptureUndoHC,DocUndoRestoreHC
EXTERN StreamDocCpp,DocLineReadCpp,DocLineWriteCpp
EXTERN DocReadHC,_MALLOC,_FREE
EXTERN _Z14DocCaptureUndoR4CDocb9CExeFrame,_Z14DocUndoRestoreR4CDoc9CExeFrame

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
	MOV	RCX,RBP
	LEA	R8,[REL .execute]
	CALL	%1
	HC_FRAME_LEAVE
	RET	24
%endmacro
DocLineReadHC:
	DOC_LINE DocLineReadCpp
	HC_COMMAND_EXECUTE
DocLineWriteHC:
	DOC_LINE DocLineWriteCpp
	HC_COMMAND_EXECUTE HC_CALL_PRINT_HEAP

HOLYC_COMMAND DocCaptureUndoHC,_Z14DocCaptureUndoR4CDocb9CExeFrame,2,1
HOLYC_COMMAND DocUndoRestoreHC,_Z14DocUndoRestoreR4CDoc9CExeFrame,1
SPRITE_DRAW_IMPORT StreamDocLock,DocLockHC,1
SPRITE_DRAW_IMPORT StreamDocUnlock,DocUnlockHC,1
%endif

SECTION .note.GNU-stack noalloc noexec nowrite progbits
