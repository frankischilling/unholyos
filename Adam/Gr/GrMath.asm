%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL LineHC,DCSymmetry3SetHC,DCReflectHC,CircleHC,EllipseHC,RegPolyHC,Bezier2HC
GLOBAL Bezier3HC,BSpline2HC,BSpline3HC
EXTERN LineCpp,DCSymmetry3SetCpp,DCReflectCpp,CircleCpp,EllipseCpp,RegPolyCpp
EXTERN Bezier2Cpp,Bezier3Cpp,BSpline2Cpp,BSpline3Cpp

BITS 64
SECTION .text
HOLYC_CPP LineHC,LineCpp,10,1
HOLYC_CPP DCSymmetry3SetHC,DCSymmetry3SetCpp,10
HOLYC_CPP DCReflectHC,DCReflectCpp,4
HOLYC_CPP CircleHC,CircleCpp,9,1
HOLYC_CPP EllipseHC,EllipseCpp,11,1
HOLYC_CPP RegPolyHC,RegPolyCpp,12,1
HOLYC_CPP Bezier2HC,Bezier2Cpp,4,1
HOLYC_CPP Bezier3HC,Bezier3Cpp,4,1
HOLYC_CPP BSpline2HC,BSpline2Cpp,5,1
HOLYC_CPP BSpline3HC,BSpline3Cpp,5,1

GLOBAL GrLinePoints:function (GrLinePoints.end-GrLinePoints)
GLOBAL GrArcPoints:function (GrArcPoints.end-GrArcPoints)
GLOBAL Mat4x4Dot:function (Mat4x4Dot.end-Mat4x4Dot)
GLOBAL Mat4x4Product:function (Mat4x4Product.end-Mat4x4Product)
GLOBAL Mat4x4Angles:function (Mat4x4Angles.end-Mat4x4Angles)
GLOBAL Mat4x4ScaleCpp:function (Mat4x4ScaleCpp.end-Mat4x4ScaleCpp)
GLOBAL Mat4x4RotProduct:function (Mat4x4RotProduct.end-Mat4x4RotProduct)
GLOBAL GrScaleNormal:function (GrScaleNormal.end-GrScaleNormal)
GLOBAL GrPlaneNormal:function (GrPlaneNormal.end-GrPlaneNormal)
GLOBAL GrBezierCoords:function (GrBezierCoords.end-GrBezierCoords)
GLOBAL GrBezierPoints:function (GrBezierPoints.end-GrBezierPoints)
GLOBAL GrSqrtI64:function (GrSqrtI64.end-GrSqrtI64)
GLOBAL GrRegPolyStep:function (GrRegPolyStep.end-GrRegPolyStep)
GLOBAL GrArcStep:function (GrArcStep.end-GrArcStep)
GLOBAL GrArcAngles:function (GrArcAngles.end-GrArcAngles)
GLOBAL GrArcStart:function (GrArcStart.end-GrArcStart)

; One SysV frame for the whole line. Each HolyC plotter pops four
; arguments and returns its decision in AL. Reload the cursor after
; each callback, which can draw another line or use the scratch registers.
GrLinePoints:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RBX
	PUSH	R12
	PUSH	R13
	PUSH	R14
	PUSH	R15
	PUSH	RDI
.plot:
	MOVSXD	RAX,DWORD [RDI+20]
	MOVSXD	RCX,DWORD [RDI+12]
	MOVSXD	RDX,DWORD [RDI+4]
	PUSH	RAX
	PUSH	RCX
	PUSH	RDX
	PUSH	QWORD [RDI+56]
	CALL	QWORD [RDI+64]
	CLD
	TEST	AL,AL
	JZ	.done
	MOV	RDI,[RSP]
	DEC	QWORD [RDI+48]
	JZ	.done
	MOV	RAX,[RDI+24]
	MOV	RCX,[RDI+32]
	MOV	RDX,[RDI+40]
	ADD	[RDI],RAX
	ADD	[RDI+8],RCX
	ADD	[RDI+16],RDX
	JMP	.plot
.done:
	TEST	AL,AL
	SETNZ	AL
	ADD	RSP,8
	POP	R15
	POP	R14
	POP	R13
	POP	R12
	POP	RBX
	POP	RBP
	RET
.end:

