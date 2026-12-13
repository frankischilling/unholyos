%include "Kernel/KernelA.inc"

GLOBAL DrawProgressBarsHC,DrawWinGridHC,WinGridHC
GLOBAL CtrlAltGHC,ExtendedASCIIHC,CtrlAltAHC
GLOBAL WinScrollNullHC,WinScrollRestoreHC,DrawMsHC
GLOBAL WinFinalUpdateHC,WinMsUpdateHC,WinRefocusHC
GLOBAL WinOnTopWindowsHC,WinToTopHC,WinFocusHC
GLOBAL WinHorzHC,WinVertHC,WinTileHorzHC
GLOBAL WinTileVertHC,WinMaxHC,WinBorderHC

EXTERN DrawProgressBars,DrawWinGrid,WinGridCpp
EXTERN CtrlAltGCpp,ExtendedASCIICpp,CtrlAltACpp
EXTERN WinScrollNullCpp,WinScrollRestoreCpp,DrawMs
EXTERN WinFinalUpdateCpp,WinMsUpdate,WinRefocusCpp
EXTERN WinOnTopWindows,WinToTopCpp,WinFocusCpp
EXTERN WinHorzCpp,WinVertCpp,WinTileHorzCpp
EXTERN WinTileVertCpp,WinMaxCpp,WinBorderCpp

SECTION .text
BITS 64
HC_RETURN_TABLE 3
%define HC_SHARED_RETURNS
HOLYC_CPP DrawProgressBarsHC,DrawProgressBars,1
HOLYC_CPP DrawWinGridHC,DrawWinGrid,1
HOLYC_CPP WinGridHC,WinGridCpp,1
HOLYC_CPP CtrlAltGHC,CtrlAltGCpp,1
HOLYC_CPP ExtendedASCIIHC,ExtendedASCIICpp,1
HOLYC_CPP CtrlAltAHC,CtrlAltACpp,1
HOLYC_CPP WinScrollNullHC,WinScrollNullCpp,2
HOLYC_CPP WinScrollRestoreHC,WinScrollRestoreCpp,2
%undef HC_SHARED_RETURNS
HOLYC_CPP DrawMsHC,DrawMs,1
HOLYC_CPP WinFinalUpdateHC,WinFinalUpdateCpp,1
HOLYC_CPP WinMsUpdateHC,WinMsUpdate,0
%define HC_SHARED_RETURNS
HOLYC_CPP WinRefocusHC,WinRefocusCpp,1
HOLYC_CPP WinOnTopWindowsHC,WinOnTopWindows,0
HOLYC_CPP WinToTopHC,WinToTopCpp,2
HOLYC_CPP WinFocusHC,WinFocusCpp,1
HOLYC_CPP WinHorzHC,WinHorzCpp,3
HOLYC_CPP WinVertHC,WinVertCpp,3
HOLYC_CPP WinTileHorzHC,WinTileHorzCpp,0
HOLYC_CPP WinTileVertHC,WinTileVertCpp,0
HOLYC_CPP WinMaxHC,WinMaxCpp,1
HOLYC_CPP WinBorderHC,WinBorderCpp,2,1
%undef HC_SHARED_RETURNS

SECTION .note.GNU-stack noalloc noexec nowrite progbits
