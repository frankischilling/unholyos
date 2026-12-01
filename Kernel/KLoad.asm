%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL LoadPass2HC,LoadHC
EXTERN LoadPass2Cpp,LoadCpp

HOLYC_CPP LoadPass2HC,LoadPass2Cpp,3
HOLYC_CPP LoadHC,LoadCpp,3

GLOBAL SpriteEditorImports
EXTERN SettingsPushCpp,SettingsPopCpp,AutoCompleteCpp,RefreshCpp,DocDataFmtCpp
EXTERN DocSpriteCpp,DocBinsValidateCpp,MAllocIdentCpp,SpriteElem2SummaryCpp
EXTERN DocClearCpp,DocHighlightCursorCpp,TaskValidateCpp,ViewCpp,DocPutCpp
EXTERN DCAliasCpp,DCDelCpp,DCFillCpp,GrRectCpp,GrBorderCpp,BlinkCpp,ScanMsgCpp

SpriteEditorImports:
		LEA	RAX,[REL SpriteEditorServiceTable]
		RET

SECTION .rodata ALIGN=4
SpriteEditorServiceTable:
		DD	SettingsPushCpp,SettingsPopCpp,AutoCompleteCpp,RefreshCpp,DocDataFmtCpp
		DD	DocSpriteCpp,DocBinsValidateCpp,MAllocIdentCpp,SpriteElem2SummaryCpp
		DD	DocClearCpp,DocHighlightCursorCpp,TaskValidateCpp,ViewCpp,DocPutCpp
		DD	DCAliasCpp,DCDelCpp,DCFillCpp,GrRectCpp,GrBorderCpp,BlinkCpp,ScanMsgCpp

SECTION .note.GNU-stack noalloc noexec nowrite progbits
