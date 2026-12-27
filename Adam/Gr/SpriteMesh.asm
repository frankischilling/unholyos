BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL MeshDrawItHC,MeshDrawFrameHC,MeshMPDrawItHC,MeshEditLoopHC,MeshCallHolyC4,MeshCallHolyC5
GLOBAL MeshGrPrint:function (MeshGrPrint.end-MeshGrPrint)
EXTERN MeshDrawItCpp,MeshDrawFrameCpp,MeshMPDrawItCpp,MeshEditLoopCpp,GrPrintHC

HOLYC_CPP MeshDrawItHC,MeshDrawItCpp,2
HOLYC_CPP MeshDrawFrameHC,MeshDrawFrameCpp,1
HOLYC_CPP MeshMPDrawItHC,MeshMPDrawItCpp,1
GLOBAL MeshQueuedDrawHC
EXTERN MeshQueuedDrawCpp
HOLYC_CPP MeshQueuedDrawHC,MeshQueuedDrawCpp,1
HOLYC_CPP MeshEditLoopHC,MeshEditLoopCpp,1
CALL_HOLYC_CALLBACK MeshCallHolyC4,4
CALL_HOLYC_CALLBACK MeshCallHolyC5,5

; These private HolyC functions use the frame and queue layouts in Gr.HH
; and SpriteMesh.HC. The caller supplies no byte count for MeshLoad.
%macro MESH_ENTRY 3
GLOBAL %1
EXTERN %2
HOLYC_CPP %1,%2,%3
%endmacro

MESH_ENTRY MeshVertexNewGuestHC,MeshVertexNew,4
MESH_ENTRY MeshTriNewGuestHC,MeshTriNew,5
MESH_ENTRY MeshVertexFindScrPtGuestHC,MeshVertexFindScrPt,3
MESH_ENTRY MeshVertexFindNumGuestHC,MeshVertexFindNum,2
MESH_ENTRY MeshTriDelGuestHC,MeshTriDel,2
MESH_ENTRY MeshVertexDelGuestHC,MeshVertexDel,2
MESH_ENTRY MeshFenceGuestHC,MeshFence,1
MESH_ENTRY MeshPolygonGuestHC,MeshPolygon,4
MESH_ENTRY MeshPrismGuestHC,MeshPrism,1
MESH_ENTRY MeshVertexSelAllGuestHC,MeshVertexSelAll,2
MESH_ENTRY MeshTriSelAllGuestHC,MeshTriSelAll,2
MESH_ENTRY MeshVertexIgnoreSetGuestHC,MeshVertexIgnoreSet,2
MESH_ENTRY MeshP0CaptureGuestHC,MeshP0Capture,1
MESH_ENTRY MeshP0OffsetGuestHC,MeshP0Offset,4
MESH_ENTRY MeshVertexSelRectGuestHC,MeshVertexSelRect,6
MESH_ENTRY MeshTriSelRectGuestHC,MeshTriSelRect,6
MESH_ENTRY MeshSelCntGuestHC,MeshSelCnt,1
MESH_ENTRY MeshSwapAxesGuestHC,MeshSwapAxes,3
MESH_ENTRY MeshInvertAxisGuestHC,MeshInvertAxis,2
MESH_ENTRY MeshTransformSelGuestHC,MeshTransformSelCpp,1
MESH_ENTRY MeshColorTrisGuestHC,MeshColorTris,1
MESH_ENTRY MeshRevTrisGuestHC,MeshRevTris,1
MESH_ENTRY MeshRecalcCxCyGuestHC,MeshRecalcCxCy,2
MESH_ENTRY MeshCurSnapGuestHC,MeshCurSnap,1
MESH_ENTRY MeshScaleZoomGuestHC,MeshScaleZoom,2
MESH_ENTRY MeshW2SGuestHC,MeshW2SCpp,2
MESH_ENTRY MeshS2WGuestHC,MeshS2WCpp,2
MESH_ENTRY MeshSetW2SGuestHC,MeshSetW2S,2
MESH_ENTRY MeshCursorWGuestHC,MeshCursorW,5
MESH_ENTRY MeshClipInitGuestHC,MeshClipInit,0
MESH_ENTRY MeshClipRstGuestHC,MeshClipRst,0
MESH_ENTRY MeshClipCopyGuestHC,MeshClipCopy,1
MESH_ENTRY MeshClipCutGuestHC,MeshClipCut,1
MESH_ENTRY MeshClipDelGuestHC,MeshClipDel,1
MESH_ENTRY MeshClipPasteGuestHC,MeshClipPaste,1
MESH_ENTRY MeshDrawGuestHC,MeshDrawGuestCpp,2
MESH_ENTRY MeshInitGuestHC,MeshInit,2
MESH_ENTRY MeshLoadGuestHC,MeshLoadCpp,2
MESH_ENTRY MeshSizeGuestHC,MeshSize,1
MESH_ENTRY MeshSaveGuestHC,MeshSave,2
MESH_ENTRY MeshCleanUpGuestHC,MeshCleanUp,1
MESH_ENTRY MeshUpdateMenuGuestHC,MeshUpdateMenu,1
MESH_ENTRY SpriteMeshEdGuestHC,SpriteMeshEdCpp,3

; The packed CMeshFrame can put mp_not_done_flags on a four-byte boundary.
GLOBAL MeshJobDone:function (MeshJobDone.end-MeshJobDone)
MeshJobDone:
		LOCK BTR QWORD [RDI],RSI
		RET
.end:

GLOBAL MeshJobsPending:function (MeshJobsPending.end-MeshJobsPending)
MeshJobsPending:
		MOV	RAX,[RDI]
		RET
.end:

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
.end:

SECTION .rodata
MeshStatus:	DB	"%6.3f%% (%d,%d,%d)",0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
