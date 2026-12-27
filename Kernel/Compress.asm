BITS 64
%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL ArcDetermineCompressionTypeHC
EXTERN ArcDetermineCompressionTypeCpp

GLOBAL _ARC_ENTRY_GET
GLOBAL ArcEntryGetCpp:function (ArcEntryGetCpp.end-ArcEntryGetCpp)

%define ARC_BITS_MAX 12
%define CArcEntry_NEXT 0
%define CArcEntry_BASECODE 8
%define CArcCtrl_MIN_TABLE_ENTRY 56
%define CArcCtrl_CUR_ENTRY 64
%define CArcCtrl_NEXT_ENTRY 72
%define CArcCtrl_CUR_BITS_IN_USE 80
%define CArcCtrl_NEXT_BITS_IN_USE 88
%define CArcCtrl_FREE_IDX 112
%define CArcCtrl_FREE_LIMIT 120
%define CArcCtrl_ENTRY_USED 136
%define CArcCtrl_COMPRESS 152
%define CArcCtrl_HASH 65688

SECTION .text

HOLYC_CPP ArcDetermineCompressionTypeHC,ArcDetermineCompressionTypeCpp,2
HOLYC_CPP _ARC_ENTRY_GET,ArcEntryGetCpp,1

; Kernel/Compress.HC supplies the dictionary allocation and leaf removal.
ArcEntryGetCpp:
	PUSH	RBX
	MOV	RSI,RDI
	BTR	QWORD [RSI+CArcCtrl_ENTRY_USED],0
	JNC	.30
	MOV	RDX,[RSI+CArcCtrl_FREE_IDX]
	MOV	RAX,[RSI+CArcCtrl_NEXT_ENTRY]
	MOV	[RSI+CArcCtrl_CUR_ENTRY],RAX
	MOV	RCX,[RSI+CArcCtrl_NEXT_BITS_IN_USE]
	MOV	[RSI+CArcCtrl_CUR_BITS_IN_USE],RCX
	CMP	RCX,ARC_BITS_MAX
	JAE	.05
	MOV	RAX,RDX
	SHL	RAX,4
	LEA	RAX,[RSI+RAX+CArcCtrl_COMPRESS]
	MOV	[RSI+CArcCtrl_NEXT_ENTRY],RAX
	INC	RDX
	CMP	[RSI+CArcCtrl_FREE_LIMIT],RDX
	JNE	.25
	INC	RCX
	MOV	[RSI+CArcCtrl_NEXT_BITS_IN_USE],RCX
	MOV	RAX,1
	SHL	RAX,CL
	MOV	[RSI+CArcCtrl_FREE_LIMIT],RAX
	JMP	.25
.05:	INC	RDX
	CMP	[RSI+CArcCtrl_FREE_LIMIT],RDX
	JNE	.10
	MOV	RDX,[RSI+CArcCtrl_MIN_TABLE_ENTRY]
.10:	MOV	RAX,[RSI+RDX*8+CArcCtrl_HASH]
	TEST	RAX,RAX
	JNZ	.05
	MOV	RDI,RDX
	SHL	RDI,4
	LEA	RDI,[RSI+RDI+CArcCtrl_COMPRESS]
	MOV	[RSI+CArcCtrl_NEXT_ENTRY],EDI
	MOVZX	RBX,WORD [RDI+CArcEntry_BASECODE]
	LEA	RCX,[RSI+RBX*8+CArcCtrl_HASH]
.15:	TEST	RCX,RCX
	JZ	.25
	MOV	RAX,[RCX+CArcEntry_NEXT]
	CMP	RDI,RAX
	JNE	.20
	MOV	RAX,[RDI+CArcEntry_NEXT]
	MOV	[RCX+CArcEntry_NEXT],RAX
	JMP	.25
.20:	MOV	RCX,RAX
	JMP	.15
.25:	MOV	[RSI+CArcCtrl_FREE_IDX],RDX
.30:	POP	RBX
	RET
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
