%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

BITS 64
SECTION .text
GLOBAL GrPlot0HC,GrPeek0HC,GrPutCharHC,GrPrintHC,GrVPrintHC,GrRectHC,GrHLineHC
GLOBAL GrVLineHC
EXTERN GrPlot0Cpp,GrPeek0Cpp,GrPutCharCpp,GrRectCpp
EXTERN StrPrintJoinHC,_FREE
EXTERN GrHLineCpp,GrVLineCpp
GLOBAL GrBlotHC,GrBitMap4ToBitMap8HC,DCDiffHC
GLOBAL GrBitMap1ToBitMap8HC,GrRayLenMinusHC,GrRayLenHC
EXTERN GrBlotGuestCpp,GrBitMap4ToBitMap8,DCDiffGuestCpp
EXTERN GrBitMap1ToBitMap8,GrRayLenMinus,GrRayLen

%undef HC_SHARED_RETURNS
HOLYC_CPP GrPlot0HC,GrPlot0Cpp,3
HOLYC_CPP GrPeek0HC,GrPeek0Cpp,3
%define HC_SHARED_RETURNS
HOLYC_CPP GrBlotHC,GrBlotGuestCpp,4
HOLYC_CPP GrBitMap4ToBitMap8HC,GrBitMap4ToBitMap8,4
HOLYC_CPP GrBitMap1ToBitMap8HC,GrBitMap1ToBitMap8,4
HOLYC_COMMAND DCDiffHC,DCDiffGuestCpp,2,0,HC_CALL_USER
%undef HC_SHARED_RETURNS
HOLYC_CPP GrPutCharHC,GrPutCharCpp,4
%define HC_SHARED_RETURNS
GR_PRINT GrPrintHC,GrPutSHC
GR_PRINT GrVPrintHC,GrVPutSHC
%undef HC_SHARED_RETURNS
HOLYC_CPP GrRectHC,GrRectCpp,5
HOLYC_CPP GrHLineHC,GrHLineCpp,6
HOLYC_CPP GrVLineHC,GrVLineCpp,6
%define HC_SHARED_RETURNS
HOLYC_CPP GrRayLenMinusHC,GrRayLenMinus,3
HOLYC_CPP GrRayLenHC,GrRayLen,5

GLOBAL GrProbabilityRay8:function (GrProbabilityRay8.end-GrProbabilityRay8)
; GrRayLen has accepted a complete cell. Sample once per pixel in
; scan order, including the right-to-left half of the ray.
GrProbabilityRay8:
	PUSH	RBX
	MOVZX	R9D,CL
	MOVZX	R10D,CX
	SHR	R10D,8
	MOV	RCX,RDX
	MOV	R8,[FS:0]
	MOV	EBX,8
.pixel:
	RAND_STEP R8,LIN_CONGRUE_A,LIN_CONGRUE_C,R11
	MOVZX	EAX,AX
	CMP	RAX,[RCX]
	MOV	EAX,R9D
	CMOVB	EAX,R10D
	MOV	[RDI],AL
	ADD	RDI,RSI
	DEC	EBX
	JNZ	.pixel
	POP	RBX
	RET
.end:

GLOBAL GrPutSHC,GrVPutSHC
EXTERN GrPutS,GrVPutS
HOLYC_CPP GrPutSHC,GrPutS,4
HOLYC_CPP GrVPutSHC,GrVPutS,4

; The original signed distance can wrap below zero. IDIV preserves
; the divide exception when the 32.32 numerator is I64_MIN and dx is -1.
GLOBAL GrSpanSlope:function (GrSpanSlope.end-GrSpanSlope)
GrSpanSlope:
	MOV	RAX,RDI
	CQO
	IDIV	RSI
	RET
.end:

GLOBAL GrProbabilityDepthSpan:function (GrProbabilityDepthSpan.end-GrProbabilityDepthSpan)

; GrBitMap.HC, GrHLine and GrVLine. Draw one visible run, taking a
; sample even if depth rejects the pixel. GrSpan advances the seed
; through covered cells and consumes the extra sample at the end.
; SysV arguments are pixels, depth, count, stride, z, dz, probability
; address and packed primary and alternate colors.
GrProbabilityDepthSpan:
	PUSH	RBX
	PUSH	RBP
	PUSH	R12
	PUSH	R13
	PUSH	R14
	PUSH	R15
	MOV	R10,RDX
	MOV	R11,RCX
	MOV	RBX,[RSP+56]
	MOVZX	R15D,WORD [RSP+64]
	MOV	RBP,LIN_CONGRUE_A
	MOV	R12,LIN_CONGRUE_C
	MOV	R13,[FS:0]
	XOR	R14D,R14D
.pixel:
	RAND_STEP R13,RBP,R12,RCX
	MOVZX	EAX,AX
	MOV	ECX,R15D
	SHR	ECX,8
	CMP	RAX,[RBX]
	CMOVAE	ECX,R15D
	MOV	RDX,R8
	SHR	RDX,32
	TEST	EDX,EDX
	JS	.next
	CMP	EDX,[RSI]
	JG	.next
	MOV	[RSI],EDX
	MOV	[RDI],CL
	INC	R14
.next:
	ADD	RDI,R11
	LEA	RSI,[RSI+R11*4]
	ADD	R8,R9
	DEC	R10
	JNZ	.pixel
	MOV	RAX,R14
	POP	R15
	POP	R14
	POP	R13
	POP	R12
	POP	RBP
	POP	RBX
	RET
.end:
