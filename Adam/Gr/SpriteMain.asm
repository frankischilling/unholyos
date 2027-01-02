BITS 64
%include "Kernel/KernelA.inc"
SECTION .text
EXTERN _MALLOC,_FREE

GLOBAL PopUpSpriteMainHC,PopUpExtentsHC,SpriteScrnInitHC,SMLineHC,SMArrowHC
GLOBAL SMPlanarSymmetryHC,SMRectHC,SMScrnBitMapHC,SMCircleHC,SMEllipseHC
GLOBAL SMPolygonHC,SMPolyLineFamilyHC,SMPolyPointHC,SMTextFamilyHC
GLOBAL SMBitMapHC,SMMeshHC,SMShiftableMeshHC,SMTaskTitleSetHC
GLOBAL SpriteMainEdHC,EdSpriteInsHC,EdSpriteEdHC
EXTERN PopUpSpriteMainCpp,PopUpExtentsCpp,SpriteScrnInitCpp,SMLineCpp
EXTERN SMArrowCpp,SMPlanarSymmetryCpp,SMRectCpp,SMScrnBitMapCpp,SMCircleCpp
EXTERN SMEllipseCpp,SMPolygonCpp,SMPolyLineFamilyCpp,SMPolyPointCpp
EXTERN SMTextFamilyCpp,SMBitMapCpp,SMMeshCpp,SMShiftableMeshCpp
EXTERN SMTaskTitleSetCpp,SpriteMainEdCpp,EdSpriteInsCpp,EdSpriteEdCpp

HOLYC_CPP PopUpSpriteMainHC,PopUpSpriteMainCpp,4
HOLYC_CPP PopUpExtentsHC,PopUpExtentsCpp,4,1
HOLYC_CPP SpriteScrnInitHC,SpriteScrnInitCpp,3
HOLYC_CPP SMLineHC,SMLineCpp,6
HOLYC_CPP SMArrowHC,SMArrowCpp,6
HOLYC_CPP SMPlanarSymmetryHC,SMPlanarSymmetryCpp,5
HOLYC_CPP SMRectHC,SMRectCpp,6
HOLYC_CPP SMScrnBitMapHC,SMScrnBitMapCpp,8
HOLYC_CPP SMCircleHC,SMCircleCpp,6
HOLYC_CPP SMEllipseHC,SMEllipseCpp,6
HOLYC_CPP SMPolygonHC,SMPolygonCpp,7
HOLYC_CPP SMPolyLineFamilyHC,SMPolyLineFamilyCpp,7
HOLYC_CPP SMPolyPointHC,SMPolyPointCpp,6
HOLYC_CPP SMTextFamilyHC,SMTextFamilyCpp,12
HOLYC_CPP SMBitMapHC,SMBitMapCpp,16
HOLYC_CPP SMMeshHC,SMMeshCpp,4
HOLYC_CPP SMShiftableMeshHC,SMShiftableMeshCpp,8
HOLYC_CPP SMTaskTitleSetHC,SMTaskTitleSetCpp,1
HOLYC_COMMAND SpriteMainEdHC,SpriteMainEdCpp,1
HOLYC_COMMAND EdSpriteInsHC,EdSpriteInsCpp,1,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND EdSpriteEdHC,EdSpriteEdCpp,1,0,HC_CALL_PRINT_HEAP

; Native key dispatch can enter without a DocPutKey frame.
GLOBAL SpriteResourceOpen:function (SpriteResourceOpen.end-SpriteResourceOpen)
CALL_HOLYC_CALLBACK SpriteResourceOpen,1
.end:

SPRITE_DRAW_IMPORT SpriteDCRst,DCRstHC,1
SPRITE_DRAW_IMPORT SpriteDCSymmetry3Set,DCSymmetry3SetHC,10
SPRITE_DRAW_IMPORT SpriteGrLine3,GrLine3HC,9
SPRITE_DRAW_IMPORT SpriteGrArrow3,GrArrow3HC,10
SPRITE_DRAW_IMPORT SpriteGrRect3,GrRect3HC,6
SPRITE_DRAW_IMPORT SpriteGrCircle3,GrCircle3HC,8
SPRITE_DRAW_IMPORT SpriteGrEllipse3,GrEllipse3HC,10
SPRITE_DRAW_IMPORT SpriteGrRegPoly3,GrRegPoly3HC,11
SPRITE_DRAW_IMPORT SpritePopUpColor,PopUpColorHC,3
SPRITE_DRAW_IMPORT SpritePopUpColorDither,PopUpColorDitherHC,1
SPRITE_DRAW_IMPORT SpritePopUpTransform,PopUpTransformHC,1
SPRITE_DRAW_IMPORT SpriteDCScrnCapture,DCScrnCaptureHC,2
SPRITE_DRAW_IMPORT SpriteDCExt,DCExtHC,6
SPRITE_DRAW_IMPORT SpriteDCColorChg,DCColorChgHC,3
SPRITE_DRAW_IMPORT SpriteGrScaleZoom,GrScaleZoomHC,1
SPRITE_DRAW_IMPORT SpriteGrTextBox3,GrTextBox3HC,6
SPRITE_DRAW_IMPORT SpriteGrTextDiamond3,GrTextDiamond3HC,6
SPRITE_DRAW_IMPORT SpriteGrPeek,GrPeekHC,3
SPRITE_DRAW_IMPORT Sprite3Draw,Sprite3HC,6
SPRITE_DRAW_IMPORT SpriteExtentsDraw,SpriteExtentsHC,5
SPRITE_DRAW_IMPORT SpriteGrBlot,GrBlotHC,4
SPRITE_DRAW_IMPORT SpriteGrPlot,GrPlotHC,3
SPRITE_DRAW_IMPORT SpriteGrPlot3,GrPlot3HC,4
SPRITE_DRAW_IMPORT SpriteGrFloodFill,GrFloodFillHC,6
SPRITE_DRAW_IMPORT SpriteDCCopy,DCCopyHC,2
SPRITE_DRAW_IMPORT SpriteColor2Str,Color2StrHC,2
SPRITE_DRAW_IMPORT SpriteGRWrite,GRWriteHC,3
SPRITE_DRAW_IMPORT SpriteDocForm,DocFormHC,5

GLOBAL SpriteGrPrint:function (SpriteGrPrint.end-SpriteGrPrint)
EXTERN GrPrintHC
SpriteGrPrint:
		PUSH	R8
		PUSH	1
		PUSH	RCX
		PUSH	RDX
		PUSH	RSI
		PUSH	RDI
		CALL	GrPrintHC
		ADD	RSP,6*8
		RET
.end:

GLOBAL SpriteGrPrint3:function (SpriteGrPrint3.end-SpriteGrPrint3)
EXTERN GrPrint3HC
SpriteGrPrint3:
		; The variadic HolyC entry leaves all seven slots for its caller.
		PUSH	R9
		PUSH	1
		PUSH	R8
		PUSH	RCX
		PUSH	RDX
		PUSH	RSI
		PUSH	RDI
		CALL	GrPrint3HC
		ADD	RSP,7*8
		RET
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
