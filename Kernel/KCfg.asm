%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL KCfgMain,KCfgAddDevHC,KCfgOptionsHC,KCfgNewHC,KCfgDelHC,KCfgState
EXTERN KCfgAddDevCpp,KCfgOptionsCpp,KCfgNewCpp,KCfgDelCpp

KCfgMain:
	RET

; In KCfgOptions, state=c->opts[i]=!c->opts[i] writes one byte.
; TempleOS reloads a full register from that address for the outer
; assignment. A nonzero neighbor can keep the value prompt active.
KCfgState:
	CMP	BYTE [RDI],0
	SETE	BYTE [RDI]
	MOV	RAX,[RDI]
	RET

HOLYC_CPP KCfgAddDevHC,KCfgAddDevCpp,1
HOLYC_CPP KCfgOptionsHC,KCfgOptionsCpp,1
HOLYC_CPP KCfgNewHC,KCfgNewCpp,0
HOLYC_CPP KCfgDelHC,KCfgDelCpp,1

SPRITE_DRAW_IMPORT KCfgLet2Let,Let2LetHC,1
SPRITE_DRAW_IMPORT KCfgMount2,Mount2HC,3
SPRITE_DRAW_IMPORT KCfgStrNew,StrNewHC,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
