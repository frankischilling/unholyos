%include "Kernel/KernelA.inc"

GLOBAL BootRAMHC
GLOBAL _HI_CALL:function (_HI_CALL.end-_HI_CALL)
GLOBAL _HI_MEMCPY:function (_HI_MEMCPY.end-_HI_MEMCPY)
GLOBAL HiCallCpp:function (HiCallCpp.end-HiCallCpp)
GLOBAL HiMemCpyCpp:function (HiMemCpyCpp.end-HiMemCpyCpp)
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
.end:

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
.end:

; Native BootRAM uses the System V argument registers.
HiCallCpp:
	MOV	RAX,RDI
	TEST	RAX,RAX
	JZ	.done
	JMP	RAX
.done:
	RET
.end:

HiMemCpyCpp:
	CLD
	MOV	RCX,RDX
	REP MOVSB
	MOV	RAX,RDI
	RET
.end:

HOLYC_CPP BootRAMHC,BootRAMCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
