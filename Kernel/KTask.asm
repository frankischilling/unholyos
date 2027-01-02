%include "Kernel/KernelA.inc"

; Based on Terry A. Davis's public-domain Kernel/KTask.HC.
GLOBAL ExitHC,__exit_asm_end,CallStkGrowHC
GLOBAL Exit:function (Exit.end-Exit)
EXTERN ExitCpp,CallerHC,AdamLogHC,TaskExit,sys_focus_task,sys_semas,SYS_STAFF_MODE_FLAG
EXTERN _FREE,ThrowHC

SECTION .text
BITS 64

%define STK_THRESHOLD  16
%define STK_SIZE       24
%define STK_FUN        32
%define STK_ARGC       40
%define STK_ARGV       48
%define STK_NEW        -40
%define STK_RETURN_RSP -48
%define STK_RESULT     -56
%define STK_PREV       -64

ExitHC:
	PUSHFQ
	MOV	RAX,[FS:0]
	CMP	RAX,[REL sys_focus_task]
	JNE	.exit
	MOV	RAX,[REL sys_semas]
	TEST	BYTE [RAX+SEMA_DBG_MODE*DFT_CACHE_LINE_WIDTH],1
	JZ	.exit
	POPFQ
	HC_FRAME_ENTER
	HC_FRAME_CALL ExitCpp
	RET

.exit:
	POPFQ
Exit:
	; KTask.HC saves both RSP and RBP in the Exit frame. A task-end
	; callback resumes on this stack, even when staff logging is off.
	PUSH	RBP
	MOV	RBP,RSP
	PUSHFQ
	CMP	BYTE [REL SYS_STAFF_MODE_FLAG],0
	JE	TaskExit
	CLD
	; Exit passes eight addresses to AdamLog's six-field format.
%assign exit_depth 7
%rep 8
	PUSH	QWORD exit_depth
	CALL	CallerHC
	PUSH	RAX
%assign exit_depth exit_depth-1
%endrep
%undef exit_depth
	PUSH	QWORD 8
	LEA	RAX,[REL .format]
	PUSH	RAX
	CALL	AdamLogHC
	ADD	RSP,10*8
	JMP	TaskExit
.format:
	DB	"%p:%p:%p:%p:%p:%p",10,0
.end:
__exit_asm_end:
CallStkGrowHC:
	PUSH	RBP
	MOV	RBP,RSP
	MOV	RAX,[FS:0]
	MOV	RAX,[RAX+CTask_STK]
	; UnusedStk samples 112 bytes below CallStkGrow's frame pointer in
	; the pinned kernel, including both frames and the saved flags.
	LEA	RCX,[RBP-112]
	SUB	RCX,RAX
	SUB	RCX,CTaskStk_BASE
	CMP	RCX,[RBP+STK_THRESHOLD]
	JL	.grow

	LEAVE
	POP	RAX
	ADD	RSP,16
	POP	RBX
	ADD	RSP,8
	PUSH	RAX
	JMP	RBX

