BITS 64
SECTION .text
GLOBAL DCMat4x4Norm:function (DCMat4x4Norm.end-DCMat4x4Norm)
GLOBAL DCLightNormal:function (DCLightNormal.end-DCLightNormal)
GLOBAL DCFillBody:function (DCFillBody.end-DCFillBody)
GLOBAL DCFillDepth:function (DCFillDepth.end-DCFillDepth)
EXTERN _MEMSET,_MEMSET_U32

; DCMat4x4Set keeps the square root on the x87 stack until conversion.
DCMat4x4Norm:
	PUSH	RDI
	FILD	QWORD [RSP]
	FSQRT
	FMUL	QWORD [REL DCScale]
	FISTTP	QWORD [RSP]
	POP	RAX
	RET
.end:
DCScale:	DQ 65536.0

; DCLighting takes Sqrt directly from the signed sum of squares.
; Store the root, reciprocal scale, components and products as F64.
DCLightNormal:
	TEST	RSI,RSI
	JZ	.zero
	PUSH	RSI
	SUB	RSP,8
	FILD	QWORD [RSP+8]
	FSQRT
	FSTP	QWORD [RSP+8]
	FLD	QWORD [REL DCScale]
	FDIV	QWORD [RSP+8]
	FSTP	QWORD [RSP+8]
%assign axis 0
%rep 3
	FILD	QWORD [RDI+8*axis]
	FSTP	QWORD [RSP]
	FLD	QWORD [RSP+8]
	FMUL	QWORD [RSP]
	FSTP	QWORD [RSP]
	FLD	QWORD [RSP]
	FISTTP	QWORD [RDI+8*axis]
%assign axis axis+1
%endrep
%undef axis
	ADD	RSP,16
	RET
.zero:
	MOV	[RDI],RSI
	MOV	[RDI+8],RSI
	MOV	[RDI+16],RSI
	RET
.end:

; GrDC.HC calls the kernel fills with a pixel count in both cases.
; Push the System V arguments in reverse order. Each HolyC RET removes 24 bytes.
DCFillBody:
	PUSH	RDX
	PUSH	RSI
	PUSH	RDI
	CALL	_MEMSET
	RET
.end:

DCFillDepth:
	PUSH	RDX
	PUSH	RSI
	PUSH	RDI
	CALL	_MEMSET_U32
	RET
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
