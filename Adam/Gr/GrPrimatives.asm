%include "Kernel/KernelA.inc"

GLOBAL GrPeekHC,GrLineGuestHC,GrBlot3GuestHC
GLOBAL GrFloodFillGuestHC
GLOBAL DCClipLineHC,GrPlot1HC,GrFloodFillRayHC,GrFillSemiCircleHC
GLOBAL GrLinePlot0HC,GrLinePlotHC,GrLineFat3HC
EXTERN DCClipLine,GrPlot1,GrFloodFillRay,GrFillSemiCircle,GrLinePlot0,GrLinePlot
EXTERN GrLineFat3Cpp
EXTERN GrPeekCpp,GrLineHC,GrLineSolidCpp,gr_line_source
EXTERN GrBlot3HC,GrBlot3GuestCpp,gr_blot3_source
EXTERN GrFloodFillHC,GrFloodFillGuestCpp,gr_flood_fill_source

%define CDC_WIDTH	16
%define CDC_WIDTH_INTERNAL	20
%define CDC_HEIGHT	24
%define CDC_FLAGS	28
%define CDC_BODY	384
%define DCF_SCRN_BITMAP	0x4000

SECTION .text
BITS 64

HOLYC_CPP DCClipLineHC,DCClipLine,7,1
HOLYC_CPP GrPlot1HC,GrPlot1,3,1
HOLYC_CPP GrFloodFillRayHC,GrFloodFillRay,5
HOLYC_CPP GrFillSemiCircleHC,GrFillSemiCircle,6
HOLYC_CPP GrLinePlot0HC,GrLinePlot0,4,1
HOLYC_CPP GrLinePlotHC,GrLinePlot,4,1
HOLYC_CPP GrLineFat3HC,GrLineFat3Cpp,9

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

GrLineGuestHC:
	MOV	RAX,[RSP+8]
	TEST	RAX,RAX
	JZ	.source
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RDX,[RBP+32]
	MOV	RCX,[RBP+40]
	MOV	R8,[RBP+48]
	MOV	R9,[RBP+56]
	HC_FRAME_CALL GrLineSolidCpp,7
	CMP	RAX,-1
	JE	.source
	RET	56
.source:
	MOV	RAX,[REL gr_line_source]
	TEST	RAX,RAX
	JZ	GrLineHC
	JMP	RAX

GrBlot3GuestHC:
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RDX,[RBP+32]
	MOV	RCX,[RBP+40]
	MOV	R8,[RBP+48]
	HC_FRAME_CALL GrBlot3GuestCpp,5
	CMP	RAX,-1
	JE	.source
	RET	40
.source:
	MOV	RAX,[REL gr_blot3_source]
	TEST	RAX,RAX
	JZ	GrBlot3HC
	JMP	RAX

GrFloodFillGuestHC:
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RDX,[RBP+32]
	MOV	RCX,[RBP+40]
	MOV	R8,[RBP+48]
	MOV	R9,[RBP+56]
	HC_FRAME_CALL GrFloodFillGuestCpp,6
	CMP	RAX,-1
	JE	.source
	RET	48
.source:
	MOV	RAX,[REL gr_flood_fill_source]
	TEST	RAX,RAX
	JZ	GrFloodFillHC
	JMP	RAX
