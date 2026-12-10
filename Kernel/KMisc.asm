%include "Kernel/KernelA.inc"

GLOBAL SleepUntilHC,SleepUntilCpp
EXTERN _YIELD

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
