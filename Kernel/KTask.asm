%include "Kernel/KernelA.inc"

; Based on Terry A. Davis's public-domain Kernel/KTask.HC.
GLOBAL CallStkGrowHC
EXTERN TaskStkGrowAlloc,_Z4FreePv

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
	AND	RSP,-16
	MOV	RDI,[RBP+STK_SIZE]
	MOV	RSI,[RBP+STK_ARGC]
	CALL	TaskStkGrowAlloc
	LEA	RSP,[RBP+STK_PREV]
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
	MOV	RDI,[RBP+STK_NEW]
	MOV	RAX,[FS:0]
	MOV	RCX,[RBP+STK_PREV]
	MOV	[RAX+CTask_STK],RCX
	LEA	RSP,[RBP+STK_PREV]
	PUSH	RDX
	POPFQ

	AND	RSP,-16
	CALL	_Z4FreePv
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

SECTION .note.GNU-stack noalloc noexec nowrite progbits
