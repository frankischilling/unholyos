%include "Kernel/KernelA.inc"

; HolyC entry points for Terry A. Davis's Kernel/KDefine.HC.
GLOBAL DefineLoadHC,DefineLstLoadHC,UndefinedDefineHC,DefineHC,DefineSubHC
GLOBAL DefineCntHC,DefineMatchHC,DefinePrintHC,SysDefinesLoadHC
GLOBAL Color2StrHC,Str2ColorU16HC,Str2ColorU32HC
EXTERN DefineLoadGuestCpp,DefineLstLoadGuestCpp,UndefinedDefineGuest,DefinePrintCpp
EXTERN SYS_HASH_FIND1,LstMatchHC
EXTERN Color2StrGuestCpp,Str2ColorU16GuestCpp,Str2ColorU32GuestCpp

SECTION .text
BITS 64
HC_KERNEL_FRAMES EXTERN

HOLYC_COMMAND DefineLoadHC,DefineLoadGuestCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND DefineLstLoadHC,DefineLstLoadGuestCpp,2,0,HC_CALL_PRINT_HEAP

HOLYC_COMMAND UndefinedDefineHC,UndefinedDefineGuest,1,0,HC_CALL_PRINT_HEAP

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

HOLYC_PRINT DefinePrintHC,DefinePrintCpp,2,HC_PRINT_FRAME,HC_CALL_USER
SysDefinesLoadHC:
	HC_DEFINE_LISTS sys_define_lists,10
	RET
HOLYC_COMMAND Color2StrHC,Color2StrGuestCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND Str2ColorU16HC,Str2ColorU16GuestCpp,1,0,HC_CALL_USER
HOLYC_COMMAND Str2ColorU32HC,Str2ColorU32GuestCpp,1,0,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
