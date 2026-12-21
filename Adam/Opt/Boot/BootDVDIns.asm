%include "Kernel/KernelA.inc"

SECTION .text
GLOBAL BootDVDInsHC,BootDVDInsBodyHC
EXTERN BootDVDInsCpp,BootDVDInsBodyCpp

HOLYC_CPP BootDVDInsHC,BootDVDInsCpp,1
HOLYC_CPP BootDVDInsBodyHC,BootDVDInsBodyCpp,1
EXTERN MakeAll
GLOBAL MakeAllDVDHC
HOLYC_CPP MakeAllDVDHC,MakeAll,0
SPRITE_DRAW_IMPORT BootInsDrv,DrvHC,1
SPRITE_DRAW_IMPORT BootInsMove,MoveHC,2
SPRITE_DRAW_IMPORT BootInsPutExcept,PutExceptHC,1
SPRITE_DRAW_IMPORT BootInsBeep,BeepHC,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
