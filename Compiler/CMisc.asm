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
GLOBAL _LAST_FUN,LastFunHC
GLOBAL LastFunCpp:function (LastFunCpp.end-LastFunCpp)

GLOBAL CmdLinePmtHC
EXTERN CmdLinePmtGuestCpp,_MALLOC,_FREE
HOLYC_COMMAND CmdLinePmtHC,CmdLinePmtGuestCpp,0,0,HC_CALL_PRINT_HEAP

HOLYC_COMMAND LexD2I32HC,LexD2I32Cpp,2
HOLYC_COMMAND LexD3I32HC,LexD3I32Cpp,2
HOLYC_CPP OptionHC,OptionCpp,2
HOLYC_CPP GetOptionHC,GetOptionCpp,1
LastFunHC:
HOLYC_CPP _LAST_FUN,LastFunCpp,2
HOLYC_CPP PassTraceHC,PassTraceCpp,1
HOLYC_CPP TraceHC,TraceCpp,1
HOLYC_CPP EchoHC,EchoCpp,1
HOLYC_PRINT StreamPrintHC,StreamPrint,1,HC_JOIN,HC_CALL_PRINT
HOLYC_COMMAND StreamDirHC,StreamDirCpp,0,0,HC_CALL_PRINT

; _LAST_FUN in CMisc.HC, with SysV arguments for RunFile and RunFile2.
LastFunCpp:
	PUSH	RBP
	MOV	RBP,RSP
	MOV	RAX,[FS:CTask_LAST_FUN]
	TEST	RAX,RAX
	JZ	.empty
	MOV	RDX,[RAX+CHashFun_EXE_ADDR]
	TEST	RDX,RDX
	JZ	.empty
	MOV	RCX,RDI
	SHL	RCX,3
	LEA	RAX,[RCX+15]
	AND	RAX,-16
	SUB	RSP,RAX
	MOV	RDI,RSP
	REP MOVSB
	CALL	RDX
	LEAVE
	RET
.empty:
	XOR	EAX,EAX
	LEAVE
	RET
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
