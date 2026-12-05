%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL StreamDocHC,DocLineReadHC,DocLineWriteHC
EXTERN StreamDocCpp,DocLineReadCpp,DocLineWriteCpp

HOLYC_CPP StreamDocHC,StreamDocCpp,1
HOLYC_CPP DocLineReadHC,DocLineReadCpp,3
HOLYC_CPP DocLineWriteHC,DocLineWriteCpp,3
SPRITE_DRAW_IMPORT StreamDocLock,DocLockHC,1
SPRITE_DRAW_IMPORT StreamDocUnlock,DocUnlockHC,1
SPRITE_DRAW_IMPORT DocLineReadDoc,DocReadHC,2
SPRITE_DRAW_IMPORT DocLineTop,DocTopHC,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
