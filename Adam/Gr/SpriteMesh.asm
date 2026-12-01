BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL MeshDrawItHC,MeshDrawFrameHC,MeshMPDrawItHC,MeshEditLoopHC,MeshGrPrint,MeshCallHolyC4,MeshCallHolyC5
EXTERN MeshDrawItCpp,MeshDrawFrameCpp,MeshMPDrawItCpp,MeshEditLoopCpp,GrPrintHC

HOLYC_CPP MeshDrawItHC,MeshDrawItCpp,2
HOLYC_CPP MeshDrawFrameHC,MeshDrawFrameCpp,1
HOLYC_CPP MeshMPDrawItHC,MeshMPDrawItCpp,1
HOLYC_CPP MeshEditLoopHC,MeshEditLoopCpp,1
CALL_HOLYC_CALLBACK MeshCallHolyC4,4
CALL_HOLYC_CALLBACK MeshCallHolyC5,5

SPRITE_DRAW_IMPORT MeshCtrlFindUnique,CtrlFindUniqueHC,2
SPRITE_DRAW_IMPORT MeshMat4x4IdentNew,Mat4x4IdentNewHC,1
SPRITE_DRAW_IMPORT MeshMat4x4RotX,Mat4x4RotXHC,2
SPRITE_DRAW_IMPORT MeshMat4x4RotY,Mat4x4RotYHC,2
SPRITE_DRAW_IMPORT MeshMat4x4RotZ,Mat4x4RotZHC,2
SPRITE_DRAW_IMPORT MeshMat4x4Scale,Mat4x4ScaleHC,2
SPRITE_DRAW_IMPORT MeshCtrlInside,CtrlInsideHC,3
SPRITE_DRAW_IMPORT MeshFramePtr,FramePtrHC,2
SPRITE_DRAW_IMPORT MeshFramePtrAdd,FramePtrAddHC,3
SPRITE_DRAW_IMPORT MeshFramePtrDel,FramePtrDelHC,2
SPRITE_DRAW_IMPORT MeshJobQue,JobQueHC,8
SPRITE_DRAW_IMPORT MeshJobResGet,JobResGetHC,1
SPRITE_DRAW_IMPORT MeshTaskDerivedValsUpdate,TaskDerivedValsUpdateHC,2
SPRITE_DRAW_IMPORT MeshGridInit,GridInitHC,0
SPRITE_DRAW_IMPORT MeshYield,YieldHC,0
SPRITE_DRAW_IMPORT MeshGrLine,GrLineHC,7
SPRITE_DRAW_IMPORT MeshGrFillTri0,GrFillTri0HC,4
SPRITE_DRAW_IMPORT MeshDCDepthBufAlloc,DCDepthBufAllocHC,1
SPRITE_DRAW_IMPORT MeshD3I32Norm,D3I32NormHC,1
SPRITE_DRAW_IMPORT MeshGrCircle,GrCircleHC,7
SPRITE_DRAW_IMPORT MeshMenuPush,MenuPushHC,1
SPRITE_DRAW_IMPORT MeshMenuPop,MenuPopHC,0
SPRITE_DRAW_IMPORT MeshMenuEntryFind,MenuEntryFindHC,2
SPRITE_DRAW_IMPORT MeshViewAnglesNew,ViewAnglesNewHC,1
SPRITE_DRAW_IMPORT MeshViewAnglesDel,ViewAnglesDelHC,1
SPRITE_DRAW_IMPORT MeshWinBorder,WinBorderHC,2
SPRITE_DRAW_IMPORT MeshPopUp2,PopUp2HC,6
SPRITE_DRAW_IMPORT MeshPopUpColorLighting,PopUpColorLightingHC,1
SPRITE_DRAW_IMPORT MeshNoise,NoiseHC,3
SPRITE_DRAW_IMPORT MeshBeep,BeepHC,2
SPRITE_DRAW_IMPORT MeshFreq2Ona,Freq2OnaHC,1

MeshGrPrint:
		PUSH	R8
		PUSH	RCX
		PUSH	RDX
		PUSH	RSI
		PUSH	4
		LEA	RAX,[REL MeshStatus]
		PUSH	RAX
		PUSH	0
		PUSH	0
		PUSH	RDI
		CALL	GrPrintHC
		ADD	RSP,9*8
		RET

SECTION .rodata
MeshStatus:	DB	"%6.3f%% (%d,%d,%d)",0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
