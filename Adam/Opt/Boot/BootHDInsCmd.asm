%include "Kernel/KernelA.inc"

SECTION .text
GLOBAL BootHDInsHC,BootHDInsBodyHC
EXTERN BootHDInsCpp,BootHDInsBodyCpp

HOLYC_CPP BootHDInsHC,BootHDInsCpp,1
HOLYC_CPP BootHDInsBodyHC,BootHDInsBodyCpp,1
EXTERN MakeAll
GLOBAL MakeAllHDHC
HOLYC_CPP MakeAllHDHC,MakeAll,0
SPRITE_DRAW_IMPORT BootInsLoad,LoadHC,3
SPRITE_DRAW_IMPORT BootInsHDRecord,BootHDInsRecordHC,1
SPRITE_DRAW_IMPORT BootInsBlkDevType,Let2BlkDevTypeHC,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