; CGrArc in GrMath.UCPP. Keep the cursor on the caller's stack so a
; plotter can draw a nested arc and use all the HolyC scratch registers.
STRUC Arc
	.x	RESQ 1
	.y	RESQ 1
	.c	RESQ 1
	.s	RESQ 1
	.len	RESQ 1
	.step	RESQ 1
	.cx	RESQ 1
	.cy	RESQ 1
	.cz	RESQ 1
	.xr	RESQ 1
	.yr	RESQ 1
	.c2	RESQ 1
	.s12	RESQ 1
	.old_x	RESQ 1
	.old_y	RESQ 1
	.aux	RESQ 1
	.fp	RESQ 1
	.holyc	RESB 1
ENDSTRUC

; Rotate (R8,R9) with the low 64 bits of both products, then shift.
%macro ARC_ROTATE 3
	MOV	R10,[RDI+%1]
	MOV	R11,[RDI+%2]
	MOV	RAX,R8
	MOV	RDX,R9
	IMUL	RAX,R10
	IMUL	RDX,R11
	IMUL	R9,R10
	IMUL	R8,R11
	ADD	RAX,RDX
	SUB	R9,R8
	SAR	RAX,%3
	SAR	R9,%3
	MOV	R8,RAX
%endmacro

GrArcPoints:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RBX
	PUSH	R12
	PUSH	R13
	PUSH	R14
	PUSH	R15
	PUSH	RDI
.point:
	MOV	R8,[RDI+Arc.x]
	MOV	R9,[RDI+Arc.y]
	CMP	QWORD [RDI+Arc.yr],0
	JNZ	.ellipse
	SAR	R8,8
	SAR	R9,8
	JMP	.plot
.ellipse:
	MOV	RAX,R9
	IMUL	RAX,[RDI+Arc.yr]
	CQO
	IDIV	QWORD [RDI+Arc.xr]
	MOV	R9,RAX
	ARC_ROTATE Arc.c2,Arc.s12,24+8
	CMP	R8,[RDI+Arc.old_x]
	JNE	.changed
	CMP	R9,[RDI+Arc.old_y]
	JE	.advance
.changed:
	MOV	[RDI+Arc.old_x],R8
	MOV	[RDI+Arc.old_y],R9
.plot:
	ADD	R8,[RDI+Arc.cx]
	ADD	R9,[RDI+Arc.cy]
	MOV	RCX,[RDI+Arc.cz]
	MOV	RAX,[RDI+Arc.fp]
	CMP	BYTE [RDI+Arc.holyc],0
	JE	.native
	PUSH	RCX
	PUSH	R9
	PUSH	R8
	PUSH	QWORD [RDI+Arc.aux]
	CALL	RAX
	CLD
	JMP	.check
.native:
	MOV	RSI,R8
	MOV	RDX,R9
	MOV	RDI,[RDI+Arc.aux]
	CALL	RAX
.check:
	TEST	AL,AL
	JZ	.done
	MOV	RDI,[RSP]
.advance:
	MOV	RCX,[RDI+Arc.step]
	; NEG leaves INT64_MIN negative. The inner loop takes no steps.
	TEST	RCX,RCX
	JS	.point
	SUB	[RDI+Arc.len],RCX
	JS	.success
	MOV	R8,[RDI+Arc.x]
	MOV	R9,[RDI+Arc.y]
.rotate:
	ARC_ROTATE Arc.c,Arc.s,24
	DEC	RCX
	JNZ	.rotate
	MOV	[RDI+Arc.x],R8
	MOV	[RDI+Arc.y],R9
	JMP	.point
.success:
	MOV	AL,1
.done:
	ADD	RSP,8
	POP	R15
	POP	R14
	POP	R13
	POP	R12
	POP	RBX
	POP	RBP
	RET
.end:

; Circle and Ellipse pass the rounded arc length to Ceil. The step
; angle uses the full integer radius as its denominator.
GrArcStep:
	PUSH	RDI
	PUSH	RSI
	FLD1
	FILD	QWORD [RSP+8]
	FDIVP	ST1,ST0
	FSTP	QWORD [RDX]
	FILD	QWORD [RSP+8]
	FMUL	QWORD [RSP]
	FSTP	QWORD [RSP]
	POP	RAX
	ADD	RSP,8
	RET
.end:

GrArcAngles:
	PUSH	RDI
	FLD	QWORD [RSP]
	FCOS
	FMUL	QWORD [REL .scale]
	FISTTP	QWORD [RSI]
	FLD	QWORD [RSP]
	FSIN
	FMUL	QWORD [REL .scale]
	FISTTP	QWORD [RDX]
	ADD	RSP,8
	RET
.end:
.scale:	DQ 16777216.0

