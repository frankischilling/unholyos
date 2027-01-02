%include "Kernel/KernelA.inc"

GLOBAL PortNopHC,EndianU16HC,EndianU32HC,EndianI64HC,BCntHC
EXTERN PortNopCpp,EndianU16Cpp,EndianU32Cpp,EndianI64Cpp,BCntCpp
GLOBAL SysTimerReadHC,HPETHC,TimeCalHC,tSHC,BlinkHC,BusyHC,SleepHC
EXTERN SysTimerRead,HPET,TimeCal,tSCpp,BlinkCpp,BusyCpp,SleepGuestCpp
GLOBAL SleepUntilHC
GLOBAL SleepUntilCpp:function (SleepUntilCpp.end-SleepUntilCpp)
GLOBAL IntCore0TimerHndlrHC
EXTERN IntCore0TimerHndlr
GLOBAL Ona2FreqHC,Freq2OnaHC,SndHC,ScrnCastHC,SndRstHC,BeepHC
EXTERN Ona2FreqCpp,Freq2OnaCpp,SndGuestCpp,ScrnCastCpp,SndRstGuestCpp,BeepGuestCpp
GLOBAL MuteHC,IsMuteHC,SilentHC,IsSilentHC,SysDbgHC,IsSysDbgHC
EXTERN MuteGuestCpp,IsMuteCpp,SilentCpp,IsSilentCpp,SysDbgCpp,IsSysDbgCpp
GLOBAL RawHC,IsRawHC,SingleUserHC,IsSingleUserHC,DbgModeHC,IsDbgModeHC
EXTERN RawCpp,IsRawCpp,SingleUserCpp,IsSingleUserCpp,DbgModeCpp,IsDbgModeCpp
GLOBAL ProgressBarsRstHC
GLOBAL Freq2OnaTrunc:function (Freq2OnaTrunc.end-Freq2OnaTrunc)
EXTERN _YIELD,_CALLEXTSTR,_MEMSET_I64,SYS_PROGRESSES

SECTION .text
BITS 64
HC_KERNEL_FRAMES EXTERN

HOLYC_CPP PortNopHC,PortNopCpp,0
HOLYC_CPP EndianU16HC,EndianU16Cpp,1
HOLYC_CPP EndianU32HC,EndianU32Cpp,1
HOLYC_CPP EndianI64HC,EndianI64Cpp,1
HOLYC_CPP BCntHC,BCntCpp,1
HOLYC_CPP IntCore0TimerHndlrHC,IntCore0TimerHndlr,1
HOLYC_CPP SysTimerReadHC,SysTimerRead,0
HOLYC_CPP HPETHC,HPET,0
HOLYC_CPP TimeCalHC,TimeCal,0
HOLYC_CPP tSHC,tSCpp,0
HOLYC_CPP BlinkHC,BlinkCpp,1
HOLYC_CPP BusyHC,BusyCpp,1

; Keep the product in x87 precision until the integer argument to ClampI64.
Freq2OnaTrunc:
	PUSH	RDI
	FLD	QWORD [RSP]
	FIMUL	DWORD [REL semitones_per_octave]
	FISTTP	QWORD [RSP]
	POP	RAX
	RET
.end:

; SysV adapter for the sleep used by the window manager and music task.
SleepUntilCpp:
	PUSH	RDI
	CALL	SleepUntilHC
	RET
.end:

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

HOLYC_COMMAND SleepHC,SleepGuestCpp,1,0,HC_CALL_USER
HOLYC_CPP Ona2FreqHC,Ona2FreqCpp,1
HOLYC_CPP Freq2OnaHC,Freq2OnaCpp,1
HOLYC_COMMAND SndHC,SndGuestCpp,1,0,HC_CALL_USER
HOLYC_COMMAND ScrnCastHC,ScrnCastCpp,3,0,HC_CALL_USER
HOLYC_COMMAND SndRstHC,SndRstGuestCpp,0,0,HC_CALL_USER
HOLYC_COMMAND BeepHC,BeepGuestCpp,2,0,HC_CALL_USER
HOLYC_COMMAND MuteHC,MuteGuestCpp,1,0,HC_CALL_USER
HOLYC_CPP IsMuteHC,IsMuteCpp,0
HOLYC_CPP SilentHC,SilentCpp,1
HOLYC_CPP IsSilentHC,IsSilentCpp,0
HOLYC_CPP SysDbgHC,SysDbgCpp,1
HOLYC_CPP IsSysDbgHC,IsSysDbgCpp,0
HOLYC_CPP RawHC,RawCpp,1
HOLYC_CPP IsRawHC,IsRawCpp,0
HOLYC_CPP SingleUserHC,SingleUserCpp,1
HOLYC_CPP IsSingleUserHC,IsSingleUserCpp,0
HOLYC_CPP DbgModeHC,DbgModeCpp,1
HOLYC_CPP IsDbgModeHC,IsDbgModeCpp,0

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
