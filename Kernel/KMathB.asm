%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

EXTERN SeedCpp
GLOBAL SeedHC

SECTION .text
BITS 64

GLOBAL ClampCpp,ClampHC,MinHC,MaxHC,Pow10I64HC,FloorU64HC,CeilU64HC
GLOBAL RoundI64HC,FloorI64HC,CeilI64HC
EXTERN pow10_I64

; The native callers pass the same three binary64 values in registers.
ClampCpp:
	PUSH	RDX
	PUSH	RSI
	PUSH	RDI
	CALL	ClampHC
	RET

; Compare the bound against d. Return the original slot so a selected
; NaN keeps its payload and equal zeros keep the first operand's sign.
ClampHC:
	FLD	QWORD [RSP+8]
	FLD	QWORD [RSP+16]
	FCOMIP	ST0,ST1
	JA	.low
	FLD	QWORD [RSP+24]
	FCOMIP	ST0,ST1
	FSTP	ST0
	MOV	RAX,[RSP+8]
	CMOVB	RAX,[RSP+24]
	RET	24
.low:
	FSTP	ST0
	MOV	RAX,[RSP+16]
	RET	24

; FCOMIP sets CF and ZF on unordered inputs. Min takes the second
; operand in that case and Max keeps the first.
MinHC:
	FLD	QWORD [RSP+8]
	FLD	QWORD [RSP+16]
	FCOMIP	ST0,ST1
	FSTP	ST0
	MOV	RAX,[RSP+8]
	CMOVB	RAX,[RSP+16]
	RET	16

MaxHC:
	FLD	QWORD [RSP+8]
	FLD	QWORD [RSP+16]
	FCOMIP	ST0,ST1
	FSTP	ST0
	MOV	RAX,[RSP+8]
	CMOVA	RAX,[RSP+16]
	RET	16

Pow10I64HC:
	MOV	RCX,[RSP+8]
	XOR	EAX,EAX
	CMP	RCX,-308
	JL	.done
	MOV	RAX,0x7FF0000000000000
	CMP	RCX,308
	JG	.done
	MOV	RAX,[REL pow10_I64]
	MOV	RAX,[RAX+RCX*8+309*8]
.done:
	RET	8

FloorU64HC:
	MOV	RCX,[RSP+8]
	JMP	SHORT CeilU64HC.divide

CeilU64HC:
	MOV	RCX,[RSP+8]
	ADD	RCX,[RSP+16]
	DEC	RCX
.divide:
	MOV	RAX,RCX
	XOR	EDX,EDX
	DIV	QWORD [RSP+16]
	SUB	RCX,RDX
	MOV	RAX,RCX
	RET	16

RoundI64HC:
	MOV	RAX,[RSP+8]
	XOR	ECX,ECX
	JMP	SHORT CeilI64HC.divide

; The final subtraction depends on the sign of the original number,
; even when adding to-1 wraps or crosses zero.
FloorI64HC:
	MOV	RAX,[RSP+8]
	CQO
	MOV	RCX,RDX
	AND	RCX,[RSP+16]
	SUB	RAX,RDX
	JMP	SHORT CeilI64HC.divide

CeilI64HC:
	MOV	RAX,[RSP+8]
	CQO
	MOV	RCX,RDX
	AND	RCX,[RSP+16]
	ADD	RAX,[RSP+16]
	DEC	RAX
.divide:
	MOV	R8,RAX
	CQO
	IDIV	QWORD [RSP+16]
	SUB	R8,RDX
	MOV	RAX,R8
	SUB	RAX,RCX
	RET	16

; Each zero-argument function in Terry A. Davis's Kernel/KMathB.HC has
; its own address. Both ABIs return the extended value or F64 bits in RAX.
%macro RAND_ENTRY 1
GLOBAL %1 %+ HC,%1 %+ Cpp
%1 %+ HC:
%1 %+ Cpp:
	MOV	RCX,[FS:0]
	RAND_STEP RCX,LIN_CONGRUE_A,LIN_CONGRUE_C,R8
%endmacro

RAND_ENTRY RandI16
	MOVSX	RAX,AX
	RET

RAND_ENTRY RandU16
	MOVZX	EAX,AX
	RET

RAND_ENTRY RandI32
	MOVSXD	RAX,EAX
	RET

RAND_ENTRY RandU32
	MOV	EAX,EAX
	RET

RAND_ENTRY RandI64
	RET

RAND_ENTRY RandU64
	RET

RAND_ENTRY Rand
	MOV	RDX,0x3FFFFFFFFFFFFFFF
	AND	RAX,RDX
	PUSH	RAX
	FILD	QWORD [RSP]
	FMUL	QWORD [REL .scale]
	FSTP	QWORD [RSP]
	POP	RAX
	RET
ALIGN 8
.scale:	DQ	0x3C10000000000000	; 2^-62

HOLYC_CPP SeedHC,SeedCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