; x=radius*Cos(start) and y=-radius*Sin(start). HolyC stores both
; trig results and the negated radius as F64 before multiplying.
GrArcStart:
	PUSH	RDI
	PUSH	RSI
	SUB	RSP,16
	FLD	QWORD [RSP+16]
	FCOS
	FSTP	QWORD [RSP]
	FILD	QWORD [RSP+24]
	FMUL	QWORD [RSP]
	FISTTP	QWORD [RDX]
	FILD	QWORD [RSP+24]
	FCHS
	FSTP	QWORD [RSP+8]
	FLD	QWORD [RSP+16]
	FSIN
	FSTP	QWORD [RSP]
	FLD	QWORD [RSP]
	FMUL	QWORD [RSP+8]
	FISTTP	QWORD [RCX]
	ADD	RSP,32
	RET
.end:

; RegPoly stores angle_step as F64. The number of sides stays on the
; x87 stack through the division, including for a complete turn.
GrRegPolyStep:
	PUSH	RDI
	PUSH	RSI
	FILD	QWORD [RSP+8]
	FDIVR	QWORD [REL .tau]
	FSTP	QWORD [RDX]
	FILD	QWORD [RSP+8]
	FMUL	QWORD [RSP]
	FDIV	QWORD [REL .tau]
	FISTTP	QWORD [RSP]
	POP	RAX
	ADD	RSP,8
	RET
.end:
.tau:	DQ 0x401921FB54442D18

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
.end:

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
.end:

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
.end:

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
.end:

; Compound assignment rounds the product to F64 before conversion to I64.
Mat4x4ScaleCpp:
	MOV	EDX,128
	JMP	GrScaleFixed
.end:
GrScaleNormal:
	MOV	EDX,24
.end:
STATIC GrScaleFixed:function (GrScaleFixed.end-GrScaleFixed)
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
.end:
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
.end:

; Sqrt(SqrI64(...)+...) takes the signed sum directly from FILD.
GrSqrtI64:
	PUSH	RDI
	FILD	QWORD [RSP]
	FSQRT
	FSTP	QWORD [RSP]
	POP	RAX
	RET
.end:

; Each row begins with the original coordinate followed by the differences
; from that coordinate. ICFCvt sign-extends each I32 to a stack word
; before FILD. Keep the same operand width at reduced x87 precision.
GrBezierCoords:
	MOV	R9D,3
	SUB	RSP,8
.axis:
	MOVSXD	RAX,DWORD [RSI]
	MOV	[RSP],RAX
	FILD	QWORD [RSP]
	; xx, yy and zz are converted from the stored F64 variables.
	FSTP	QWORD [RDI]
	FLD	QWORD [RDI]
	FISTTP	QWORD [RCX]
	MOV	R10,RDI
	LEA	R8,[RSI+12]
	MOV	RAX,RDX
.delta:
	MOVSXD	R11,DWORD [R8]
	MOV	[RSP],R11
	FILD	QWORD [RSP]
	FSUB	QWORD [R10]
	FSTP	QWORD [RDI+8]
	ADD	RDI,8
	ADD	R8,12
	DEC	RAX
	JNZ	.delta
	ADD	RSI,4
	ADD	RDI,8
	ADD	RCX,8
	DEC	R9D
	JNZ	.axis
	ADD	RSP,8
	RET
.end:

; RDI points to the coefficient rows for x, y and z. Each partial
; sum goes to F64. The final addition goes straight to FISTTP.
%macro BEZIER_AXES 1
%assign axis 0
%rep 3
%assign row (8*axis*(%1+1))
%if axis = 2
	TEST	R11,R11
	JZ	.changed
%endif
	FLD	QWORD [RDI+row+8]
	FMUL	QWORD [RSP+16]
	FADD	QWORD [RDI+row]
	FSTP	QWORD [RSP+8]
	FLD	QWORD [RDI+row+16]
	FMUL	QWORD [RSP+24]
	FADD	QWORD [RSP+8]
%if %1 = 3
	FSTP	QWORD [RSP+8]
	FLD	QWORD [RDI+row+24]
	FMUL	QWORD [RSP+32]
	FADD	QWORD [RSP+8]
%endif
	FISTTP	QWORD [RDX+axis*8]
%assign axis axis+1
%endrep
%undef row
%undef axis
%endmacro

