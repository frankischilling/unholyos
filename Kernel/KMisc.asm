%include "Kernel/KernelA.inc"

GLOBAL SleepUntilHC,SleepUntilCpp
GLOBAL ProgressBarsRstHC
EXTERN _YIELD,_CALLEXTSTR,_MEMSET_I64,SYS_PROGRESSES

SECTION .text
BITS 64

; SysV adapter for the sleep used by the window manager and music task.
SleepUntilCpp:
	PUSH	RDI
	CALL	SleepUntilHC
	RET

; Kernel/KMisc.HC::SleepUntil keeps a frame while the task is asleep.
SleepUntilHC:
	PUSH	RBP
	MOV	RBP,RSP
	MOV	RAX,[FS:0]
	MOV	RCX,[RBP+16]
	LOCK BTS DWORD [RAX+CTask_FLAGS],TASKf_IDLE
	SETC	DL
	MOV	[RAX+CTask_WAKE_JIFFY],RCX
	PUSH	RDX
	CALL	_YIELD
	POP	RDX
	MOV	RAX,[FS:0]
	TEST	DL,DL
	JZ	.clear_idle
	LOCK BTS DWORD [RAX+CTask_FLAGS],TASKf_IDLE
	JMP	.done
.clear_idle:
	LOCK BTR DWORD [RAX+CTask_FLAGS],TASKf_IDLE
.done:
	POP	RBP
	RET	8

; Keep both calls in the HolyC ABI.
ProgressBarsRstHC:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	QWORD [RBP+16]
	PUSH	1
	LEA	RAX,[REL progress_bars_reg_tf]
	PUSH	RAX
	CALL	_CALLEXTSTR
	PUSH	PROGRESS_BARS_NUM*CProgress_SIZE/8
	PUSH	0
	LEA	RAX,[REL SYS_PROGRESSES]
	PUSH	RAX
	CALL	_MEMSET_I64
	LEAVE
	RET	8

SECTION .rodata
progress_bars_reg_tf: DB "ProgressBarsRegTf",0
