BITS 64
SECTION .text
GLOBAL DCMat4x4Norm

; DCMat4x4Set keeps the square root on the x87 stack until conversion.
DCMat4x4Norm:
	PUSH	RDI
	FILD	QWORD [RSP]
	FSQRT
	FMUL	QWORD [REL .scale]
	FISTTP	QWORD [RSP]
	POP	RAX
	RET
.scale:	DQ 65536.0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
