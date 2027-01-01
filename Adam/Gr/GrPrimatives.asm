%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL GrClampHC,GrPlotHC,GrFloodFillHC,GrFillCircleHC,GrPlot3BHC,GrPlot3HC
GLOBAL GrLineHC,GrCircleHC,GrEllipseHC,GrRegPolyHC,Gr2BezierHC,Gr3BezierHC
GLOBAL Gr2BSplineHC,Gr3BSplineHC,GrLine3HC,GrPutChar3HC,GrPrint3HC,GrVPrint3HC
GLOBAL GrEllipse3HC,GrCircle3HC,GrRegPoly3HC,GrFloodFill3HC,GrBlot3HC
GLOBAL Gr2Bezier3HC,Gr3Bezier3HC,Gr2BSpline3HC,Gr3BSpline3HC,GrFillTri0HC
EXTERN GrClampCpp,GrPlotCpp,GrFloodFillGuestCpp,GrFillCircleCpp,GrPlot3BCpp,GrPlot3Cpp
EXTERN GrLineCpp,GrCircleCpp,GrEllipseCpp,GrRegPolyCpp,Gr2BezierCpp,Gr3BezierCpp
EXTERN Gr2BSplineCpp,Gr3BSplineCpp,GrLine3Cpp,GrPutChar3Cpp
EXTERN GrPrintHC,GrVPrintHC,StrPrintJoinHC,_FREE
EXTERN GrEllipse3Cpp,GrCircle3Cpp,GrRegPoly3Cpp,GrFloodFill3GuestCpp
EXTERN GrBlot3Cpp,Gr2Bezier3Cpp,Gr3Bezier3Cpp,Gr2BSpline3Cpp,Gr3BSpline3Cpp
EXTERN GrFillTri0Cpp
GLOBAL GrPeekHC,GrLineGuestHC,GrBlot3GuestHC
GLOBAL DCClipLineHC,GrPlot1HC,GrFloodFillRayHC,GrFillSemiCircleHC
GLOBAL GrLinePlot0HC,GrLinePlotHC,GrLineFat3HC
EXTERN DCClipLine,GrPlot1,GrFloodFillRay,GrFillSemiCircle,GrLinePlot0,GrLinePlot
EXTERN GrLineFat3Cpp
EXTERN GrPeekCpp,gr_line_source
EXTERN GrBlot3GuestCpp,gr_blot3_source

%define CDC_WIDTH	16
%define CDC_WIDTH_INTERNAL	20
%define CDC_HEIGHT	24
%define CDC_FLAGS	28
%define CDC_TRANSFORM	232
%define DCF_TRANSFORMATION	0x100
%define CDC_BODY	384
%define DCF_SCRN_BITMAP	0x4000

SECTION .text
BITS 64

HOLYC_CPP GrClampHC,GrClampCpp,7
HOLYC_CPP DCClipLineHC,DCClipLine,7,1
%undef HC_SHARED_RETURNS
HOLYC_CPP GrPlotHC,GrPlotCpp,3
%define HC_SHARED_RETURNS
HOLYC_CPP GrPlot1HC,GrPlot1,3,1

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
HOLYC_COMMAND GrFloodFillRayHC,GrFloodFillRay,5,0,HC_CALL_USER
HOLYC_COMMAND GrFloodFillHC,GrFloodFillGuestCpp,6,0,HC_CALL_USER
HOLYC_CPP GrFillSemiCircleHC,GrFillSemiCircle,6
HOLYC_CPP GrFillCircleHC,GrFillCircleCpp,5
%undef HC_SHARED_RETURNS
HOLYC_CPP GrPlot3BHC,GrPlot3BCpp,4,1
HOLYC_CPP GrPlot3HC,GrPlot3Cpp,4,1
%define HC_SHARED_RETURNS
HOLYC_CPP GrLinePlot0HC,GrLinePlot0,4,1
HOLYC_CPP GrLinePlotHC,GrLinePlot,4,1
%undef HC_SHARED_RETURNS
HOLYC_CPP GrLineHC,GrLineCpp,7
%define HC_SHARED_RETURNS
HOLYC_CPP GrCircleHC,GrCircleCpp,7,1
HOLYC_CPP GrEllipseHC,GrEllipseCpp,9,1
HOLYC_CPP GrRegPolyHC,GrRegPolyCpp,10,1
HOLYC_CPP Gr2BezierHC,Gr2BezierCpp,2,1
HOLYC_CPP Gr3BezierHC,Gr3BezierCpp,2,1
HOLYC_CPP Gr2BSplineHC,Gr2BSplineCpp,4,1
HOLYC_CPP Gr3BSplineHC,Gr3BSplineCpp,4,1
HOLYC_CPP GrLineFat3HC,GrLineFat3Cpp,9
HOLYC_CPP GrLine3HC,GrLine3Cpp,9,1
HOLYC_CPP GrPutChar3HC,GrPutChar3Cpp,5,1
GR_PRINT GrPrint3HC,GrPrintHC,1
GR_PRINT GrVPrint3HC,GrVPrintHC,1
HOLYC_CPP GrEllipse3HC,GrEllipse3Cpp,10,1
HOLYC_CPP GrCircle3HC,GrCircle3Cpp,8,1
HOLYC_CPP GrRegPoly3HC,GrRegPoly3Cpp,11,1
HOLYC_COMMAND GrFloodFill3HC,GrFloodFill3GuestCpp,5,0,HC_CALL_USER
HOLYC_CPP GrBlot3HC,GrBlot3Cpp,5
HOLYC_CPP Gr2Bezier3HC,Gr2Bezier3Cpp,2,1
HOLYC_CPP Gr3Bezier3HC,Gr3Bezier3Cpp,2,1
HOLYC_CPP Gr2BSpline3HC,Gr2BSpline3Cpp,4
HOLYC_CPP Gr3BSpline3HC,Gr3BSpline3Cpp,4,1
HOLYC_CPP GrFillTri0HC,GrFillTri0Cpp,4

GrLineGuestHC:
	CMP	QWORD [RSP+8],0
	JNE	GrLineHC
	; An explicit null is different from the gr.dc default argument.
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
