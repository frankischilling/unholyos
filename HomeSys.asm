%include "Kernel/KernelA.inc"

GLOBAL UserStartUpHC,SrvStartUpHC,StartUpTasksHC
GLOBAL HomeOnceJobHC:function (HomeOnceJobHC.end-HomeOnceJobHC)
EXTERN UserStartUpCpp,SrvStartUpCpp,StartUpTasks,OnceExeHC
EXTERN _FREE,_MALLOC

SECTION .text
BITS 64

HOLYC_COMMAND UserStartUpHC,UserStartUpCpp,0,0,HC_CALL_USER
HOLYC_COMMAND SrvStartUpHC,SrvStartUpCpp,0,0,HC_CALL_USER
HOLYC_COMMAND StartUpTasksHC,StartUpTasks,0,1,HC_CALL_PRINT_HEAP

HomeOnceJobHC:
	CALL	OnceExeHC
	XOR	EAX,EAX
	RET	8
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
