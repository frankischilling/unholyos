%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL SettingsPushHC,SettingsPop2HC,SettingsPopHC
EXTERN SettingsPush,SettingsPop2,SettingsPop

HOLYC_COMMAND SettingsPushHC,SettingsPush,2,0,HC_CALL_USER
HOLYC_CPP SettingsPop2HC,SettingsPop2,2
; Refresh reads the saved R14 when it waits for one screen update.
HOLYC_COMMAND SettingsPopHC,SettingsPop,2,0,HC_CALL_USER|HC_CALL_CHECK,{MOV R8,R14}

SECTION .note.GNU-stack noalloc noexec nowrite progbits
