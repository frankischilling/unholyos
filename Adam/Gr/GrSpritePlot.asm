%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

BITS 64
SECTION .text
GLOBAL Sprite3HC,Sprite3BHC,DocSpriteHC,SpriteHC
GLOBAL Sprite3Mat4x4BHC,Sprite3XBHC,Sprite3YBHC,Sprite3ZBHC
GLOBAL SpriteExtentsHC,Sprite2DCHC,SpriteInterpolateHC
GLOBAL SpriteAngleBlend:function (SpriteAngleBlend.end-SpriteAngleBlend)
EXTERN Sprite3Cpp,Sprite3BCpp,DocSpriteCpp,SpriteCpp
EXTERN Sprite3Mat4x4BCpp,Sprite3XBCpp,Sprite3YBCpp,Sprite3ZBCpp
EXTERN SpriteExtentsCpp,Sprite2DCCpp,SpriteInterpolateCpp

HOLYC_CPP Sprite3HC,Sprite3Cpp,6
HOLYC_CPP Sprite3BHC,Sprite3BCpp,5
HOLYC_CPP Sprite3Mat4x4BHC,Sprite3Mat4x4BCpp,6
HOLYC_CPP Sprite3XBHC,Sprite3XBCpp,6
HOLYC_CPP Sprite3YBHC,Sprite3YBCpp,6
HOLYC_CPP Sprite3ZBHC,Sprite3ZBCpp,6
HOLYC_CPP SpriteExtentsHC,SpriteExtentsCpp,5
HOLYC_CPP Sprite2DCHC,Sprite2DCCpp,1
HOLYC_CPP SpriteInterpolateHC,SpriteInterpolateCpp,3

; Converting the second integer weight spills the first product to F64.
; The second product stays on the x87 stack through the addition.
SpriteAngleBlend:
	PUSH	RDX
	FILD	QWORD [RSP]
	FMUL	QWORD [RDI]
	FSTP	QWORD [RSP]
	PUSH	RCX
	FILD	QWORD [RSP]
	FMUL	QWORD [RSI]
	ADD	RSP,8
	FADD	QWORD [RSP]
	FDIV	DWORD [REL .scale]
	FSTP	QWORD [RSP]
	POP	RAX
	RET
.end:
.scale: DD 4294967296.0

HOLYC_CPP DocSpriteHC,DocSpriteCpp,3
HOLYC_CPP SpriteHC,SpriteCpp,2
