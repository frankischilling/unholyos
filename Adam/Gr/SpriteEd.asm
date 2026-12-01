%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL Sprite2SpriteQueHC,SpriteQue2SpriteHC,SpriteEdUpdateHC,SpriteEdTextHC
EXTERN Sprite2SpriteQueCpp,SpriteQue2SpriteCpp,SpriteEdUpdateCpp,SpriteEdTextCpp

HOLYC_CPP Sprite2SpriteQueHC,Sprite2SpriteQueCpp,1
HOLYC_CPP SpriteQue2SpriteHC,SpriteQue2SpriteCpp,2
HOLYC_CPP SpriteEdUpdateHC,SpriteEdUpdateCpp,3
HOLYC_CPP SpriteEdTextHC,SpriteEdTextCpp,2,1
