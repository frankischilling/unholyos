; The compiler module and the kernel sound mixer use the same inverse
; functions from Adam/AMath.HC. Each takes one HolyC stack argument.
; ASin and ACos round the square and root to binary64. FPATAN consumes
; the unrounded quotient. ACos tests the raw argument bits for zero.
%macro AMATH_INVERSE 2
%1:
%if %2
	CMP	QWORD [RSP+8],0
	JE	%%half_pi
%endif
	PUSH	RAX
	FLD	QWORD [RSP+16]
	FMUL	QWORD [RSP+16]
	FSTP	QWORD [RSP]
	FLD	QWORD [RSP]
	FLD1
	FCOMIP	ST0,ST1
	FFREE	ST0
	FINCSTP
	JA	%%root
	ADD	RSP,8
%if %2
	XOR	EAX,EAX
	RET	8
%endif
%%half_pi:
	MOV	RAX,0x3FF921FB54442D18
	RET	8
%%root:
	FLD1
	FSUB	QWORD [RSP]
	FSQRT
	FSTP	QWORD [RSP]
%if %2
	FLD	QWORD [RSP]
	FDIV	QWORD [RSP+16]
%else
	FLD	QWORD [RSP+16]
	FDIV	QWORD [RSP]
%endif
	FLD1
%%atan:
	FPATAN
	FSTSW	AX
	TEST	AX,0x400
	JNZ	%%atan
	FSTP	QWORD [RSP]
	POP	RAX
	RET	8
%endmacro
