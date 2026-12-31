%include "Kernel/KernelA.inc"

GLOBAL DocTagLen:function (DocTagLen.end-DocTagLen)
GLOBAL DocHighlightHC,DocRecalcHC,DocEntryRunHC
EXTERN DocHighlightCpp,DocRecalcCpp,DocEntryRun,InHC,InStrHC
GLOBAL DocWordWrapDelHC,DocRecalcXYHC,DocSplitTagHC,DocWordWrapAddHC,DocTmpAttrHC
EXTERN DocWordWrapDelCpp,DocRecalcXYCpp,DocSplitTagCpp,DocWordWrapAddCpp,DocTmpAttrCpp

SECTION .text
BITS 64

HOLYC_CPP DocHighlightHC,DocHighlightCpp,4
HOLYC_COMMAND DocWordWrapDelHC,DocWordWrapDelCpp,8,0,HC_CALL_USER
HOLYC_CPP DocRecalcXYHC,DocRecalcXYCpp,12
HOLYC_COMMAND DocSplitTagHC,DocSplitTagCpp,6,0,HC_CALL_USER
HOLYC_COMMAND DocWordWrapAddHC,DocWordWrapAddCpp,7
HOLYC_CPP DocTmpAttrHC,DocTmpAttrCpp,3
HOLYC_COMMAND DocRecalcHC,DocRecalcCpp,2,0,HC_CALL_USER
HOLYC_COMMAND DocEntryRunHC,DocEntryRun,4,0,HC_CALL_USER,DocEntryDispatch

DocEntryDispatch.execute:
	HC_INVOKE_SAVE_REGS HC_CALL_USER
	HC_INVOKE_PUSH HC_CALL_USER
	; Only In and InStr leave the format, count and macro on the stack.
	; A link or button callback can return with a different RBX.
	LEA	RAX,[REL InHC]
	CMP	RDX,RAX
	JE	.input
	LEA	RAX,[REL InStrHC]
	CMP	RDX,RAX
	JE	.input
	CALL	RDX
.done:
	HC_INVOKE_POP HC_CALL_USER
.input:
	CALL	RDX
	ADD	RSP,24
	JMP	.done

; Both handler addresses and the saved RBP belong to DocEntryRun.
; RDI is its original frame, RSI the action state and RDX the body.
GLOBAL DocEntryTry:function (DocEntryTry.end-DocEntryTry)
EXTERN SysTryHC,SysUntryHC,DocBottomHC
DocEntryTry:
	PUSH	RBP
	MOV	RBP,RDI
	PUSH	RBX
	PUSH	RDX
	LEA	RAX,[REL .untry]
	PUSH	RAX
	LEA	RAX,[REL .catch]
	PUSH	RAX
	CALL	SysTryHC
	MOV	RDI,RSI
	CALL	QWORD [RSP]
	MOV	RBX,RAX
	JMP	.done
.catch:
	PUSH	QWORD [RBP+16]
	CALL	DocBottomHC
	RET
.untry:
	MOV	RBX,-1
.done:
	CALL	SysUntryHC
	MOV	RAX,RBX
	ADD	RSP,8
	POP	RBX
	POP	RBP
	RET
.end:

; RDI points to a NUL-terminated DolDoc tag in RAM.
DocTagLen:
	MOV	RDX,RDI
	TEST	DIL,7
	JZ	.words
.prefix:
	CMP	BYTE [RDI],0
	JE	.done
	INC	RDI
	TEST	DIL,7
	JNZ	.prefix
.words:
	MOV	R8,0x0101010101010101
	MOV	R9,0x8080808080808080
.next:
	; An aligned load stays inside the current page.
	MOV	RAX,[RDI]
	MOV	RCX,RAX
	SUB	RAX,R8
	NOT	RCX
	AND	RAX,RCX
	AND	RAX,R9
	JNZ	.found
	ADD	RDI,8
	JMP	.next
.found:
	BSF	RAX,RAX
	SHR	RAX,3
	ADD	RDI,RAX
.done:
	MOV	RAX,RDI
	SUB	RAX,RDX
	RET
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
