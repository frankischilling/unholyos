%include "Kernel/KernelA.inc"

GLOBAL HashEntriesCompareHC,HashEntriesCompare2HC,HashEntriesCompare3HC
GLOBAL HelpIndexCntHC,HelpIndexStrHC,HelpCommentHC
GLOBAL WhoHC,HashDepthRepHC,DocHelpIdxHC,PopUpHelpIndexHC,MapFileLoadHC
EXTERN HashEntriesCompare,HashEntriesCompare2,HashEntriesCompare3
EXTERN HelpIndexCnt,HelpIndexStr,HelpComment
EXTERN _FREE,_MALLOC,DocPrintHC,UserHC
EXTERN WhoCpp,HashDepthRepCpp,DocHelpIdxCpp,PopUpHelpIndexCpp,MapFileLoadCpp

SECTION .text
BITS 64
HOLYC_CPP HashEntriesCompareHC,HashEntriesCompare,2
HOLYC_CPP HashEntriesCompare2HC,HashEntriesCompare2,2
HOLYC_CPP HelpIndexCntHC,HelpIndexCnt,2
HOLYC_COMMAND HelpIndexStrHC,HelpIndexStr,2,0,HC_CALL_USER
HOLYC_COMMAND HelpCommentHC,HelpComment,3,0,HC_CALL_PRINT_HEAP
HOLYC_CPP HashEntriesCompare3HC,HashEntriesCompare3,2

WhoHC:
	HC_FRAME_SETUP 4
	MOV	R8,RBP
	LEA	R9,[REL .execute]
	CALL	WhoCpp
	HC_FRAME_LEAVE
	RET	32
.execute:
	; DocPrint and User leave arguments for Who to pop. The Free hook
	; inside QSort can change RBX before control returns here.
	HC_INVOKE_SAVE_REGS HC_CALL_USER
	HC_INVOKE_PUSH HC_CALL_PRINT_HEAP
	LEA	RAX,[REL DocPrintHC]
	CMP	RDX,RAX
	JE	.print
	LEA	RAX,[REL UserHC]
	CMP	RDX,RAX
	JE	.print
	CALL	RDX
	JMP	.done
.print:	CALL	RDX
	MOV	RSP,RBX
.done:	HC_INVOKE_POP HC_CALL_USER

HOLYC_CPP HashDepthRepHC,HashDepthRepCpp,1
HOLYC_COMMAND DocHelpIdxHC,DocHelpIdxCpp,2
HOLYC_CPP PopUpHelpIndexHC,PopUpHelpIndexCpp,2
HOLYC_CPP MapFileLoadHC,MapFileLoadCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
