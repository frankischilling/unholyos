%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
EXTERN _CALL
GLOBAL LexExpressionHC,LexExpressionI64HC,LexExpressionF64HC
GLOBAL LexExpression2BinHC,IsLexExpression2BinHC
EXTERN LexExpressionCpp,LexExpressionI64Cpp,LexExpressionF64Cpp
EXTERN LexExpression2BinCpp,IsLexExpression2BinCpp

GLOBAL PrsAddOpHC
EXTERN PrsAddOpCpp
HOLYC_COMMAND PrsAddOpHC,PrsAddOpCpp,3,0,HC_CALL_USER

GLOBAL PrsExpression2HC
EXTERN PrsExpression2Cpp
HOLYC_COMMAND PrsExpression2HC,PrsExpression2Cpp,3,0,HC_CALL_USER
GLOBAL PrsExpressionBodyHC
EXTERN PrsExpressionBodyCpp
HOLYC_CPP PrsExpressionBodyHC,PrsExpressionBodyCpp,4

GLOBAL PrsExpressionHC
EXTERN PrsExpressionCpp
HOLYC_COMMAND PrsExpressionHC,PrsExpressionCpp,4,1,HC_CALL_USER

; Keep the try record and the nested parser on PrsExpression's frame.
; On a throw, SysTry restores RSP before the three arguments were consumed.
GLOBAL PrsExpressionChecked
EXTERN SysTryHC,SysUntryHC
PrsExpressionChecked:
	XCHG	RCX,RSI
	HC_INVOKE_SAVE_REGS HC_CALL_USER
	PUSH	RDX
	PUSH	RCX
	PUSH	RDI
	LEA	RAX,[REL .accepted]
	PUSH	RAX
	LEA	RAX,[REL .catch]
	PUSH	RAX
	CALL	SysTryHC
	CALL	PrsExpression2HC
	MOV	R12D,1
	JMP	.cleanup
.catch:
	MOV	RAX,[FS:0]
	MOV	BYTE [RAX+CTask_CATCH_EXCEPT],1
	RET
.accepted:
	CLD
	ADD	RSP,24
	XOR	R12D,R12D
.cleanup:
	CALL	SysUntryHC
	MOV	EAX,R12D
	HC_INVOKE_POP HC_CALL_USER

GLOBAL PrsSizeOfHC
EXTERN PrsSizeOfCpp
HOLYC_COMMAND PrsSizeOfHC,PrsSizeOfCpp,1,0,HC_CALL_USER

GLOBAL PrsOffsetOfHC
EXTERN PrsOffsetOfCpp
HOLYC_COMMAND PrsOffsetOfHC,PrsOffsetOfCpp,1,0,HC_CALL_USER

GLOBAL PrsFunCallHC
EXTERN PrsFunCallCpp
HOLYC_COMMAND PrsFunCallHC,PrsFunCallCpp,4,0,HC_CALL_USER

GLOBAL PrsUnaryTermHC
EXTERN PrsUnaryTermCpp
HOLYC_COMMAND PrsUnaryTermHC,PrsUnaryTermCpp,7,0,HC_CALL_USER

GLOBAL PrsUnaryModifierHC
EXTERN PrsUnaryModifierCpp
HOLYC_COMMAND PrsUnaryModifierHC,PrsUnaryModifierCpp,5,0,HC_CALL_USER

GLOBAL LexExpressionCallHC
EXTERN LexExpressionCallCpp
HOLYC_CPP LexExpressionCallHC,LexExpressionCallCpp,2

HOLYC_COMMAND LexExpression2BinHC,LexExpression2BinCpp,2,0,HC_CALL_USER
HOLYC_COMMAND IsLexExpression2BinHC,IsLexExpression2BinCpp,2
HOLYC_COMMAND LexExpressionHC,LexExpressionCpp,1,0,1
HOLYC_COMMAND LexExpressionI64HC,LexExpressionI64Cpp,1,0,1
HOLYC_COMMAND LexExpressionF64HC,LexExpressionF64Cpp,1,0,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
