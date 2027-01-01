%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL StreamPrintHC,StreamDirHC
EXTERN StreamPrint,StreamDirCpp
EXTERN StrPrintJoinHC
GLOBAL OptionHC,GetOptionHC
EXTERN OptionCpp,GetOptionCpp
GLOBAL TraceHC,EchoHC,PassTraceHC
EXTERN TraceCpp,EchoCpp,PassTraceCpp
GLOBAL LexD2I32HC,LexD3I32HC
EXTERN LexD2I32Cpp,LexD3I32Cpp
GLOBAL LastFunHC:function (_LAST_FUN.end-LastFunHC)
GLOBAL _LAST_FUN:function (_LAST_FUN.end-_LAST_FUN)

GLOBAL CmdLinePmtHC
EXTERN CmdLinePmtGuestCpp,_MALLOC,_FREE
HOLYC_COMMAND CmdLinePmtHC,CmdLinePmtGuestCpp,0,0,HC_CALL_PRINT_HEAP

HOLYC_COMMAND LexD2I32HC,LexD2I32Cpp,2
HOLYC_COMMAND LexD3I32HC,LexD3I32Cpp,2
HOLYC_CPP OptionHC,OptionCpp,2
HOLYC_CPP GetOptionHC,GetOptionCpp,1
HOLYC_CPP PassTraceHC,PassTraceCpp,1
HOLYC_CPP TraceHC,TraceCpp,1
HOLYC_CPP EchoHC,EchoCpp,1
HOLYC_PRINT StreamPrintHC,StreamPrint,1,HC_JOIN,HC_CALL_PRINT_HEAP
HOLYC_COMMAND StreamDirHC,StreamDirCpp,0,0,HC_CALL_PRINT_HEAP

; Keep argc and argv on the caller's stack. The selected HolyC function
; pops its copied arguments. A declaration without code cannot pop them.
LastFunHC: ; Compiler/CMisc.HC
_LAST_FUN:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RSI
	PUSH	RDI
	XOR	RAX,RAX
	MOV	RAX,[FS:RAX+CTask_LAST_FUN]
	TEST	RAX,RAX
	JZ	.done
	MOV	RDX,[RAX+CHashFun_EXE_ADDR]
	MOV	RCX,[RBP+16]
	MOV	RSI,[RBP+24]
	SHL	RCX,3
	SUB	RSP,RCX
	MOV	RDI,RSP
	REP MOVSB
	TEST	RDX,RDX
	JZ	.empty
	CALL	RDX
	POP	RDI
	POP	RSI
	POP	RBP
	RET	16
.empty:
	MOV	RCX,[RBP+16]
	SHL	RCX,3
	ADD	RSP,RCX
	XOR	RAX,RAX
.done:
	POP	RDI
	POP	RSI
	POP	RBP
	RET	16
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
