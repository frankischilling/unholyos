%include "Kernel/KernelA.inc"

GLOBAL FileGuard,FileGuard.release
EXTERN SysTryHC,SysUntryHC

SECTION .text
BITS 64

; RDI and RSI survive in the SysTry record. Release the owner's
; allocations on the throw stack. A handler can set catch_except to
; resume with a zero result. CExcept restores R12-R15 but omits RBX,
; which a SysV caller may still be using when we resume.
FileGuard:
	PUSH	RBX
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
	MOV	RBX,RAX
.done:
	CALL	SysUntryHC
	MOV	RAX,RBX
	POP	RBX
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
	XOR	EBX,EBX
	JMP	.done

SECTION .note.GNU-stack noalloc noexec nowrite progbits
