%include "Kernel/KernelA.inc"

GLOBAL SysMacroStripKeyHC,Cmd2MTHC,SysMacro2StrHC,PlaySysMacroHC,EdInsCapturedMacroHC
GLOBAL PopUpMacroMenuHC,MacroTaskHC,EdMacroUtilHC
EXTERN SysMacroStripKeyCpp,Cmd2MT,SysMacro2StrCpp,PlaySysMacroCpp,EdInsCapturedMacroCpp
EXTERN PopUpMacroMenuCpp,MacroTaskCpp,EdMacroUtilCpp
EXTERN _MALLOC,_FREE

SECTION .text
BITS 64

HOLYC_COMMAND SysMacroStripKeyHC,SysMacroStripKeyCpp,3,0,HC_CALL_USER
HOLYC_COMMAND Cmd2MTHC,Cmd2MT,1,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND SysMacro2StrHC,SysMacro2StrCpp,1,0,HC_CALL_USER
HOLYC_COMMAND PlaySysMacroHC,PlaySysMacroCpp,1,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND EdInsCapturedMacroHC,EdInsCapturedMacroCpp,0,0,HC_CALL_PRINT_HEAP
HOLYC_CPP PopUpMacroMenuHC,PopUpMacroMenuCpp,0
HOLYC_COMMAND MacroTaskHC,MacroTaskCpp,1,0,HC_CALL_USER
HOLYC_CPP EdMacroUtilHC,EdMacroUtilCpp,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
