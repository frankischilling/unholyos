%include "Kernel/KernelA.inc"

GLOBAL RandU16HC,RandU16Cpp

SECTION .text
BITS 64

; Kernel/KMathB.HC: RandU16 has no stack arguments. Both ABIs can use the
; same leaf, including the per-call timer sample when Seed(0) is in effect.
RandU16HC:
RandU16Cpp:
	MOV	RCX,[FS:0]
	RAND_STEP RCX,LIN_CONGRUE_A,LIN_CONGRUE_C,R8
	MOVZX	EAX,AX
	RET
