%include "Kernel/KernelA.inc"

GLOBAL GrHLineGuestHC,GrVLineGuestHC
EXTERN GrHLineGuestCpp,GrVLineGuestCpp,gr_hline_source,gr_vline_source

SECTION .text
BITS 64

%macro GR_DEPTH_GUEST 3
%1:
	HC_FRAME_SETUP 6
	HC_FRAME_STACK 6,1
	CALL	%2
	HC_FRAME_LEAVE
	CMP	RAX,-1
	JE	.source
	RET	48
.source:
	JMP	[REL %3]
.execute:
	; IntDivZero walks the active GrHLine or GrVLine frame.
	PUSH	RBP
	MOV	RBP,RDX
	MOV	RAX,RDI
	CQO
	IDIV	RSI
	POP	RBP
	RET
%endmacro

GR_DEPTH_GUEST GrHLineGuestHC,GrHLineGuestCpp,gr_hline_source
GR_DEPTH_GUEST GrVLineGuestHC,GrVLineGuestCpp,gr_vline_source

SECTION .note.GNU-stack noalloc noexec nowrite progbits
