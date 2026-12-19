%include "Kernel/KernelA.inc"

; HolyC entry points for Terry A. Davis's Kernel/KDefine.HC.
GLOBAL DefineLoadHC,DefineLstLoadHC,UndefinedDefineHC,DefineHC,DefineSubHC
GLOBAL DefineCntHC,DefineMatchHC,DefinePrintHC,SysDefinesLoadHC
GLOBAL Color2StrHC,Str2ColorU16HC,Str2ColorU32HC
EXTERN DefineLoadCpp,DefineLstLoadCpp,UndefinedDefine,DefineCpp,DefineSubCpp
EXTERN DefineCntCpp,DefineMatchCpp,DefinePrintCpp,SysDefinesLoad
EXTERN Color2StrCpp,Str2ColorU16Cpp,Str2ColorU32Cpp

SECTION .text
BITS 64
HC_KERNEL_FRAMES EXTERN

; Caller needs the HolyC frame to record the source of a definition.
DefineLoadHC:
	HC_FRAME_SETUP 2
	MOV	RDX,RBP
	CALL	DefineLoadCpp
	JMP	HC_RETURN_2

DefineLstLoadHC:
	HC_FRAME_SETUP 2
	MOV	RDX,RBP
	CALL	DefineLstLoadCpp
	JMP	HC_RETURN_2

HOLYC_CPP UndefinedDefineHC,UndefinedDefine,1
HOLYC_CPP DefineHC,DefineCpp,1
HOLYC_CPP DefineSubHC,DefineSubCpp,2
HOLYC_CPP DefineCntHC,DefineCntCpp,1
HOLYC_CPP DefineMatchHC,DefineMatchCpp,3
HOLYC_PRINT DefinePrintHC,DefinePrintCpp,2
HOLYC_CPP SysDefinesLoadHC,SysDefinesLoad,0
HOLYC_CPP Color2StrHC,Color2StrCpp,2
HOLYC_CPP Str2ColorU16HC,Str2ColorU16Cpp,1
HOLYC_CPP Str2ColorU32HC,Str2ColorU32Cpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
