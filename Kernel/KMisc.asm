%include "Kernel/KernelA.inc"

GLOBAL SleepUntilHC,SleepUntilCpp
GLOBAL IntCore0TimerHndlrHC
EXTERN IntCore0TimerHndlr
GLOBAL ProgressBarsRstHC
GLOBAL Freq2OnaTrunc
EXTERN _YIELD,_CALLEXTSTR,_MEMSET_I64,SYS_PROGRESSES

SECTION .text
BITS 64
HC_KERNEL_FRAMES EXTERN

HOLYC_CPP IntCore0TimerHndlrHC,IntCore0TimerHndlr,1

; Keep the product in x87 precision until the integer argument to ClampI64.
Freq2OnaTrunc:
	PUSH	RDI
	FLD	QWORD [RSP]
	FIMUL	DWORD [REL semitones_per_octave]
	FISTTP	QWORD [RSP]
	POP	RAX
	RET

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
semitones_per_octave: DD 12
progress_bars_reg_tf: DB "ProgressBarsRegTf",0
