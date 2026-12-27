%include "Kernel/KernelA.inc"

SECTION .text
GLOBAL TOSStaffInsHC,TOSStdInsHC
GLOBAL TOSOnce:function (TOSOnce.end-TOSOnce)
EXTERN TOSStaffInsCpp,TOSStdInsCpp,OnceHC

HOLYC_CPP TOSStaffInsHC,TOSStaffInsCpp,0
HOLYC_CPP TOSStdInsHC,TOSStdInsCpp,0
SPRITE_DRAW_IMPORT TOSSettingsPush,SettingsPushHC,2
SPRITE_DRAW_IMPORT TOSSettingsPop,SettingsPopHC,2
SPRITE_DRAW_IMPORT TOSDocClear,DocClearHC,2
SPRITE_DRAW_IMPORT TOSInsRereg,InsReregHC,1
SPRITE_DRAW_IMPORT TOSPressAKey,PressAKeyHC,0
SPRITE_DRAW_IMPORT TOSHostChgDsk,HostChgDskHC,1
SPRITE_DRAW_IMPORT TOSCopyTree,CopyTreeHC,3
SPRITE_DRAW_IMPORT TOSYorN,YorNHC,0
SPRITE_DRAW_IMPORT TOSReboot,RebootHC,0

TOSOnce:
		; HolyC passes argc after the fixed format argument.
		PUSH	0
		PUSH	RDI
		CALL	OnceHC
		ADD	RSP,16
		RET
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
