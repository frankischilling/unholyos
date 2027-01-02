%include "Kernel/KernelA.inc"

BITS 64
SECTION .text

GLOBAL TSSSizeGuestHC
EXTERN TSSSizeCpp
HOLYC_CPP TSSSizeGuestHC,TSSSizeCpp,1

GLOBAL PenBrushesSizeGuestHC
EXTERN PenBrushesSizeCpp
HOLYC_CPP PenBrushesSizeGuestHC,PenBrushesSizeCpp,0

GLOBAL ScrnZoomTablesSizeGuestHC
EXTERN ScrnZoomTablesSizeCpp
HOLYC_CPP ScrnZoomTablesSizeGuestHC,ScrnZoomTablesSizeCpp,0

GLOBAL TaskStkSizeGuestHC
EXTERN TaskStkSizeCpp
HOLYC_CPP TaskStkSizeGuestHC,TaskStkSizeCpp,1

GLOBAL TaskQueSizeGuestHC
EXTERN TaskQueSizeCpp
HOLYC_CPP TaskQueSizeGuestHC,TaskQueSizeCpp,1

GLOBAL BlkDevsSizeGuestHC
EXTERN BlkDevsSizeCpp
HOLYC_COMMAND BlkDevsSizeGuestHC,BlkDevsSizeCpp,0,0,HC_CALL_PRINT

GLOBAL DrvsSizeGuestHC
EXTERN DrvsSizeCpp
HOLYC_CPP DrvsSizeGuestHC,DrvsSizeCpp,0

GLOBAL MemRepTaskGuestHC
EXTERN MemRepTaskCpp,TaskValidateHC

; Reject a stale task before entering the report or changing its RSP.
%macro MEM_REP_CHECK 0
	CMP	BYTE [RSP+16],0
	JNE	%%report
	PUSH	QWORD [RSP+8]
	CALL	TaskValidateHC
	TEST	RAX,RAX
	JNZ	%%report
	RET	16
%%report:
%endmacro
HOLYC_COMMAND MemRepTaskGuestHC,MemRepTaskCpp,2,1,HC_CALL_PRINT|HC_CALL_CHECK,MEM_REP_CHECK

; CallExtStr takes a variadic list and calls a HolyC function that can
; use RBX. Keep its return address and frame inside MemRepTask.
GLOBAL MemRepTaskGuestHC.auto_complete
EXTERN _CALLEXTSTR
.auto_complete:
	HC_INVOKE_SAVE_REGS HC_CALL_USER
	PUSH	BYTE 0
	PUSH	RDI
	CALL	_CALLEXTSTR
	ADD	RSP,16
	HC_INVOKE_POP HC_CALL_USER

GLOBAL MemRepGuestHC
EXTERN MemRepCpp
HOLYC_COMMAND MemRepGuestHC,MemRepCpp,0,0,HC_CALL_PRINT

SECTION .note.GNU-stack noalloc noexec nowrite progbits
