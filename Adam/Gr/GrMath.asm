BITS 64
SECTION .text
GLOBAL Mat4x4Dot
GLOBAL GrBezierSample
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

; RDI: three rows of order+1 binary64 coefficients; RSI: 2 or 3;
; RDX: binary64 t; RCX: three I64 coordinates. Round each weight, product
; and sum to binary64, as in the separate F64 helpers. FISTTP truncates
; as the reference compiler does, without changing the control word.
GrBezierSample:
	SUB	RSP,64
	MOV	[RSP],RDX
	FLD1
	FSUB	QWORD [RSP]
	FSTP	QWORD [RSP+8]
	FLD	QWORD [RSP]
	FMUL	QWORD [RSP]
	FSTP	QWORD [RSP+32]
	FLD	QWORD [RSP]
	FMUL	QWORD [RSP+8]
	FSTP	QWORD [RSP+24]
	CMP	ESI,2
	JE	.weights_done
	FLD	QWORD [RSP+24]
	FMUL	QWORD [RSP+8]
	FSTP	QWORD [RSP+24]
	FLD	QWORD [RSP+32]
	FST	QWORD [RSP+16]
	FMUL	QWORD [RSP+8]
	FSTP	QWORD [RSP+32]
	FLD	QWORD [RSP+16]
	FMUL	QWORD [RSP]
	FSTP	QWORD [RSP+40]
.weights_done:
	MOV	R8D,3
.axis:
	MOV	RAX,[RDI]
	MOV	[RSP+56],RAX
	TEST	RAX,RAX
	JNZ	.terms
	MOV	RAX,[RDI+8]
	OR	RAX,[RDI+16]
	CMP	ESI,2
	JE	.zero_test
	OR	RAX,[RDI+24]
.zero_test:
	TEST	RAX,RAX
	JZ	.convert
.terms:
	XOR	R9D,R9D
.term:
	FLD	QWORD [RDI+R9*8+8]
	FMUL	QWORD [RSP+R9*8+24]
	FSTP	QWORD [RSP+48]
	FLD	QWORD [RSP+56]
	FADD	QWORD [RSP+48]
	FSTP	QWORD [RSP+56]
	INC	R9D
	CMP	R9D,ESI
	JB	.term
.convert:
	FLD	QWORD [RSP+56]
	FISTTP	QWORD [RCX]
	ADD	RCX,8
	LEA	RDI,[RDI+RSI*8+8]
	DEC	R8D
	JNZ	.axis
	ADD	RSP,64
	RET

SECTION .note.GNU-stack noalloc noexec nowrite progbits
