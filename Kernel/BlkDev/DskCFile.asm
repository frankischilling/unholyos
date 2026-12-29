%include "Kernel/KernelA.inc"

GLOBAL FileGuard
EXTERN SysTryHC,SysUntryCpp

SECTION .text
BITS 64

; RDI and RSI survive in the SysTry record. Release the owner's
; allocations on the throw stack without consuming the exception.
FileGuard:
	PUSH	R12
	PUSH	RCX
	PUSH	RDX
	LEA	RAX,[REL .accepted]
	PUSH	RAX
	LEA	RAX,[REL .release]
	PUSH	RAX
	CALL	SysTryHC
	POP	RDI
	POP	RAX
	CALL	RAX
	MOV	R12,RAX
.done:
	CALL	SysUntryCpp
	MOV	RAX,R12
	POP	R12
	RET
.release:
	PUSH	RBP
	MOV	RBP,RSP
	AND	RSP,-16
	CALL	RSI
	LEAVE
	RET
.accepted:
	ADD	RSP,16
	XOR	R12D,R12D
	JMP	.done

SECTION .note.GNU-stack noalloc noexec nowrite progbits
