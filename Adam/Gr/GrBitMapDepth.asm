%include "Kernel/KernelA.inc"

GLOBAL GrHLineGuestHC
EXTERN GrHLineFlatCpp,gr_hline_source

%define CDC_FLAGS       28
%define CDC_DEPTH_BUF   392
%define DCF_SCRN_BITMAP 0x4000

SECTION .text
BITS 64

GrHLineGuestHC:
	MOV	RAX,[RSP+40]
	CMP	RAX,[RSP+48]
	JNE	.source
	MOV	RAX,[RSP+8]
	TEST	RAX,RAX
	JZ	.source
	TEST	DWORD [RAX+CDC_FLAGS],DCF_SCRN_BITMAP
	JNZ	.source
	CMP	QWORD [RAX+CDC_DEPTH_BUF],0
	JE	.source
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RDX,[RBP+32]
	MOV	RCX,[RBP+40]
	MOV	R8,[RBP+48]
	HC_FRAME_CALL GrHLineFlatCpp,6
	CMP	RAX,-1
	JE	.source
	RET	48
.source:
	JMP	[REL gr_hline_source]

SECTION .note.GNU-stack noalloc noexec nowrite progbits
