%include "Kernel/KernelA.inc"

GLOBAL _HI_CALL,_HI_MEMCPY,BootRAMHC,HiCallCpp,HiMemCpyCpp
EXTERN BootRAMCpp

SECTION .text
BITS 64

_HI_CALL:
	PUSH	RBP
	MOV	RBP,RSP
	MOV	RAX,[RBP+16]
	TEST	RAX,RAX
	JZ	.done
	CALL	RAX
.done:
	POP	RBP
	RET	8

_HI_MEMCPY:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RSI
	PUSH	RDI
	CLD
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RCX,[RBP+32]
	REP MOVSB
	MOV	RAX,RDI
	POP	RDI
	POP	RSI
	POP	RBP
	RET	24

; Native BootRAM uses the System V argument registers.
HiCallCpp:
	MOV	RAX,RDI
	TEST	RAX,RAX
	JZ	.done
	JMP	RAX
.done:
	RET

HiMemCpyCpp:
	CLD
	MOV	RCX,RDX
	REP MOVSB
	MOV	RAX,RDI
	RET

HOLYC_CPP BootRAMHC,BootRAMCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
