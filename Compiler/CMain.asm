%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL CmpHC,ExePutSHC,ExeFileHC,StreamExePrintHC
GLOBAL ExePutSBodyHC
EXTERN ExePutSBodyCpp
EXTERN CmpCpp,ExePutSCpp,ExeFileCpp,StreamExePrintCpp
EXTERN StrPrintJoinHC
GLOBAL LexStmt2BinHC
EXTERN LexStmt2BinCpp
GLOBAL CmpFixUpJITAsmHC,CmpFixUpAOTAsmHC
EXTERN CmpFixUpJITAsmCpp,CmpFixUpAOTAsmCpp
GLOBAL CmpJoinHC,CmpBufHC,CmpJoinBodyHC
EXTERN CmpJoinCpp,CmpBufCpp,CmpJoinBodyCpp
GLOBAL ExePrintHC,RunFileHC,ExePutS2HC,ExePrint2HC,ExeFile2HC,RunFile2HC
EXTERN ExePutS2Cpp,LastFunCpp,_Z4FreePv,_FREE,RaiseHolyC
GLOBAL CInitBootHC,CInitHC
EXTERN CInitBootCpp,CInitCpp,CmpLoadDefinesHC

HOLYC_COMMAND LexStmt2BinHC,LexStmt2BinCpp,3,0,HC_CALL_USER

HOLYC_COMMAND CmpJoinHC,CmpJoinCpp,4,0,HC_CALL_USER
; CMain.HC installs the catch on CmpJoin itself. Both the flags and
; the compiler are visible through that frame while LexPutPos runs.
GLOBAL CmpJoinTry:function (CmpJoinTry.end-CmpJoinTry)
EXTERN LexPutPosHC
CmpJoinTry:
	PUSH	RBP
	MOV	RBP,RDI
	PUSH	RBX
	PUSH	RSI
	LEA	RAX,[REL .accepted]
	PUSH	RAX
	LEA	RAX,[REL .catch]
	PUSH	RAX
	CALL	SysTryHC
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RDX,[RSP]
	CALL	CmpJoinBodyCpp
	MOV	EBX,1
	JMP	.done
.catch:
	MOV	RAX,[FS:0]
	MOV	RCX,'Compiler'
	CMP	[RAX+CTask_EXCEPT_CH],RCX
	JNE	.return
	TEST	BYTE [RBP+24],1	; CMPF_ASM_BLK
	JNZ	.return
	PUSH	QWORD [RBP+16]
	CALL	LexPutPosHC
	MOV	RAX,[FS:0]
	MOV	BYTE [RAX+CTask_CATCH_EXCEPT],1
.return:
	RET
.accepted:
	CLD
	XOR	EBX,EBX
.done:
	CALL	SysUntryHC
	MOV	EAX,EBX
	ADD	RSP,8
	POP	RBX
	POP	RBP
	RET
.end:

HOLYC_COMMAND CmpBufHC,CmpBufCpp,5
HOLYC_CPP CmpJoinBodyHC,CmpJoinBodyCpp,3
HOLYC_COMMAND CmpHC,CmpCpp,4
HOLYC_CPP ExePutSBodyHC,ExePutSBodyCpp,2

; Keep the nested HolyC calls in the public functions. The saved
; arguments belong to the caller until ExePutS or ExePutS2 returns.
%macro EXE_PRINT 2
%1:
	HC_FRAME_SETUP 0
	LEA	RAX,[RBP+32]
	PUSH	RAX
	PUSH	QWORD [RBP+24]
	PUSH	QWORD [RBP+16]
	PUSH	BYTE 0
	CALL	StrPrintJoinHC
	TEST	RAX,RAX
	JZ	.oom
	SUB	RSP,16
	MOV	[RSP],RAX
%ifidni %1,StreamExePrintHC
	MOV	RDI,RAX
	MOV	RSI,RBP
	CALL	StreamExePrintCpp
	TEST	RAX,RAX
	JZ	.free
	PUSH	RAX
	MOV	RAX,[RSP+8]
%elifidni %2,ExePutSHC
	PUSH	BYTE 0
%endif
	PUSH	BYTE 0
	PUSH	BYTE 0
	PUSH	RAX
	CALL	%2
