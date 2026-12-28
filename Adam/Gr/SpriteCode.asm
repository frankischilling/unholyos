%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL Code2SpriteElemHC,Code2SpriteHC,Code2SpriteBodyHC
EXTERN Code2SpriteElemCpp,Code2SpriteCpp,Code2SpriteBodyCpp

HOLYC_COMMAND Code2SpriteElemHC,Code2SpriteElemCpp,2
; A packed record uses the same (cc,type) frame and return sites.
GLOBAL Code2SpritePartHC
EXTERN Code2SpritePartCpp
Code2SpritePartHC:
	HC_FRAME_SETUP 2
	MOV	RDX,RBP
	LEA	RCX,[REL Code2SpriteElemHC.execute]
	CALL	Code2SpritePartCpp
	HC_FRAME_LEAVE
	RET	16

HOLYC_COMMAND Code2SpriteHC,Code2SpriteCpp,2
HOLYC_CPP Code2SpriteBodyHC,Code2SpriteBodyCpp,1
