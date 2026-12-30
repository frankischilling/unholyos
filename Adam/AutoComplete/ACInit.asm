%include "Kernel/KernelA.inc"

%ifdef AC_KERNEL
GLOBAL ACDWordsLoadHC,ACProgressTaskHC,ACInitHC,AutoCompleteSizeHC
EXTERN ACDWordsLoadCpp,ACProgressTaskCpp,ACInitGuestCpp,AutoCompleteSizeCpp
GLOBAL ACScanFilesHC
EXTERN ACScanFilesCpp

SECTION .text
BITS 64
HC_KERNEL_FRAMES EXTERN
HOLYC_COMMAND ACDWordsLoadHC,ACDWordsLoadCpp,0,0,HC_CALL_PRINT_HEAP
HOLYC_CPP ACScanFilesHC,ACScanFilesCpp,1
HOLYC_CPP ACProgressTaskHC,ACProgressTaskCpp,1
HOLYC_COMMAND ACInitHC,ACInitGuestCpp,1,0,HC_CALL_PRINT_HEAP
HOLYC_CPP AutoCompleteSizeHC,AutoCompleteSizeCpp,0
%else
GLOBAL ACHashAddHC,ACSingleFileAddHC,ACMainFileLstTraverseHC
EXTERN ACHashAddCpp,ACSingleFileAddCpp,ACMainFileLstTraverseCpp

SECTION .text
BITS 64
EXTERN SysTryHC,SysUntryHC,_MALLOC,_FREE
HOLYC_COMMAND ACHashAddHC,ACHashAddCpp,1,0,HC_CALL_USER

; Bind each nested call to its entry in this copy of the compiler.
ACSingleFileAddHC:
	HC_FRAME_ARGS 1
	MOV	RSI,RBP
	LEA	RDX,[REL .execute]
	LEA	RCX,[REL ACHashAddHC]
	CALL	ACSingleFileAddCpp
	HC_FRAME_LEAVE
	RET	8
	HC_COMMAND_EXECUTE HC_CALL_USER

ACMainFileLstTraverseHC:
	HC_FRAME_ARGS 1
	MOV	RSI,RBP
	LEA	RDX,[REL .execute]
	LEA	RCX,[REL ACSingleFileAddHC]
	LEA	R8,[REL .scan]
	CALL	ACMainFileLstTraverseCpp
	HC_FRAME_LEAVE
	RET	8
	HC_COMMAND_EXECUTE HC_CALL_PRINT_HEAP

; ACInit.HC catches once around FilesFind and all the files it returns.
; SysTry saves the stack with the scan and body below the return address.
.scan:
	HC_INVOKE_SAVE_REGS HC_CALL_USER
	SUB	RSP,8
	PUSH	RDX
	PUSH	RDI
	LEA	RAX,[REL .accepted]
	PUSH	RAX
	LEA	RAX,[REL .catch]
	PUSH	RAX
	CALL	SysTryHC
	MOV	RDI,[RSP]
	CALL	[RSP+8]
	JMP	.untry
.catch:
	MOV	RAX,[FS:0]
	MOV	BYTE [RAX+CTask_CATCH_EXCEPT],1
	RET
.accepted:
	CLD
.untry:
	CALL	SysUntryHC
	ADD	RSP,24
	HC_INVOKE_POP HC_CALL_USER

%endif
SECTION .note.GNU-stack noalloc noexec nowrite progbits
