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
HC_KERNEL_FRAMES EXTERN
EXTERN SYS_PROGRESSES,ms,ms_hard
%define CProgress_MAX 8
%define CMsStateGlbls_SHOW 162
%define CMsHardStateGlbls_INSTALLED 128

; Keep the HolyC calls even when the window has no overlays to draw.
%macro PROGRESS_EMPTY 0
%assign %%idx 0
%rep PROGRESS_BARS_NUM
	CMP	QWORD [REL SYS_PROGRESSES+%%idx*CProgress_SIZE+CProgress_MAX],0
	JNE	%%draw
%assign %%idx %%idx+1
%endrep
	RET	8
%%draw:
%endmacro

%macro MOUSE_HIDDEN 0
	CMP	BYTE [REL ms+CMsStateGlbls_SHOW],0
	JE	%%hidden
	CMP	BYTE [REL ms_hard+CMsHardStateGlbls_INSTALLED],0
	JNE	%%draw
%%hidden:
	RET	8
%%draw:
%endmacro

HOLYC_COMMAND DrawProgressBarsHC,DrawProgressBars,1,0,HC_CALL_PRINT_HEAP|HC_CALL_CHECK,PROGRESS_EMPTY
HOLYC_COMMAND DrawWinGridHC,DrawWinGrid,1,0,HC_CALL_USER
HOLYC_COMMAND WinGridHC,WinGridCpp,1,0,HC_CALL_USER
HOLYC_COMMAND CtrlAltGHC,CtrlAltGCpp,1,0,HC_CALL_USER
HOLYC_COMMAND ExtendedASCIIHC,ExtendedASCIICpp,0,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND CtrlAltAHC,CtrlAltACpp,1,0,HC_CALL_USER
HOLYC_CPP WinScrollNullHC,WinScrollNullCpp,2
HOLYC_CPP WinScrollRestoreHC,WinScrollRestoreCpp,2
%undef HC_SHARED_RETURNS
HOLYC_COMMAND DrawMsHC,DrawMs,1,0,HC_CALL_USER|HC_CALL_CHECK,MOUSE_HIDDEN
HOLYC_COMMAND WinFinalUpdateHC,WinFinalUpdateCpp,1,0,HC_CALL_PRINT_HEAP
HOLYC_CPP WinMsUpdateHC,WinMsUpdate,0
%define HC_SHARED_RETURNS
HOLYC_CPP WinRefocusHC,WinRefocusCpp,1
HOLYC_CPP WinOnTopWindowsHC,WinOnTopWindows,0
HOLYC_CPP WinToTopHC,WinToTopCpp,2
HOLYC_CPP WinFocusHC,WinFocusCpp,1
HOLYC_CPP WinHorzHC,WinHorzCpp,3,1
HOLYC_CPP WinVertHC,WinVertCpp,3,1
HOLYC_CPP WinTileHorzHC,WinTileHorzCpp,0
HOLYC_CPP WinTileVertHC,WinTileVertCpp,0
HOLYC_CPP WinMaxHC,WinMaxCpp,1
HOLYC_CPP WinBorderHC,WinBorderCpp,2,1
%undef HC_SHARED_RETURNS

SECTION .note.GNU-stack noalloc noexec nowrite progbits
