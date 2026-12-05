%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL StreamDocHC
EXTERN StreamDocCpp

HOLYC_CPP StreamDocHC,StreamDocCpp,1
SPRITE_DRAW_IMPORT StreamDocLock,DocLockHC,1
SPRITE_DRAW_IMPORT StreamDocUnlock,DocUnlockHC,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
