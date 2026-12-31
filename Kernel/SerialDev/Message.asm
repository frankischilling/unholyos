%include "Kernel/KernelA.inc"

; HolyC entry points for Terry A. Davis's Kernel/SerialDev/Message.HC.
SECTION .text
BITS 64
HC_KERNEL_FRAMES EXTERN

GLOBAL InputFilterTaskHC
EXTERN InputFilterTaskCpp,SysTryHC,SysUntryHC
InputFilterTaskHC:
	HC_FRAME_SETUP 0
	MOV	RDI,RBP
	LEA	RSI,[REL .execute]
	CALL	InputFilterTaskCpp
	JMP	HC_RETURN_0
.execute:
	HC_INVOKE_SAVE_REGS HC_CALL_USER
	; Only ExePrint has arguments after the first. Protect that job
	; and let the filter release it even if its text throws.
	TEST	RCX,RCX
	JZ	.delete
	; SysTry saves the stack address. The nested call can overwrite
	; these four words, so the catch only discards them.
	PUSH	R8
	PUSH	RCX
	PUSH	RDI
	PUSH	RDX
	LEA	RAX,[REL .accepted]
	PUSH	RAX
	LEA	RAX,[REL .catch]
	PUSH	RAX
	CALL	SysTryHC
	POP	RDX
	POP	RDI
	POP	RCX
	POP	R8
	HC_INVOKE_PUSH HC_CALL_PRINT_HEAP
	CALL	RDX
	MOV	RSP,RBX
	JMP	.untry
.catch:
	MOV	RAX,[FS:0]
	MOV	BYTE [RAX+CTask_CATCH_EXCEPT],1
	RET
.accepted:
	CLD
	ADD	RSP,32
.untry:
	CALL	SysUntryHC
	JMP	HC_INVOKE_LEAVE
.delete:
	PUSH	RDI
	CALL	RDX
	JMP	HC_INVOKE_LEAVE

; ScanMsg can answer an empty poll with interrupts off on one CPU.
; Fall through to JobInput for any queued work or a parent's messages.
%define CTask_PARENT_TASK 0x78
%define CTask_SRV_CTRL 0x3D8
%define CTask_POPUP_TASK 0x450
%define CJobCtrl_FLAGS 0x20
EXTERN mp_cnt_initial,sys_winmgr_task
%macro SCAN_MSG_EMPTY 0
	MOV	RAX,[RSP+32]
	TEST	RAX,RAX
	JNZ	%%validate
	MOV	RAX,[FS:0]
	JMP	%%queue
%%validate:
	CMP	RAX,0x7FFFFFFF
	JA	%%normal
	CMP	[RAX],RAX
	JNE	%%normal
	CMP	DWORD [RAX+CTask_SIGNATURE],0x536B7354
	JNE	%%normal
%%queue:
	; The first read can only select the full routine. Repeat it under
	; CLI before returning zero so a pending key cannot be overlooked.
	LEA	RCX,[RAX+CTask_SRV_CTRL]
	CMP	[RCX],RCX
	JNE	%%normal
	PUSHFQ
	CLI
	CMP	QWORD [REL mp_cnt_initial],1
	JNE	%%slow
	CMP	QWORD [REL sys_winmgr_task],0
	JE	%%slow
	CMP	[RCX],RCX
	JNE	%%slow
	TEST	BYTE [RCX+CJobCtrl_FLAGS],1
	JNZ	%%slow
	MOV	RCX,[RAX+CTask_PARENT_TASK]
	TEST	RCX,RCX
	JZ	%%empty
	CMP	[RCX+CTask_POPUP_TASK],RAX
	JE	%%slow
%%empty:
	XOR	EAX,EAX
	MOV	RCX,[RSP+16]
	TEST	RCX,RCX
	JZ	%%second
	MOV	[RCX],RAX
%%second:
	MOV	RCX,[RSP+24]
	TEST	RCX,RCX
	JZ	%%done
	MOV	[RCX],RAX
%%done:
	POPFQ
	RET	32
%%slow:
	POPFQ
%%normal:
%endmacro

GLOBAL ScanMsgHC
EXTERN ScanMsgGuestCpp
HOLYC_COMMAND ScanMsgHC,ScanMsgGuestCpp,4,0,HC_CALL_CHECK|HC_CALL_USER,SCAN_MSG_EMPTY
GLOBAL FlushMsgsHC
EXTERN FlushMsgsGuestCpp
HOLYC_COMMAND FlushMsgsHC,FlushMsgsGuestCpp,1,0,HC_CALL_USER
GLOBAL GetMsgHC
EXTERN GetMsgGuestCpp
HOLYC_COMMAND GetMsgHC,GetMsgGuestCpp,4,0,HC_CALL_USER
GLOBAL ScanCharHC
EXTERN ScanCharGuestCpp
HOLYC_COMMAND ScanCharHC,ScanCharGuestCpp,0,0,HC_CALL_USER
GLOBAL ScanKeyHC
EXTERN ScanKeyGuestCpp
HOLYC_COMMAND ScanKeyHC,ScanKeyGuestCpp,3,0,HC_CALL_USER
GLOBAL GetKeyHC
EXTERN GetKeyGuestCpp
HOLYC_COMMAND GetKeyHC,GetKeyGuestCpp,3,0,HC_CALL_USER
GLOBAL GetCharHC
EXTERN GetCharGuestCpp
HOLYC_COMMAND GetCharHC,GetCharGuestCpp,3,0,HC_CALL_PRINT_HEAP
GLOBAL GetStrHC
EXTERN GetStrGuestCpp,PrintHC
GetStrHC:
	HC_FRAME_SETUP 3
	MOV	RCX,RBP
	LEA	R8,[REL .execute]
	CALL	GetStrGuestCpp
	JMP	HC_RETURN_3
.execute:
	; Only Print leaves its arguments here. A replacement fp_getstr2
	; can change RBX, so restore the stack through the callee's RET.
	LEA	RAX,[REL PrintHC]
	CMP	RDX,RAX
	JE	.print
	CALL	HC_INVOKE_USER
	CALL	RDX
	JMP	HC_INVOKE_LEAVE
.print:
	CALL	HC_INVOKE_PRINT
	CALL	RDX
	HC_INVOKE_POP HC_CALL_PRINT
GLOBAL GetSHC
EXTERN GetSGuestCpp
HOLYC_COMMAND GetSHC,GetSGuestCpp,3,0,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
