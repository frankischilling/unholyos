BITS 64
SECTION .text
GLOBAL Mat4x4Dot,Mat4x4Product,Mat4x4Angles,Mat4x4ScaleCpp
GLOBAL Mat4x4RotProduct
GLOBAL GrScaleNormal,GrPlaneNormal
GLOBAL GrBezierSample,GrSqrtI64

; Mat4x4MulMat4x4Equ converts both integers to F64, then adds the x87
; product to sum before storing it. Read each term afresh for aliases.
Mat4x4Dot:
	SUB	RSP,24
	MOV	QWORD [RSP+16],0
%assign k 0
%rep 4
	FILD	QWORD [RDI+8*k]
	FSTP	QWORD [RSP]
	FILD	QWORD [RSI+32*k]
	FSTP	QWORD [RSP+8]
	FLD	QWORD [RSP+8]
	FMUL	QWORD [RSP]
	FADD	QWORD [RSP+16]
	FSTP	QWORD [RSP+16]
%assign k k+1
%endrep
%undef k
	FLD	QWORD [RSP+16]
	FDIV	QWORD [REL Mat4x4ScaleFactor]
	FISTTP	QWORD [RSP+16]
	MOV	RAX,[RSP+16]
	ADD	RSP,24
	RET

; With a separate destination, each input can be converted once. Keep
; the column-major visit order and all four F64 stores to sum.
Mat4x4Product:
	SUB	RSP,264
	XOR	ECX,ECX
.convert:
	FILD	QWORD [RSI+RCX]
	FSTP	QWORD [RSP+RCX]
	FILD	QWORD [RDX+RCX]
	FSTP	QWORD [RSP+RCX+128]
	ADD	ECX,8
	CMP	ECX,128
	JB	.convert
	XOR	ECX,ECX
	LEA	RAX,[RSP+128]
.column:
	LEA	RDX,[RAX+RCX]
	LEA	R8,[RDI+RCX]
	MOV	RSI,RSP
.row:
	MOV	QWORD [RSP+256],0
%assign k 0
%rep 4
	FLD	QWORD [RDX+32*k]
	FMUL	QWORD [RSI+8*k]
	FADD	QWORD [RSP+256]
	FSTP	QWORD [RSP+256]
%assign k k+1
%endrep
%undef k
	FLD	QWORD [RSP+256]
	FDIV	QWORD [REL Mat4x4ScaleFactor]
	FISTTP	QWORD [R8]
	ADD	R8,32
	ADD	RSI,32
	CMP	RSI,RAX
	JB	.row
	ADD	ECX,8
	CMP	ECX,32
	JB	.column
	ADD	RSP,264
	MOV	RAX,RDI
	RET

; Mat4x4RotX/Y/Z store both scaled F64 values before truncating them.
Mat4x4Angles:
	PUSH	RDI
	SUB	RSP,16
	FLD	QWORD [RSP+16]
	FCOS
	FMUL	QWORD [REL Mat4x4ScaleFactor]
	FSTP	QWORD [RSP]
	FLD	QWORD [RSP+16]
	FSIN
	FMUL	QWORD [REL Mat4x4ScaleFactor]
	FSTP	QWORD [RSP+8]
	FLD	QWORD [RSP]
	FISTTP	QWORD [RSI]
	FLD	QWORD [RSP+8]
	FISTTP	QWORD [RDX]
	FLD	QWORD [RSP+8]
	FCHS
	FISTTP	QWORD [RCX]
	ADD	RSP,24
	RET

; In a rotation, only two rows have a second term. RCX and R8 name
; those rows in increasing k order, including for the Y rotation.
Mat4x4RotProduct:
	SUB	RSP,48
	SHL	RCX,3
	SHL	R8,3
	LEA	RAX,[RSI+4*RCX]
	FILD	QWORD [RAX+RCX]
	FSTP	QWORD [RSP]
	FILD	QWORD [RAX+R8]
	FSTP	QWORD [RSP+8]
	LEA	RAX,[RSI+4*R8]
	FILD	QWORD [RAX+RCX]
	FSTP	QWORD [RSP+16]
	SHL	RCX,2
	SHL	R8,2
	MOV	R9D,96
	SUB	R9,RCX
	SUB	R9,R8
	MOV	R10D,4
.column:
	FILD	QWORD [RDX+RCX]
	FSTP	QWORD [RSP+24]
	FILD	QWORD [RDX+R8]
	FSTP	QWORD [RSP+32]
