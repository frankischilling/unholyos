%include "Kernel/KernelA.inc"

GLOBAL GrPeekHC
EXTERN GrPeekCpp

%define CDC_WIDTH	16
%define CDC_WIDTH_INTERNAL	20
%define CDC_HEIGHT	24
%define CDC_FLAGS	28
%define CDC_BODY	384
%define DCF_SCRN_BITMAP	0x4000

SECTION .text
BITS 64

; Read an off-screen bitmap without switching calling conventions.
; Null and window device contexts use the same clipping and occlusion logic
; as C++ callers.
GrPeekHC:
	MOV	RAX,[RSP+8]
	TEST	RAX,RAX
	JZ	GrPeekWindowHC
	TEST	DWORD [RAX+CDC_FLAGS],DCF_SCRN_BITMAP
	JNZ	GrPeekWindowHC
	MOV	ECX,[RAX+CDC_WIDTH]
	TEST	ECX,ECX
	JLE	.outside
	CMP	[RSP+16],RCX
	JAE	.outside
	MOV	EDX,[RAX+CDC_HEIGHT]
	TEST	EDX,EDX
	JLE	.outside
	CMP	[RSP+24],RDX
	JAE	.outside
	MOVSXD	RCX,DWORD [RAX+CDC_WIDTH_INTERNAL]
	IMUL	RCX,[RSP+24]
	ADD	RCX,[RSP+16]
	MOV	RAX,[RAX+CDC_BODY]
	TEST	RAX,RAX
	JZ	.outside
	MOVZX	EAX,BYTE [RAX+RCX]
	RET	24
.outside:
	MOV	RAX,-1
	RET	24

HOLYC_CPP GrPeekWindowHC,GrPeekCpp,3
