%include "Kernel/KernelA.inc"

GLOBAL GrHLineGuestHC,GrVLineGuestHC
EXTERN GrHLineGuestCpp,GrVLineGuestCpp,gr_hline_source,gr_vline_source

%define CDC_FLAGS       28
%define CDC_DEPTH_BUF   392
%define DCF_SCRN_BITMAP 0x4000

SECTION .text
BITS 64

%macro GR_DEPTH_GUEST 3
%1:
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
	MOV	R9,[RBP+56]
	HC_FRAME_CALL %2,6
	CMP	RAX,-1
	JE	.source
	RET	48
.source:
	JMP	[REL %3]
%endmacro

GR_DEPTH_GUEST GrHLineGuestHC,GrHLineGuestCpp,gr_hline_source
GR_DEPTH_GUEST GrVLineGuestHC,GrVLineGuestCpp,gr_vline_source

SECTION .note.GNU-stack noalloc noexec nowrite progbits