.grow:
	PUSH	RSI
	PUSH	RDI
	PUSH	R10
	PUSH	R11
	SUB	RSP,32
	PUSH	QWORD [FS:0]
	PUSH	QWORD [RBP+STK_SIZE]
	CALL	TaskStkNewHC
	MOV	RDX,[RAX+CTaskStk_SIZE]
	SHR	RDX,3
	CMP	RDX,[RBP+STK_ARGC]
	JBE	.full
	MOV	[RBP+STK_NEW],RAX

	MOV	RCX,[RBP+STK_ARGC]
	LEA	RSI,[RBP+STK_ARGV]
	LEA	RDX,[RSI+RCX*8]
	MOV	[RBP+STK_RETURN_RSP],RDX
	MOV	RDX,[RAX+CTaskStk_SIZE]
	LEA	RDI,[RAX+RDX+CTaskStk_BASE]
	LEA	RDX,[RCX*8]
	SUB	RDI,RDX
	MOV	RDX,RDI
	REP MOVSQ

	MOV	RSI,[RBP-8]
	MOV	RDI,[RBP-16]
	MOV	R10,[RBP-24]
	MOV	R11,[RBP-32]

	; Publish the new stack and switch RSP with interrupts disabled.
	PUSHFQ
	POP	R8
	CLI
	MOV	RAX,[FS:0]
	MOV	RCX,[RAX+CTask_STK]
	MOV	[RBP+STK_PREV],RCX
	MOV	[RCX+CTaskStk_PTR],RSP
	MOV	RBX,[RBP+STK_NEW]
	MOV	[RBX+CTaskStk_NEXT],RCX
	MOV	[RAX+CTask_STK],RBX
	MOV	RSP,RDX
	PUSH	R8
	POPFQ

	CALL	QWORD [RBP+STK_FUN]
	MOV	[RBP+STK_RESULT],RAX

	PUSHFQ
	POP	RDX
	CLI
	MOV	RAX,[FS:0]
	MOV	RCX,[RBP+STK_PREV]
	MOV	[RAX+CTask_STK],RCX
	LEA	RSP,[RBP+STK_PREV]
	PUSH	RDX
	POPFQ

	PUSH	QWORD [RBP+STK_NEW]
	CALL	_FREE
	MOV	RSI,[RBP-8]
	MOV	RDI,[RBP-16]
	MOV	R10,[RBP-24]
	MOV	R11,[RBP-32]
	MOV	RDX,[RBP+STK_RETURN_RSP]
	MOV	RBX,[RBP+8]
	MOV	RAX,[RBP+STK_RESULT]
	MOV	RBP,[RBP]
	MOV	RSP,RDX
	JMP	RBX

.full:
	; Leave room for the return address after copying the arguments.
	PUSH	RAX
	CALL	_FREE
	PUSH	0
	MOV	RAX,'OutMem'
	PUSH	RAX
	CALL	ThrowHC
	UD2

GLOBAL TaskValidateHC,TaskValidateCpp
; KTask.HC checks 0 < task <= I32_MAX before the first load.
; Subtracting one puts NULL and all out-of-range pointers above the limit.
%macro TASK_VALIDATE 1
	XOR	EAX,EAX
	LEA	RCX,[%1-1]
	CMP	RCX,0x7FFFFFFE
	JA	%%done
	CMP	[%1],%1
	JNE	%%done
	CMP	DWORD [%1+CTask_SIGNATURE],'TskS'
	SETE	AL
%%done:
%endmacro

TaskValidateHC:
	PUSH	RBP
	MOV	RBP,RSP
	MOV	RDX,[RBP+16]
	TASK_VALIDATE RDX
	POP	RBP
	RET	8

TaskValidateCpp:
	TASK_VALIDATE RDI
	RET
