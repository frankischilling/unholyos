%include "Kernel/KernelA.inc"

; HolyC entry points for Terry A. Davis's Kernel/KDefine.HC.
GLOBAL DefineLoadHC,DefineLstLoadHC,UndefinedDefineHC,DefineHC,DefineSubHC
GLOBAL DefineCntHC,DefineMatchHC,DefinePrintHC,SysDefinesLoadHC
GLOBAL Color2StrHC,Str2ColorU16HC,Str2ColorU32HC
EXTERN DefineLoadCpp,DefineLstLoadCpp,UndefinedDefine,DefinePrintCpp,SysDefinesLoad
EXTERN SYS_HASH_FIND1,LstMatchHC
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

; Keep the return from UndefinedDefine inside the lookup that failed.
; SYS_HASH_FIND1 preserves RSI and reports a miss with ZF set.
%macro DEFINE_FIND 1
	HC_FRAME_SETUP 0
	MOV	RSI,[RBP+%1]
	TEST	RSI,RSI
	JZ	.null
	MOV	RDI,[FS:CTask_HASH_TABLE]
	PUSH	RBX
	MOV	EBX,4		; HTT_DEFINE_STR
	CALL	SYS_HASH_FIND1
	POP	RBX
	JNZ	.found
	PUSH	RSI
	CALL	UndefinedDefineHC
%endmacro

DefineHC:
	DEFINE_FIND 16
.null:
	XOR	EAX,EAX
	JMP	HC_RETURN_1
.found:
	MOV	RAX,[RAX+64]	; CHashDefineStr.data
	JMP	HC_RETURN_1

DefineSubHC:
	DEFINE_FIND 24
.null:
	XOR	EAX,EAX
	JMP	HC_RETURN_2
.found:
	MOV	RCX,[RBP+16]
	TEST	RCX,RCX
	JS	.null
	CMP	RCX,[RAX+80]	; cnt is -1 for scalar definitions
	JGE	.null
	MOV	RAX,[RAX+72]	; sub_idx
	MOV	RAX,[RAX+RCX*8]
	JMP	HC_RETURN_2

DefineCntHC:
	DEFINE_FIND 16
.null:
	MOV	RAX,-1
	JMP	HC_RETURN_1
.found:
	MOV	RAX,[RAX+80]
	JMP	HC_RETURN_1

DefineMatchHC:
	HC_FRAME_SETUP 0
	PUSH	QWORD [RBP+24]
	CALL	DefineHC
	PUSH	QWORD [RBP+32]
	PUSH	RAX
	PUSH	QWORD [RBP+16]
	CALL	LstMatchHC
	JMP	HC_RETURN_3

HOLYC_PRINT DefinePrintHC,DefinePrintCpp,2,HC_PRINT_FRAME
HOLYC_CPP SysDefinesLoadHC,SysDefinesLoad,0
HOLYC_CPP Color2StrHC,Color2StrCpp,2
HOLYC_CPP Str2ColorU16HC,Str2ColorU16Cpp,1
HOLYC_CPP Str2ColorU32HC,Str2ColorU32Cpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
