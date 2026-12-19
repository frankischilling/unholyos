%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

BITS 64
SECTION .text
GLOBAL LoadOneImportHC,LoadPass1HC,LoadPass2HC,LoadHC,LoadKernelHC
EXTERN LoadOneImportCpp,LoadPass1Cpp,LoadPass2Cpp,LoadCpp,LoadKernelCpp

HOLYC_CPP LoadOneImportHC,LoadOneImportCpp,3
HOLYC_CPP LoadPass1HC,LoadPass1Cpp,3
HOLYC_CPP LoadPass2HC,LoadPass2Cpp,3
HOLYC_CPP LoadHC,LoadCpp,3
HOLYC_CPP LoadKernelHC,LoadKernelCpp,0

GLOBAL SpriteEditorImports
EXTERN SettingsPushCpp,SettingsPopCpp,AutoCompleteCpp,RefreshCpp,DocDataFmtCpp
EXTERN DocSpriteCpp,DocBinsValidateCpp,MAllocIdentCpp,SpriteElem2SummaryCpp
EXTERN DocClearCpp,DocHighlightCursorCpp,TaskValidateCpp,ViewCpp,DocPutCpp
EXTERN DCAliasCpp,DCDelCpp,DCFillCpp,GrRectCpp,GrBorderCpp,BlinkCpp,ScanMsgCpp
EXTERN PopUpTransformCpp,Mat4x4MulXYZCpp,Mat4x4NormSqr65536Cpp,DCNewCpp
EXTERN DCMat4x4SetCpp,GrBlot3Cpp,DC2SpriteCpp,F64SqrtBits,F64SinBits,F64CosBits
EXTERN F64ArgBits,F64AddBits,F64DivBits,Line
EXTERN SpriteRecordStep,SpriteElemQuedBaseSize

SpriteEditorImports:
		LEA	RAX,[REL SpriteEditorServiceTable]
		RET

SECTION .rodata ALIGN=4
SpriteEditorServiceTable:
		DD	SettingsPushCpp,SettingsPopCpp,AutoCompleteCpp,RefreshCpp,DocDataFmtCpp
		DD	DocSpriteCpp,DocBinsValidateCpp,MAllocIdentCpp,SpriteElem2SummaryCpp
		DD	DocClearCpp,DocHighlightCursorCpp,TaskValidateCpp,ViewCpp,DocPutCpp
		DD	DCAliasCpp,DCDelCpp,DCFillCpp,GrRectCpp,GrBorderCpp,BlinkCpp,ScanMsgCpp
		DD	PopUpTransformCpp,Mat4x4MulXYZCpp,Mat4x4NormSqr65536Cpp,DCNewCpp
		DD	DCMat4x4SetCpp,GrBlot3Cpp,DC2SpriteCpp,F64SqrtBits,F64SinBits,F64CosBits
		DD	F64ArgBits,F64AddBits,F64DivBits,Line
		DD	SpriteRecordStep,SpriteElemQuedBaseSize

SECTION .note.GNU-stack noalloc noexec nowrite progbits
