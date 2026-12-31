%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL SysTryHC,ThrowHC,RaiseHolyC
GLOBAL TestExcept:function (TestExcept.end-TestExcept)
GLOBAL _TEST_EXCEPT,_TAKE_EXCEPT,_SAVE_EXCEPT_REGS
GLOBAL PutExceptHC,SysUntryHC,BreakHC,BreakLockHC,BreakUnlockHC
EXTERN PutExceptGuest,BreakGuest,BreakLockCpp,BreakUnlockGuest
GLOBAL CallHolyC0Checked,CallHolyC1Checked,CallHolyC2Checked,CallHolyC3Checked,CallHolyC4Checked
GLOBAL CallHolyC1ResultChecked
EXTERN SysTryCpp,SysUntryCpp,ThrowCpp,ThrowNativeCpp,CallHolyC0,CallHolyC1,CallHolyC2,CallHolyC3,CallHolyC4

SECTION .text
BITS 64

_TEST_EXCEPT:
	XOR	RAX,RAX
	MOV	RAX,[FS:RAX+CTask_LAST_EXCEPT]
	JMP	TestExcept.restore

_TAKE_EXCEPT:
	XOR	RAX,RAX
	MOV	RAX,[FS:RAX+CTask_LAST_EXCEPT]
	MOV	RSP,[RAX+CExcept_RSP]
	JMP	QWORD [RAX+CExcept_HNDLR_UNTRY]

_SAVE_EXCEPT_REGS:
	PUSH	RBP
	MOV	RBP,RSP
	MOV	RAX,[RBP+16]
	MOV	[RAX+CExcept_RSI],RSI
	MOV	[RAX+CExcept_RDI],RDI
	MOV	[RAX+CExcept_R10],R10
	MOV	[RAX+CExcept_R11],R11
	MOV	[RAX+CExcept_R12],R12
	MOV	[RAX+CExcept_R13],R13
	MOV	[RAX+CExcept_R14],R14
	MOV	[RAX+CExcept_R15],R15
	POP	RBP
	RET	8

HOLYC_COMMAND PutExceptHC,PutExceptGuest,1,0,HC_CALL_PRINT

STRUC CTryStk
.rbp:		RESQ	1
.ret_rip:	RESQ	1
.arg1:		RESQ	1
.arg2:		RESQ	1
ENDSTRUC
%if CTryStk_size!=32 || CTryStk.arg1!=16 || CTryStk.arg2!=24
%error Invalid SysTry stack frame
%endif

EXTERN _MALLOC,_FREE

; Allocate through the HolyC entry so a heap hook sees SysTry. Save
; directly into the new record before making it visible to throw.
SysTryHC:
	HC_FRAME_ENTER
	PUSH	RBX
	PUSH	BYTE 0
	PUSH	BYTE CExcept_SIZE
	CALL	_MALLOC
	POP	RBX
	MOV	RCX,[RBP+CTryStk.arg1]
	MOV	[RAX+CExcept_HNDLR_CATCH],RCX
	MOV	RCX,[RBP+CTryStk.arg2]
	MOV	[RAX+CExcept_HNDLR_UNTRY],RCX
	LEA	RCX,[RBP+CTryStk_size]
	MOV	[RAX+CExcept_RSP],RCX
	MOV	RCX,[RBP+CTryStk.rbp]
	MOV	[RAX+CExcept_RBP],RCX
	; V5.03 adds the field offset just before GetRFlags. Its
	; arithmetic flags are visible to both the body and the catch.
	MOV	RCX,RAX
	ADD	RCX,CExcept_RFLAGS
	PUSHFQ
	POP	QWORD [RCX]
	PUSH	RAX
	CALL	_SAVE_EXCEPT_REGS
	MOV	RDI,RAX
	AND	RSP,-16
	CALL	SysTryCpp
	JMP	HC_RETURN_2

SysUntryHC:
	HC_FRAME_SETUP 0
	CALL	SysUntryCpp
	TEST	RAX,RAX
	JZ	HC_RETURN_0
	PUSH	RBX
	PUSH	RAX
	CALL	_FREE
	POP	RBX
	JMP	HC_RETURN_0

ThrowHC:
	HC_FRAME_ARGS 2
	MOV	RDX,RBP
	CALL	ThrowCpp
	JMP	HC_RETURN_2
GLOBAL ThrowHC.execute
	HC_COMMAND_EXECUTE HC_CALL_PRINT_HEAP

; A declined catch returns on the throw stack. Free the old handler
; from the original HolyC frame before trying the next one.
GLOBAL ThrowFree:function (ThrowFree.end-ThrowFree)
ThrowFree:
	PUSH	RBP
	MOV	RBP,RDI
	PUSH	RBX
	PUSH	RSI
	CALL	_FREE
	POP	RBX
	POP	RBP
	RET
