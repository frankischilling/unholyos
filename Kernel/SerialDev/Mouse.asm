%include "Kernel/KernelA.inc"

GLOBAL GridInitHC,MsUpdateHC,MsSetHC,MsInitHC
GLOBAL MsHardSpeedSetHC,MsHardSetPreHC,MsHardSetPostHC,MsHardHndlrHC,MsHardSetHC
EXTERN GridInitCpp,MsUpdate,MsSetCpp,MsInit
EXTERN MsHardSpeedSet,MsHardSetPre,MsHardSetPost,MsHardHndlr,MsHardSet

SECTION .text
BITS 64
HOLYC_CPP GridInitHC,GridInitCpp,0
HOLYC_CPP MsUpdateHC,MsUpdate,5
HOLYC_CPP MsSetHC,MsSetCpp,5
HOLYC_CPP MsInitHC,MsInit,0
HOLYC_CPP MsHardSpeedSetHC,MsHardSpeedSet,0
HOLYC_CPP MsHardSetPreHC,MsHardSetPre,0
HOLYC_CPP MsHardSetPostHC,MsHardSetPost,0
HOLYC_CPP MsHardHndlrHC,MsHardHndlr,0
HOLYC_CPP MsHardSetHC,MsHardSet,5

SECTION .note.GNU-stack noalloc noexec nowrite progbits