%macro ROT_ROW 3
	FLD	QWORD [RSP+24]
	FMUL	QWORD [RSP+%2]
	FSTP	QWORD [RSP+40]
	FLD	QWORD [RSP+32]
	FMUL	QWORD [RSP+%3]
	FADD	QWORD [RSP+40]
	FSTP	QWORD [RSP+40]
	FLD	QWORD [RSP+40]
	FDIV	QWORD [REL Mat4x4ScaleFactor]
	FISTTP	QWORD [RDI+%1]
%endmacro
	ROT_ROW RCX,0,8
	ROT_ROW R8,16,0
%unmacro ROT_ROW 3
	; Even identity rows round large integers when converted to F64.
%macro ROT_IDENTITY 1
	FILD	QWORD [RDX+%1]
	FSTP	QWORD [RSP+40]
	FLD	QWORD [RSP+40]
	FMUL	QWORD [REL Mat4x4ScaleFactor]
	FSTP	QWORD [RSP+40]
	FLD	QWORD [RSP+40]
	FDIV	QWORD [REL Mat4x4ScaleFactor]
	FISTTP	QWORD [RDI+%1]
%endmacro
	ROT_IDENTITY R9
	ROT_IDENTITY 96
%unmacro ROT_IDENTITY 1
	ADD	RDX,8
	ADD	RDI,8
	DEC	R10D
	JNZ	.column
	ADD	RSP,48
	RET

; Compound assignment rounds the product to F64 before conversion to I64.
Mat4x4ScaleCpp:
	MOV	EDX,128
	JMP	GrScaleFixed
GrScaleNormal:
	MOV	EDX,24
GrScaleFixed:
	PUSH	RSI
	PUSH	RAX
	XOR	ECX,ECX
.next:
	FILD	QWORD [RDI+RCX]
	FSTP	QWORD [RSP]
	FLD	QWORD [RSP]
	FMUL	QWORD [RSP+8]
	FSTP	QWORD [RSP]
	FLD	QWORD [RSP]
	FISTTP	QWORD [RDI+RCX]
	ADD	ECX,8
	CMP	ECX,EDX
	JB	.next
	ADD	RSP,16
	MOV	RAX,RDI
	RET
Mat4x4ScaleFactor: DQ 4294967296.0

; DCSymmetry3Set stores the cross product as three F64s. The matrix
; coefficients are I64s loaded directly into each multiply.
GrPlaneNormal:
	SUB	RSP,56
%assign k 0
%rep 3
	FILD	QWORD [RDX+8*k]
	FSTP	QWORD [RSP+8*k]
%assign k k+1
%endrep
%undef k
	MOV	RAX,RSP
	TEST	RSI,RSI
	JZ	.norm
	LEA	RAX,[RSP+24]
	XOR	ECX,ECX
.rotate:
	FILD	QWORD [RSI]
	FMUL	QWORD [RSP]
	FSTP	QWORD [RAX+RCX]
	FILD	QWORD [RSI+8]
	FMUL	QWORD [RSP+8]
	FADD	QWORD [RAX+RCX]
	FSTP	QWORD [RAX+RCX]
	FILD	QWORD [RSI+16]
	FMUL	QWORD [RSP+16]
	FADD	QWORD [RAX+RCX]
	FSTP	QWORD [RAX+RCX]
	ADD	RSI,32
	ADD	ECX,8
	CMP	ECX,24
	JB	.rotate
.norm:
	FLD	QWORD [RAX]
	FMUL	ST0,ST0
	FSTP	QWORD [RSP+48]
	FLD	QWORD [RAX+8]
	FMUL	ST0,ST0
	FADD	QWORD [RSP+48]
	FSTP	QWORD [RSP+48]
	FLD	QWORD [RAX+16]
	FMUL	ST0,ST0
	FADD	QWORD [RSP+48]
	FSQRT
	FSTP	QWORD [RSP+48]
	; Three distinct collinear points leave the previous normal intact.
	CMP	QWORD [RSP+48],0
	JE	.done
	FLD	QWORD [REL Mat4x4ScaleFactor]
	FDIV	QWORD [RSP+48]
	FSTP	QWORD [RSP+48]
%assign k 0
%rep 3
	FLD	QWORD [RSP+48]
	FMUL	QWORD [RAX+8*k]
	FISTTP	QWORD [RDI+8*k]
%assign k k+1
%endrep
%undef k
.done:
	ADD	RSP,56
	RET

; Sqrt(SqrI64(...)+...) takes the signed sum directly from FILD.
GrSqrtI64:
	PUSH	RDI
	FILD	QWORD [RSP]
	FSQRT
	FSTP	QWORD [RSP]
	POP	RAX
	RET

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
