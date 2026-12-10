%include "Kernel/KernelA.inc"

GLOBAL RandU16HC,RandU16Cpp

SECTION .text
BITS 64

; Kernel/KMathB.HC: RandU16 has no stack arguments. Both ABIs can use the
; same leaf, including the per-call timer sample when Seed(0) is in effect.
RandU16HC:
RandU16Cpp:
	MOV	RCX,[FS:0]
	MOV	RDX,[RCX+CTask_RAND_SEED]
	MOV	RAX,6364136223846793005
	IMUL	RAX,RDX
	SHR	RDX,16
	MOV	EDX,EDX
	XOR	RAX,RDX
	MOV	RDX,1442695040888963407
	ADD	RAX,RDX
	BT	DWORD [RCX+CTask_FLAGS],TASKf_NONTIMER_RAND
	JC	.store
	MOV	R8,RAX
	RDTSC
	SHL	RDX,32
	OR	RAX,RDX
	XOR	RAX,R8
.store:
	MOV	[RCX+CTask_RAND_SEED],RAX
	MOVZX	EAX,AX
	RET
