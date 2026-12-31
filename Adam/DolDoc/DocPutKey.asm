%include "Kernel/KernelA.inc"

GLOBAL DocPutKeyHC,KDDocPutKeyHC
EXTERN DocPutKey,KDDocPutKeyCpp,DocPrintHC,DocPrintPartialHC

SECTION .text
BITS 64

DocPutKeyHC:
	HC_FRAME_SETUP 3
	MOV	RCX,RBP
	LEA	R8,[REL .execute]
	CALL	DocPutKey
	HC_FRAME_LEAVE
	RET	24
.execute:
	; Only the two formatters leave arguments on the stack. A replacement
	; user_put_key or heap callback can change RBX before returning.
	HC_INVOKE_SAVE_REGS HC_CALL_USER
	HC_INVOKE_PUSH HC_CALL_PRINT_HEAP
	LEA	RAX,[REL DocPrintHC]
	CMP	RDX,RAX
	JE	.print
	LEA	RAX,[REL DocPrintPartialHC]
	CMP	RDX,RAX
	JE	.print
	CALL	RDX
	JMP	.done
.print:
	CALL	RDX
	MOV	RSP,RBX
.done:
	HC_INVOKE_POP HC_CALL_USER

HOLYC_COMMAND KDDocPutKeyHC,KDDocPutKeyCpp,2,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
