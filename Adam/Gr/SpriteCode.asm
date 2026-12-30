%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL SpriteElem2CodeHC,Sprite2CodeHC
EXTERN SpriteElem2CodeCpp,Sprite2CodeCpp
HOLYC_COMMAND SpriteElem2CodeHC,SpriteElem2CodeCpp,2,0,HC_CALL_PRINT
HOLYC_COMMAND Sprite2CodeHC,Sprite2CodeCpp,2

GLOBAL Code2SpriteElemHC,Code2SpriteHC,Code2SpriteBodyHC
EXTERN Code2SpriteElemCpp,Code2SpriteCpp,Code2SpriteBodyCpp

HOLYC_COMMAND Code2SpriteElemHC,Code2SpriteElemCpp,2
; A packed record uses the same (cc,type) frame and return sites.
GLOBAL Code2SpritePartHC:function (Code2SpritePartHC.end-Code2SpritePartHC)
EXTERN Code2SpritePartCpp
Code2SpritePartHC:
	HC_FRAME_SETUP 2
	MOV	RDX,RBP
	LEA	RCX,[REL Code2SpriteElemHC.execute]
	CALL	Code2SpritePartCpp
	HC_FRAME_LEAVE
	RET	16
.end:

HOLYC_COMMAND Code2SpriteHC,Code2SpriteCpp,2
; The editor also needs to know whether LexFilePop consumed the draft.
GLOBAL Code2SpriteEditHC
EXTERN Code2SpriteEditCpp
HOLYC_COMMAND Code2SpriteEditHC,Code2SpriteEditCpp,3,0,0,Code2SpriteHC
HOLYC_CPP Code2SpriteBodyHC,Code2SpriteBodyCpp,1
