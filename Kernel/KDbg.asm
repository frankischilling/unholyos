%include "Kernel/KernelA.inc"

GLOBAL ChkPtrHC,ChkCodePtrHC,ChkOnStkHC,UnusedStkHC,CallerHC,TaskCallerHC,StkRepHC,CallerRepHC
EXTERN ChkPtrCpp
EXTERN ChkCodePtrCpp,ChkOnStkCpp,UnusedStkCpp,CallerCpp,TaskCallerCpp,StkRepCpp,CallerRepCpp
GLOBAL DHC,DmHC,DaHC
EXTERN DCpp,DmCpp,DaCpp
GLOBAL RawPrintHC,RawDHC,RawDmHC,TaskRegAddrHC,RawDrHC,DrHC
EXTERN RawPrintCpp,RawDCpp,RawDmCpp,TaskRegAddr,RawDrCpp,DrCpp
GLOBAL SysGetStr2HC,DbgHelpHC,Dbg2HC,Fault3HC,Fault2HC
EXTERN SysGetStr2Cpp,DbgHelp,Dbg2,Fault3,Fault2
GLOBAL BptFindHC,BptSHC,BptRHC,BHC,B2HC,GHC,G2HC,SHC,PanicHC,DbgHC
EXTERN BptFindCpp,BptSCpp,BptRCpp,BCpp,B2Cpp,GCpp,G2Cpp,SCpp,dbg
GLOBAL PanicCpp:function (PanicCpp.end-PanicCpp)
GLOBAL DbgCpp:function (DbgCpp.end-DbgCpp)

SECTION .text
BITS 64
HC_KERNEL_FRAMES EXTERN

HOLYC_CPP ChkPtrHC,ChkPtrCpp,1
HOLYC_CPP ChkCodePtrHC,ChkCodePtrCpp,1
HOLYC_CPP ChkOnStkHC,ChkOnStkCpp,2

UnusedStkHC:
	; UnusedStk counts the original four saves, before R9 and C++ alignment.
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	LEA	RSI,[RBP-32]
	HC_FRAME_CALL UnusedStkCpp
	RET	8

CallerHC:
	HC_FRAME_ENTER
	MOV	RDI,RBP
	MOV	RSI,[RBP+16]
	HC_FRAME_CALL CallerCpp
	RET	8

TaskCallerHC:
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RDX,[RBP+32]
	MOV	RCX,RBP
	HC_FRAME_CALL TaskCallerCpp
	RET	24

StkRepHC:
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	MOV	RSI,RBP
	HC_FRAME_CALL StkRepCpp
	RET	8

CallerRepHC:
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RDX,RBP
	HC_FRAME_CALL CallerRepCpp
	RET	16

HOLYC_CPP DHC,DCpp,3
HOLYC_CPP DmHC,DmCpp,2
HOLYC_CPP DaHC,DaCpp,2
HOLYC_PRINT RawPrintHC,RawPrintCpp,2
HOLYC_CPP RawDHC,RawDCpp,3
HOLYC_CPP RawDmHC,RawDmCpp,3
HOLYC_CPP TaskRegAddrHC,TaskRegAddr,2
HOLYC_CPP RawDrHC,RawDrCpp,1
HOLYC_CPP DrHC,DrCpp,1
HOLYC_COMMAND SysGetStr2HC,SysGetStr2Cpp,1,0,HC_CALL_USER
HOLYC_CPP BptFindHC,BptFindCpp,3
HOLYC_CPP BptSHC,BptSCpp,3
HOLYC_CPP BptRHC,BptRCpp,4
HOLYC_CPP BHC,BCpp,3
HOLYC_CPP B2HC,B2Cpp,2
HOLYC_CPP DbgHelpHC,DbgHelp,0
HOLYC_CPP Dbg2HC,Dbg2,0
HOLYC_CPP Fault3HC,Fault3,2
HOLYC_CPP Fault2HC,Fault2,2
HOLYC_CPP GHC,GCpp,2
HOLYC_CPP G2HC,G2Cpp,2
HOLYC_CPP SHC,SCpp,2

; Kernel/KDbg.HC saves the flags before CLI. Keep the interrupted RIP
; inside Panic so RawDr and CallerRep can name it before MapFileLoad.
PanicHC:
	PUSH	RBP
	MOV	RBP,RSP
	PUSHFQ
	CLI
	MOV	RAX,[RBP+16]
	MOV	[REL dbg+CDbgGlbls_MSG],RAX
	MOV	RAX,[RBP+24]
	MOV	[REL dbg+CDbgGlbls_MSG_NUM],RAX
	MOV	AL,[RBP+32]
	MOV	[REL dbg+CDbgGlbls_PANIC],AL
	INT	I_DBG
	POPFQ
	POP	RBP
	RET	24

DbgHC:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	0
	PUSH	QWORD [RBP+24]
	PUSH	QWORD [RBP+16]
	CALL	PanicHC
	POP	RBP
	RET	16

; System V callers supply msg, msg_num and panic in RDI, RSI and DL.
DbgCpp:
	MOV	EDX,0
.end:
PanicCpp:
	PUSH	RDX
	PUSH	RSI
	PUSH	RDI
	CALL	PanicHC
	RET
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
