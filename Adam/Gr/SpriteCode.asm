%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL Code2SpriteElemHC,Code2SpriteHC,Code2SpriteBodyHC
EXTERN Code2SpriteElemCpp,Code2SpriteCpp,Code2SpriteBodyCpp

HOLYC_CPP Code2SpriteElemHC,Code2SpriteElemCpp,2
HOLYC_CPP Code2SpriteHC,Code2SpriteCpp,2
HOLYC_CPP Code2SpriteBodyHC,Code2SpriteBodyCpp,1