; Keep the three weights and all callback state local to this segment.
; RDX points to CGrBezierState. R8..R10 hold the last accepted point.
GrBezierPoints:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RBX
	PUSH	R12
	PUSH	R13
	PUSH	R14
	PUSH	R15
	PUSH	RDI
	PUSH	RSI
	PUSH	RDX
	PUSH	RCX
	SUB	RSP,56
	MOV	R8,[RDX]
	MOV	R9,[RDX+8]
	MOV	R10,[RDX+16]
	LEA	RAX,[RDI+RSI*8+8]
	LEA	RAX,[RAX+RSI*8+8]
	; Check the Z deltas once for the segment.
	MOV	R11,[RAX+8]
	OR	R11,[RAX+16]
	CMP	ESI,2
	JE	.first
	OR	R11,[RAX+24]
.first:
	; A wide constant Z can round during addition at 24-bit precision.
	; A plotter can change the control word partway through the walk.
	LEA	RAX,[R10+0x1000000]
	CMP	RAX,0x2000000
	JBE	.depth
	MOV	R11D,1
.depth:
	MOV	[RSP+40],R11
	FNSTCW	[RSP+48]
	TEST	BYTE [RSP+49],3
	JNZ	.duplicate
	XOR	EAX,EAX
	JMP	.sample
	; At wider precision the first sample exactly repeats ctrl[0].
.duplicate:
	FLD	QWORD [REL .grow]
	FMUL	QWORD [RDX+32]
	FSTP	QWORD [RDX+32]
.advance:
	MOV	RAX,[RDX+24]
	FLD	QWORD [RDX+32]
	FADD	QWORD [RDX+24]
	FSTP	QWORD [RDX+24]
	CMP	[RDX+24],RAX
	JBE	.done
	MOV	RAX,[RDX+24]
	CMP	RAX,[REL .one]
	JA	.done
.sample:
	MOV	[RSP],RAX
	FLD1
	FSUB	QWORD [RSP]
	CMP	ESI,2
	JNE	.cubic
	FMUL	QWORD [RSP]
	FSTP	QWORD [RSP+16]
	FLD	QWORD [RSP]
	FMUL	QWORD [RSP]
	FSTP	QWORD [RSP+24]
	BEZIER_AXES 2
	JMP	.changed
.cubic:
	; Bezier3 names nt=1-t. Only the completed weights round to F64.
	FSTP	QWORD [RSP+8]
	FLD	QWORD [RSP]
	FMUL	QWORD [RSP+8]
	FMUL	QWORD [RSP+8]
	FSTP	QWORD [RSP+16]
	FLD	QWORD [RSP]
	FMUL	QWORD [RSP]
	FLD	ST0
	FMUL	QWORD [RSP+8]
	FSTP	QWORD [RSP+24]
	FMUL	QWORD [RSP]
	FSTP	QWORD [RSP+32]
	BEZIER_AXES 3
.changed:
	CMP	R8,[RDX]
	JNE	.plot
	CMP	R9,[RDX+8]
	JNE	.plot
	CMP	R10,[RDX+16]
	JE	.duplicate
.plot:
	FLD	QWORD [REL .shrink]
	FMUL	QWORD [RDX+32]
	FSTP	QWORD [RDX+32]
	; Call after s*=0.9 and before t+=s. A nested plot can overwrite
	; every scratch register, including the pointers to the coefficients.
	MOV	RAX,[RSP+56]
	MOV	RDI,[RAX]
	MOV	RSI,[RDX]
	MOV	RCX,[RDX+16]
	MOV	RDX,[RDX+8]
	CMP	BYTE [RAX+16],0
	JE	.native
	PUSH	RCX
	PUSH	RDX
	PUSH	RSI
	PUSH	RDI
	CALL	QWORD [RAX+8]
	CLD
	JMP	.check
.native:
	CALL	QWORD [RAX+8]
.check:
	TEST	AL,AL
	JZ	.return
	MOV	RDX,[RSP+64]
	MOV	RSI,[RSP+72]
	MOV	RDI,[RSP+80]
	MOV	R11,[RSP+40]
	MOV	R8,[RDX]
	MOV	R9,[RDX+8]
	MOV	R10,[RDX+16]
	JMP	.advance
.done:
	MOV	AL,1
.return:
	ADD	RSP,88
	POP	R15
	POP	R14
	POP	R13
	POP	R12
	POP	RBX
	POP	RBP
	RET
.end:
.one:	DQ 1.0
.grow:	DQ 0x3FF199999999999A
.shrink: DQ 0x3FECCCCCCCCCCCCD
%unmacro BEZIER_AXES 1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
