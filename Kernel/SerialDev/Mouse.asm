%include "Kernel/KernelA.inc"

GLOBAL GridInitHC,MsUpdateHC,MsSetHC,MsInitHC
GLOBAL MsHardPktReadHC,MsHardGetTypeHC,MsHardRstHC,KbdMsRstHC
EXTERN MsHardPktRead,MsHardGetTypeCpp,MsHardRst,KbdMsRst
GLOBAL MsHardSpeedSetHC,MsHardSetPreHC,MsHardSetPostHC,MsHardHndlrHC,MsHardSetHC
EXTERN GridInitCpp,MsUpdate,MsSetCpp,MsInit
EXTERN MsHardSpeedSet,MsHardSetPre,MsHardSetPost,MsHardHndlr,MsHardSet
GLOBAL MsHardDrvrInstallHC,KbdMsHndlrHC,KbdMsInitHC
EXTERN MsHardDrvrInstall,KbdMsHndlr,KbdMsInitCpp

SECTION .text
BITS 64
HC_KERNEL_FRAMES EXTERN
HOLYC_CPP GridInitHC,GridInitCpp,0
HOLYC_CPP MsUpdateHC,MsUpdate,5
HOLYC_CPP MsSetHC,MsSetCpp,5
HOLYC_CPP MsInitHC,MsInit,0
HOLYC_CPP MsHardPktReadHC,MsHardPktRead,0
HOLYC_CPP MsHardGetTypeHC,MsHardGetTypeCpp,0
HOLYC_CPP MsHardRstHC,MsHardRst,0,1
HOLYC_CPP MsHardSpeedSetHC,MsHardSpeedSet,0
HOLYC_CPP MsHardSetPreHC,MsHardSetPre,0
HOLYC_CPP MsHardSetPostHC,MsHardSetPost,0
HOLYC_CPP MsHardHndlrHC,MsHardHndlr,0
HOLYC_CPP MsHardSetHC,MsHardSet,5
HOLYC_CPP KbdMsRstHC,KbdMsRst,0
; Mouse.HC accepts a dummy argument for Spawn in KMain.HC.
HOLYC_CPP MsHardDrvrInstallHC,MsHardDrvrInstall,1,1
HOLYC_CPP KbdMsHndlrHC,KbdMsHndlr,2
HOLYC_CPP KbdMsInitHC,KbdMsInitCpp,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
