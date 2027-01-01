%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL SPutCharHC,OutStrHC,MPrintQHC,MPrintqHC
EXTERN SPutCharCpp,OutStrCpp,MPrintQCpp,MPrintqCpp

GLOBAL StrPrintJoinHC:function (StrPrintJoinHC.end-StrPrintJoinHC)
GLOBAL StrPrintHC,CatPrintHC,PrintHC,MStrPrintHC,MStrPrintImageHC,PrintErrHC,PrintWarnHC
EXTERN StrPrintJoinGuest,StrNewHC,PutSHC,PrintErrBuf,PrintWarnBuf
EXTERN DefineHC,DefineSubHC,GetOutOfDollarHC,adam_task,_MALLOC,_FREE

SECTION .text
BITS 64
HOLYC_COMMAND SPutCharHC,SPutCharCpp,3,0,HC_CALL_USER
HOLYC_COMMAND OutStrHC,OutStrCpp,5,0,HC_CALL_USER
HOLYC_COMMAND MPrintQHC,MPrintQCpp,2,0,HC_CALL_USER
HOLYC_COMMAND MPrintqHC,MPrintqCpp,2,0,HC_CALL_USER

; Heap hooks run under the original MAlloc or Free frame. They may
; change registers held by a native caller of the print adapters.
%macro PRINT_HEAP 1
	PUSH	RBX
	PUSH	R12
	PUSH	R13
	PUSH	R14
	PUSH	R15
%ifidni %1,_MALLOC
	PUSH	BYTE 0
	PUSH	144	; STR_LEN
%else
	PUSH	RAX
%endif
	CALL	%1
	CLD
	POP	R15
	POP	R14
	POP	R13
	POP	R12
	POP	RBX
%endmacro

StrPrintJoinHC:
	HC_FRAME_SETUP 0
	XOR	EAX,EAX
	CMP	QWORD [RBP+16],0
	JNE	.format
	CMP	QWORD [RBP+24],0
	JE	.format
	PRINT_HEAP _MALLOC
.format:
	MOV	R8,RAX
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RDX,[RBP+32]
	MOV	RCX,[RBP+40]
	CALL	StrPrintJoinGuest
	JMP	HC_RETURN_4

; %p and %P format an address in StrPrintJoin's bounded temporary.
EXTERN StrPrintFunSegHC.temp
GLOBAL StrPrintJoinHC.pointer
.pointer:
	PUSH	RBP
	MOV	RBP,RDI
	PUSH	R8
	PUSH	RCX
	PUSH	RDX
	PUSH	RSI
	CALL	StrPrintFunSegHC.temp
	POP	RBP
	RET

; Keep nested allocations and their releases in StrPrintJoin's frame.
GLOBAL StrPrintJoinHC.execute
.execute:
	CALL	HC_INVOKE_USER
	CALL	RDX
	JMP	HC_INVOKE_LEAVE

; %S and %Z call the named lookup with StrPrintJoin's HolyC frame.
GLOBAL StrPrintJoinHC.definition
.definition:
	PUSH	RBP
	MOV	RBP,RDI
	PUSH	RSI
	TEST	CL,CL
	JNZ	.sub
	CALL	DefineHC
	POP	RBP
	RET
.sub:
	PUSH	RDX
	CALL	DefineSubHC
	POP	RBP
	RET
.end:

%undef HC_SHARED_RETURNS
HOLYC_PRINT StrPrintHC,StrPrintJoinHC,2,HC_JOIN
HOLYC_PRINT CatPrintHC,StrPrintJoinHC,2,HC_JOIN
HOLYC_PRINT PrintHC,PutSHC,1,HC_JOIN
HOLYC_PRINT MStrPrintHC,StrNewHC,1,HC_JOIN
HOLYC_PRINT MStrPrintImageHC,StrNewHC,1,HC_JOIN
HOLYC_PRINT PrintErrHC,PrintErrBuf,1,HC_JOIN,HC_CALL_PRINT_HEAP
HOLYC_PRINT PrintWarnHC,PrintWarnBuf,1,HC_JOIN,HC_CALL_PRINT_HEAP
%define HC_SHARED_RETURNS

SECTION .note.GNU-stack noalloc noexec nowrite progbits
