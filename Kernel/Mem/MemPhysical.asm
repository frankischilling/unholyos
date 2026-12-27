%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL Mem32DevInsHC,Mem32DevInitHC,Mem32DevAllocHC,Mem32DevFreeHC
GLOBAL Mem64DevAllocHC,Mem64DevFreeHC,UncachedAliasAllocHC,BIOSTotalMemHC,Scale2MemHC
EXTERN Mem32DevIns,Mem32DevInit,Mem32DevAlloc,Mem32DevFree
EXTERN Mem64DevAlloc,Mem64DevFree,UncachedAliasAlloc
GLOBAL BIOSTotalMem
GLOBAL Scale2Mem:function (Scale2Mem.end-Scale2Mem)
EXTERN MEM_E801,MEM_E820,SYS_DATA_BP,SYS_CODE_BP

%define CMemE820_LEN 8
%define CMemE820_TYPE 16
%define CBlkPool_ALLOCED_U8S 8

SECTION .text
BITS 64
HOLYC_CPP Mem32DevInsHC,Mem32DevIns,1,1
HOLYC_CPP Mem32DevInitHC,Mem32DevInit,0
HOLYC_CPP Mem32DevAllocHC,Mem32DevAlloc,2
HOLYC_CPP Mem32DevFreeHC,Mem32DevFree,1
HOLYC_CPP Mem64DevAllocHC,Mem64DevAlloc,1
HOLYC_CPP Mem64DevFreeHC,Mem64DevFree,2
HOLYC_CPP UncachedAliasAllocHC,UncachedAliasAlloc,0

; The two ABIs agree on a zero-argument call and the scratch registers here.
BIOSTotalMem:
BIOSTotalMemHC:
	PUSH	RBP
	MOV	RBP,RSP
	MOVZX	EAX,WORD [REL MEM_E801]
	MOVZX	EDX,WORD [REL MEM_E801+2]
	SHL	EAX,10
	SHL	EDX,16
	LEA	RAX,[RAX+RDX+0x100000]
	XOR	EDX,EDX
	LEA	RCX,[REL MEM_E820]
.next:
	CMP	BYTE [RCX+CMemE820_TYPE],1
	JB	.done
	JNE	.skip
	ADD	RDX,[RCX+CMemE820_LEN]
.skip:
	ADD	RCX,MEM_E820_SIZE
	CMP	RCX,MEM_E820+MEM_E820_ENTRIES_NUM*MEM_E820_SIZE
	JB	.next
.done:
	CMP	RDX,RAX
	CMOVG	RAX,RDX
	POP	RBP
	RET

; The C++ entry supplies the three words that the HolyC entry pops.
Scale2Mem:
	PUSH	RDX
	PUSH	RSI
	PUSH	RDI
	CALL	Scale2MemHC
	RET
.end:

Scale2MemHC:
	PUSH	RBP
	MOV	RBP,RSP
	MOV	RAX,[RBP+24]
	MOV	RCX,[REL SYS_DATA_BP]
	TEST	RCX,RCX
	JNZ	.pool
	MOV	RCX,[REL SYS_CODE_BP]
.pool:
	MOV	RCX,[RCX+CBlkPool_ALLOCED_U8S]
	CMP	RCX,[RBP+32]
	JGE	.done
	; HolyC keeps the low product before the signed division.
	SUB	RAX,[RBP+16]
	IMUL	RAX,RCX
	CQO
	IDIV	QWORD [RBP+32]
	ADD	RAX,[RBP+16]
.done:
	POP	RBP
	RET	24

SECTION .note.GNU-stack noalloc noexec nowrite progbits
