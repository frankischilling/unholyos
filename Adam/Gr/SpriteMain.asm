BITS 64
SECTION .text

; Pass the drawing calls through the existing HolyC exports. Each callee
; returns with its fixed arguments removed from the stack.
%macro SPRITE_DRAW_IMPORT 3
GLOBAL %1
EXTERN %2
%1:
%if %3>6
		LEA	R11,[RSP+8]
%assign %%arg %3-7
%rep %3-6
		PUSH	QWORD [R11+%%arg*8]
%assign %%arg %%arg-1
%endrep
%endif
%if %3>=6
		PUSH	R9
%endif
%if %3>=5
		PUSH	R8
%endif
%if %3>=4
		PUSH	RCX
%endif
%if %3>=3
		PUSH	RDX
%endif
%if %3>=2
		PUSH	RSI
%endif
%if %3>=1
		PUSH	RDI
%endif
		CALL	%2
		RET
%endmacro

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

GLOBAL SpriteGrPrint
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

GLOBAL SpriteGrPrint3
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

SECTION .note.GNU-stack noalloc noexec nowrite progbits
