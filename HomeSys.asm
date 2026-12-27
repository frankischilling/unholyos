%include "Kernel/KernelA.inc"

GLOBAL UserStartUpHC,SrvStartUpHC,StartUpTasksHC
GLOBAL HomeOnceJobHC:function (HomeOnceJobHC.end-HomeOnceJobHC)
EXTERN UserStartUpCpp,SrvStartUpCpp,StartUpTasks,OnceExeHC

SECTION .text
BITS 64

HOLYC_CPP UserStartUpHC,UserStartUpCpp,0
HOLYC_CPP SrvStartUpHC,SrvStartUpCpp,0
HOLYC_CPP StartUpTasksHC,StartUpTasks,0

HomeOnceJobHC:
	CALL	OnceExeHC
	XOR	EAX,EAX
	RET	8
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