.end:

RaiseHolyC:
	PUSH	RBP
	MOV	RBP,RSP
	XOR	ESI,ESI
	MOV	RDX,RBP
	CALL	ThrowNativeCpp

TestExcept:
	; Run the HolyC catch on the throw stack and return here for its decision.
	PUSH	RBP
	PUSH	RBX
	PUSH	R12
	PUSH	R13
	PUSH	R14
	PUSH	R15
	MOV	RAX,RDI
	LEA	RDX,[REL .returned]
	PUSH	RDX
.restore:
	MOV	RBP,[RAX+CExcept_RBP]
	MOV	RSI,[RAX+CExcept_RSI]
	MOV	RDI,[RAX+CExcept_RDI]
	MOV	R10,[RAX+CExcept_R10]
	MOV	R11,[RAX+CExcept_R11]
	MOV	R12,[RAX+CExcept_R12]
	MOV	R13,[RAX+CExcept_R13]
	MOV	R14,[RAX+CExcept_R14]
	MOV	R15,[RAX+CExcept_R15]
	PUSH	QWORD [RAX+CExcept_RFLAGS]
	POPFQ
	JMP	QWORD [RAX+CExcept_HNDLR_CATCH]
.returned:
	MOV	RAX,[FS:0]
	CMP	BYTE [RAX+CTask_CATCH_EXCEPT],0
	JNE	TakeExcept
	CLD
	POP	R15
	POP	R14
	POP	R13
	POP	R12
	POP	RBX
	POP	RBP
	RET
.end:

STATIC TakeExcept:function (TakeExcept.end-TakeExcept)
TakeExcept:
	; The compiler's untry label frees the accepted frame on the saved stack.
	MOV	RAX,[RAX+CTask_LAST_EXCEPT]
	MOV	RSP,[RAX+CExcept_RSP]
	JMP	QWORD [RAX+CExcept_HNDLR_UNTRY]
.end:

HOLYC_COMMAND BreakHC,BreakGuest,0,0,HC_CALL_USER
HOLYC_CPP BreakLockHC,BreakLockCpp,1,1
HOLYC_COMMAND BreakUnlockHC,BreakUnlockGuest,1,1,HC_CALL_USER

%macro CALL_HOLYC_CHECKED 3-4 0
%1:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RBX
	PUSH	R12
	PUSH	R13
	PUSH	R14
	PUSH	R15
	SUB	RSP,8
	MOV	R12,RDI
	MOV	R13,RSI
%if %3 >= 2
	MOV	R14,RDX
%endif
%if %4
	MOV	RBX,RDX
%elif %3 = 2
	MOV	RBX,RCX
%elif %3 = 3
	MOV	R15,RCX
	MOV	RBX,R8
%elif %3 = 4
	MOV	R15,RCX
	MOV	[RBP-48],R8
	MOV	RBX,R9
%endif
	LEA	RAX,[REL .accepted]
	PUSH	RAX
	LEA	RAX,[REL .catch]
	PUSH	RAX
	CALL	SysTryHC
	MOV	RDI,R12
%if %3 >= 1
	MOV	RSI,R13
%endif
%if %3 >= 2
	MOV	RDX,R14
%endif
%if %3 >= 3
	MOV	RCX,R15
%endif
%if %3 = 4
	MOV	R8,[RBP-48]
%endif
	CALL	%2
%if %3 = 0
	MOV	[R13],RAX
%elif %3 >= 2 || %4
	MOV	[RBX],RAX
%endif
	MOV	R12D,1
	JMP	.cleanup
.catch:
	MOV	RAX,[FS:0]
	MOV	BYTE [RAX+CTask_CATCH_EXCEPT],1
	RET
.accepted:
	CLD
	XOR	R12D,R12D
.cleanup:
	CALL	SysUntryHC
	MOV	EAX,R12D
	ADD	RSP,8
	POP	R15
	POP	R14
	POP	R13
	POP	R12
	POP	RBX
	POP	RBP
	RET
%endmacro

CALL_HOLYC_CHECKED CallHolyC0Checked,CallHolyC0,0
CALL_HOLYC_CHECKED CallHolyC1Checked,CallHolyC1,1
CALL_HOLYC_CHECKED CallHolyC1ResultChecked,CallHolyC1,1,1
CALL_HOLYC_CHECKED CallHolyC2Checked,CallHolyC2,2
CALL_HOLYC_CHECKED CallHolyC3Checked,CallHolyC3,3
CALL_HOLYC_CHECKED CallHolyC4Checked,CallHolyC4,4

SECTION .note.GNU-stack noalloc noexec nowrite progbits
