BITS 64
SECTION .text
GLOBAL Mat4x4Dot
EXTERN F64ToI64

; Round each operand, product and sum to binary64 before the next operation.
Mat4x4Dot:
	SUB	RSP,24
	XOR	EAX,EAX
	MOV	[RSP+16],RAX
	XOR	ECX,ECX
	MOV	CL,4
.next:
	MOV	RAX,[RDI]
	MOV	RDX,[RSI]
	TEST	RAX,RAX
	JZ	.zero
	TEST	RDX,RDX
	JNZ	.multiply
.zero:
	OR	RAX,RDX
	SAR	RAX,53
	INC	EAX
	CMP	EAX,2
	JB	.advance
.multiply:
	FILD	QWORD [RDI]
	FSTP	QWORD [RSP]
	FILD	QWORD [RSI]
	FSTP	QWORD [RSP+8]
	FLD	QWORD [RSP]
	FMUL	QWORD [RSP+8]
	FSTP	QWORD [RSP+8]
	FLD	QWORD [RSP+16]
	FADD	QWORD [RSP+8]
	FSTP	QWORD [RSP+16]
.advance:
	ADD	RDI,8
	ADD	RSI,32
	DEC	ECX
	JNZ	.next

	FLD	QWORD [RSP+16]
	FDIV	QWORD [REL .scale]
	FSTP	QWORD [RSP+16]
	MOV	RDI,[RSP+16]
	MOV	ESI,0x0C00
	ADD	RSP,24
	JMP	F64ToI64
.scale:	DQ 4294967296.0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
