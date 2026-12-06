%include "Kernel/KernelA.inc"

GLOBAL _HI_CALL,_HI_MEMCPY,BootRAMHC,HiCallCpp,HiMemCpyCpp
EXTERN BootRAMCpp

SECTION .text
BITS 64

HOLYC_CPP _HI_CALL,HiCallCpp,1
HiCallCpp:
	MOV	RAX,RDI
	TEST	RAX,RAX
	JZ	.done
	JMP	RAX
.done:
	RET

HOLYC_CPP _HI_MEMCPY,HiMemCpyCpp,3
HiMemCpyCpp:
	CLD
	MOV	RCX,RDX
	REP MOVSB
	MOV	RAX,RDI
	RET

HOLYC_CPP BootRAMHC,BootRAMCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
