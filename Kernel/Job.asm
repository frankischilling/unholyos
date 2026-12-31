%include "Kernel/KernelA.inc"

; HolyC entry points for Terry A. Davis's Kernel/Job.HC.
SECTION .text
BITS 64

HC_KERNEL_FRAMES EXTERN
GLOBAL JobDelHC
EXTERN _FREE
%define CJob_AUX_STR 0x40
; JobDelCpp has two fixed-argument calls. Keep both return sites in
; JobDel, even when the first pointer is null and a heap hook is active.
JobDelHC:
	HC_FRAME_ENTER
	MOV	RAX,[RBP+16]
	TEST	RAX,RAX
	JZ	.done
	PUSH	RAX
	PUSH	QWORD [RAX+CJob_AUX_STR]
	CALL	_FREE
	CALL	_FREE
.done:	HC_FRAME_LEAVE
	RET	8
.end:
GLOBAL JobQueDelHC
EXTERN JobQueDelGuest
HOLYC_COMMAND JobQueDelHC,JobQueDelGuest,1,0,HC_CALL_USER
GLOBAL JobCtrlInitHC
EXTERN JobCtrlInit
HOLYC_CPP JobCtrlInitHC,JobCtrlInit,1
GLOBAL TaskRstAwaitingMsgHC
EXTERN TaskRstAwaitingMsgCpp
HOLYC_CPP TaskRstAwaitingMsgHC,TaskRstAwaitingMsgCpp,1
GLOBAL TaskExeHC
EXTERN TaskExeGuest
HOLYC_COMMAND TaskExeHC,TaskExeGuest,4,0,HC_CALL_USER
GLOBAL TaskTextHC
EXTERN TaskTextGuest
HOLYC_COMMAND TaskTextHC,TaskTextGuest,4,0,HC_CALL_USER
GLOBAL TaskMsgHC
EXTERN TaskMsgGuest
HOLYC_COMMAND TaskMsgHC,TaskMsgGuest,6,0,HC_CALL_USER
GLOBAL JobResScanHC
EXTERN JobResScanCpp
HOLYC_CPP JobResScanHC,JobResScanCpp,2
GLOBAL JobResGetHC
EXTERN JobResGetCpp
HOLYC_CPP JobResGetHC,JobResGetCpp,1
GLOBAL TaskWaitHC
EXTERN TaskWaitCpp
HOLYC_CPP TaskWaitHC,TaskWaitCpp,2
GLOBAL PostMsgHC
EXTERN PostMsgGuest
HOLYC_COMMAND PostMsgHC,PostMsgGuest,5,0,HC_CALL_USER
GLOBAL PostMsgWaitHC
; Forward the original HolyC arguments directly to PostMsg and TaskWait.
PostMsgWaitHC:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	QWORD [RBP+48]
	PUSH	QWORD [RBP+40]
	PUSH	QWORD [RBP+32]
	PUSH	QWORD [RBP+24]
	PUSH	QWORD [RBP+16]
	CALL	PostMsgHC
	PUSH	BYTE 0
	PUSH	QWORD [RBP+16]
	CALL	TaskWaitHC
	POP	RBP
	RET	40
.end:

GLOBAL MsgHC
MsgHC:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	QWORD [RBP+40]
	PUSH	QWORD [RBP+32]
	PUSH	QWORD [RBP+24]
	PUSH	QWORD [RBP+16]
	PUSH	QWORD [FS:0]
	CALL	PostMsgHC
	POP	RBP
	RET	32
.end:
GLOBAL JobRunOneHC
EXTERN JobRunOne
HOLYC_CPP JobRunOneHC,JobRunOne,2
GLOBAL JobsHndlrHC
EXTERN JobsHndlrCpp
HOLYC_CPP JobsHndlrHC,JobsHndlrCpp,2
GLOBAL PopUpHC
EXTERN PopUpGuest
HOLYC_CPP PopUpHC,PopUpGuest,3
GLOBAL PopUpPrintHC
EXTERN PopUpPrintGuest
HOLYC_PRINT PopUpPrintHC,PopUpPrintGuest,1
GLOBAL AdamHC
EXTERN AdamGuest
HOLYC_PRINT AdamHC,AdamGuest,1
GLOBAL AdamLogHC
EXTERN AdamLogCpp
HOLYC_PRINT AdamLogHC,AdamLogCpp,1
GLOBAL AdamErrHC
EXTERN AdamErrCpp
HOLYC_PRINT AdamErrHC,AdamErrCpp,1
GLOBAL XTalkHC
EXTERN XTalkGuest
HOLYC_PRINT XTalkHC,XTalkGuest,2,HC_PRINT_FRAME,HC_CALL_PRINT_HEAP
GLOBAL XTalkWaitHC
EXTERN XTalkWaitGuest
HOLYC_PRINT XTalkWaitHC,XTalkWaitGuest,2,HC_PRINT_FRAME,HC_CALL_PRINT_HEAP
GLOBAL InStrHC
EXTERN InStrCpp
HOLYC_PRINT InStrHC,InStrCpp,1
GLOBAL InFileHC
EXTERN InFileCpp
HOLYC_CPP InFileHC,InFileCpp,1
GLOBAL InHC
EXTERN InCpp
HOLYC_PRINT InHC,InCpp,1
GLOBAL XTalkStrHC
EXTERN XTalkStrGuest
HOLYC_PRINT XTalkStrHC,XTalkStrGuest,2,HC_PRINT_FRAME,HC_CALL_USER
GLOBAL XTalkStrWaitHC
EXTERN XTalkStrWaitGuest
HOLYC_PRINT XTalkStrWaitHC,XTalkStrWaitGuest,2,HC_PRINT_FRAME,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