.free:
	MOV	[RSP+8],RAX
	PUSH	RBX
	PUSH	QWORD [RSP+8]
	CALL	_FREE
	POP	RBX
	MOV	RAX,[RSP+8]
	HC_FRAME_LEAVE
	RET
.oom:
	MOV	RDI,'OutMem'
	CALL	RaiseHolyC
	UD2
%endmacro

%macro EXE_FILE 2
%1:
	HC_FRAME_SETUP 1
	CALL	ExeFileCpp
	TEST	RAX,RAX
	JZ	.done
	PUSH	RDX
	PUSH	RAX
%ifidni %2,ExePutSHC
	PUSH	BYTE 0
%endif
	PUSH	QWORD [RBP+24]
	PUSH	QWORD [RBP+16]
	PUSH	RAX
	CALL	%2
	MOV	RDI,[RSP]
	MOV	[RSP],RAX
	CALL	_Z4FreePv
	MOV	RDI,[RSP+8]
	CALL	_Z4FreePv
	MOV	RAX,[RSP]
.done:
	HC_FRAME_LEAVE
	RET	16
%endmacro

%macro RUN_FILE 2
%1:
	HC_FRAME_SETUP 0
	PUSH	QWORD [RBP+24]
	PUSH	QWORD [RBP+16]
	CALL	%2
	MOV	RDI,[RBP+32]
	LEA	RSI,[RBP+40]
	CALL	LastFunCpp
	HC_FRAME_LEAVE
	RET
%endmacro

HOLYC_COMMAND ExePutSHC,ExePutSCpp,4,0,HC_CALL_USER

; Use ExePutS's RBP for both handlers and the two compiler calls.
; RDI is the HolyC frame, RSI the queued compiler and RDX the result.
GLOBAL ExePutSTry:function (ExePutSTry.end-ExePutSTry)
EXTERN SysTryHC,SysUntryHC,LexHC,ExeCmdLineHC
ExePutSTry:
	PUSH	RBP
	MOV	RBP,RDI
	PUSH	RBX		; CExcept restores R12 through R15, but omits RBX.
	PUSH	RDX
	LEA	RAX,[REL .accepted]
	PUSH	RAX
	LEA	RAX,[REL .catch]
	PUSH	RAX
	CALL	SysTryHC
	PUSH	RSI
	CALL	LexHC
	PUSH	RSI
	CALL	ExeCmdLineHC
	POP	RDX
	MOV	[RDX],RAX
	MOV	EBX,1
	JMP	.done
.catch:
	MOV	RAX,[FS:0]
	MOV	RCX,'Compiler'
	CMP	[RAX+CTask_EXCEPT_CH],RCX
	JE	.accept
	MOV	RCX,'Break'
	CMP	[RAX+CTask_EXCEPT_CH],RCX
	JNE	.return
.accept:
	MOV	BYTE [RAX+CTask_CATCH_EXCEPT],1
.return:
	RET
.accepted:
	CLD
	ADD	RSP,8
	XOR	EBX,EBX
.done:
	CALL	SysUntryHC
	MOV	EAX,EBX
	POP	RBX
	POP	RBP
	RET
.end:
EXE_PRINT ExePrintHC,ExePutSHC
EXE_FILE ExeFileHC,ExePutSHC
RUN_FILE RunFileHC,ExeFileHC
HOLYC_COMMAND ExePutS2HC,ExePutS2Cpp,3,0,HC_CALL_USER
EXE_PRINT ExePrint2HC,ExePutS2HC
EXE_FILE ExeFile2HC,ExePutS2HC
RUN_FILE RunFile2HC,ExeFile2HC
EXE_PRINT StreamExePrintHC,ExePutSHC
HOLYC_CPP CmpFixUpJITAsmHC,CmpFixUpJITAsmCpp,2
HOLYC_CPP CmpFixUpAOTAsmHC,CmpFixUpAOTAsmCpp,2
HOLYC_CPP CInitBootHC,CInitBootCpp,0
; CompilerB.HH passes Bool first. CMain.HC leaves that word on the stack.
CInitHC:
	HC_FRAME_ENTER
	CALL	CmpLoadDefinesHC
	HC_FRAME_LEAVE
HOLYC_CPP CInitHC.tables,CInitCpp,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