HC_KERNEL_FRAMES EXTERN
GLOBAL BirthWaitHC
EXTERN BirthWaitCpp
HOLYC_CPP BirthWaitHC,BirthWaitCpp,2
GLOBAL DeathWaitHC
EXTERN DeathWaitGuest
HOLYC_COMMAND DeathWaitHC,DeathWaitGuest,2,0,HC_CALL_PRINT_HEAP
GLOBAL KillHC
EXTERN KillCpp
HOLYC_CPP KillHC,KillCpp,3
GLOBAL SuspendHC
EXTERN SuspendCpp
HOLYC_CPP SuspendHC,SuspendCpp,2
GLOBAL IsSuspendedHC
EXTERN IsSuspendedCpp
HOLYC_CPP IsSuspendedHC,IsSuspendedCpp,1
GLOBAL TaskStkNewHC
EXTERN TaskStkNewGuest
HOLYC_COMMAND TaskStkNewHC,TaskStkNewGuest,2,0,HC_CALL_USER
GLOBAL TaskInit,TaskInitBoot
EXTERN TaskInitGuest,TaskInitBootCpp
HOLYC_COMMAND TaskInit,TaskInitGuest,2,0,HC_CALL_USER
HOLYC_CPP TaskInitBoot,TaskInitBootCpp,2
GLOBAL SpawnHC:function (SpawnHC.end-SpawnHC)
EXTERN Spawn
HOLYC_CPP SpawnHC,Spawn,7,0,HC_TASK_ARGS,HC_CALL_USER
SpawnHC.end:
GLOBAL TaskDerivedValsUpdateHC
EXTERN TaskDerivedValsUpdate
HOLYC_COMMAND TaskDerivedValsUpdateHC,TaskDerivedValsUpdate,2,0,HC_CALL_USER
; The one-argument SysV entry has no retained context or callback.
; Leave the caller of ExeCmdLine on the stack for KExcept.
GLOBAL ExeCmdLineCpp:function (ExeCmdLineCpp.end-ExeCmdLineCpp)
EXTERN ExeCmdLineRetainedCpp
ExeCmdLineCpp:
	XOR	ESI,ESI
	XOR	EDX,EDX
	XOR	ECX,ECX
	JMP	ExeCmdLineRetainedCpp
.end:
GLOBAL ExeCmdLineHC:function (__exe_cmd_line_asm_end-ExeCmdLineHC)
ExeCmdLineHC:
	HC_FRAME_SETUP 1
	XOR	ESI,ESI
	XOR	EDX,EDX
	MOV	RCX,RBP
	CALL	ExeCmdLineRetainedCpp
	JMP	HC_RETURN_1

; KTask.HC calls Call(machine_code). Keep the stack argument and
; the caller's CCmpCtrl visible to both Caller and the debugger.
GLOBAL ExeCmdLineCall
EXTERN _CALL
ExeCmdLineCall:
	HC_CALL_CODE
GLOBAL ExeCmdLineHeap
ExeCmdLineHeap:
	HC_COMMAND_EXECUTE HC_CALL_USER
; Keep the late-bound LexStmt2Bin call inside the ExeCmdLine address range.
GLOBAL ExeCmdLineLex,__exe_cmd_line_asm_end
CALL_HOLYC_CALLBACK ExeCmdLineLex,3,R8
__exe_cmd_line_asm_end:
GLOBAL SrvTaskContHC
EXTERN SrvTaskContCpp
HOLYC_CPP SrvTaskContHC,SrvTaskContCpp,0
GLOBAL UserTaskContHC
EXTERN UserTaskContCpp
HOLYC_COMMAND UserTaskContHC,UserTaskContCpp,0,0,HC_CALL_USER
; KernelC.HH exposes the command loops without arguments. Their task
; entry points consume the dummy argument pushed by Spawn.
GLOBAL SrvCmdLineHC
EXTERN SrvCmdLineCpp
HOLYC_CPP SrvCmdLineHC,SrvCmdLineCpp,1
GLOBAL UserCmdLineHC
EXTERN UserCmdLineCpp
UserCmdLineHC:
	HC_FRAME_SETUP 1
	CALL	UserCmdLineCpp
	TEST	AL,AL
	JZ	.done
	CALL	UserTaskContHC
.done:
	JMP	HC_RETURN_1
GLOBAL UserHC
EXTERN UserCpp
HOLYC_PRINT UserHC,UserCpp,1,HC_PRINT_FRAME,HC_CALL_PRINT_HEAP

GLOBAL TaskDelHC
EXTERN TaskDelGuest
HOLYC_COMMAND TaskDelHC,TaskDelGuest,1,0,HC_CALL_USER
GLOBAL TaskEndHC
EXTERN TaskEnd
HOLYC_COMMAND TaskEndHC,TaskEnd,0,0,HC_CALL_USER
GLOBAL TaskKillDyingHC
EXTERN TaskKillDyingGuest
HOLYC_COMMAND TaskKillDyingHC,TaskKillDyingGuest,0,0,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
