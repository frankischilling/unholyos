%include "Kernel/KernelA.inc"

EXTERN SeedCpp
GLOBAL SeedHC

SECTION .text
BITS 64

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
