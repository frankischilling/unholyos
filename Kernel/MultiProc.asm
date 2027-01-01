%include "Kernel/KernelA.inc"

GLOBAL COREAP_16BIT_INIT,AP_GDT_PTR,COREAP_16BIT_INIT_END
EXTERN mp_cnt_initial,mp_cnt_lock,mp_admission_closed,cpu_structs,mp_start_limit
EXTERN SYS_ENTER_LONG_MODE,SET_GS_BASE,SET_FS_BASE,_TASK_CONTEXT_RESTORE,SysHlt

SECTION .text
ALIGN 16
BITS 16

; Core0StartMP copies this template to the SIPI page and fills ap_gdt_ptr.
COREAP_16BIT_INIT:
	JMP	SHORT COREAP_START
	ALIGN	4,DB 0x90
AP_GDT_PTR:
	DW	(8+2*MP_PROCESSORS_NUM)*16-1	; sizeof(CGDT)-1
	DQ	0
STATIC COREAP_START:function (COREAP_START.end-COREAP_START)
COREAP_START:
	CLI
	WBINVD
	MOV	AX,MP_VECT_ADDR>>4
	; Preserve the operand and address prefixes emitted by the HolyC assembler.
	O32 MOV	DS,AX
	O32 A32 LGDT [AP_GDT_PTR-COREAP_16BIT_INIT]
	MOV	EAX,SYS_START_CR0
	MOV	CR0,EAX
	JMP	DWORD GDT_CS32:AP_32BIT_INIT
.end:
COREAP_16BIT_INIT_END:
%if AP_GDT_PTR-COREAP_16BIT_INIT != 4 || COREAP_16BIT_INIT_END-COREAP_16BIT_INIT != 49
	%error "Invalid CAP16BitInit layout or startup vector length"
%endif

BITS 32
AP_32BIT_INIT:
	MOV	AX,GDT_DS
	MOV	DS,AX
	MOV	ES,AX
	MOV	FS,AX
	MOV	GS,AX
	MOV	SS,AX

.reserve:
	CMP	DWORD [mp_admission_closed],0
	JNE	.halt32
	LOCK BTS DWORD [mp_cnt_lock],0
	JNC	.admitted
	PAUSE
	JMP	.reserve
.admitted:
	MOV	EAX,[mp_cnt_initial]
	LOCK INC DWORD [mp_cnt_initial]
	LOCK BTR DWORD [mp_cnt_lock],0
	CMP	EAX,MP_PROCESSORS_NUM
	JAE	.halt32
	MOV	ESI,EAX
	SHL	ESI,8			; sizeof(CCPU)
	ADD	ESI,[cpu_structs]
	LEA	ESP,[ESI+CCPU_SIZE]	; top of CCPU.start_stk
	PUSH	DWORD 0
	POPFD
	PUSH	DWORD 0		; zero extends the return address
	CALL	SYS_ENTER_LONG_MODE

BITS 64
	FNINIT
	MOV	RAX,RSI
	CALL	SET_GS_BASE
.ready:
	MOV	RAX,[RSI+CCPU_SETH_TASK]
	TEST	RAX,RAX
	JNZ	.start
	; Stop only if Core 0 could not allocate this CPU's tasks.
	CMP	RSI,[REL mp_start_limit]
	JAE	SysHlt
	PAUSE
	JMP	.ready
.start:
	MOV	[RAX+CTask_GS],RSI
	CALL	SET_FS_BASE
	JMP	_TASK_CONTEXT_RESTORE

BITS 32
.halt32:
	CLI
	HLT
	JMP	.halt32

BITS 64
HC_KERNEL_FRAMES EXTERN
GLOBAL TSSBusyHC,CPUStructInit,MPIntHC,MPIntAllHC,MPNMIntHC,MPHaltHC
GLOBAL TSSNewHC,MPAPICInitHC,Core0InitHC
EXTERN TSSNew,MPAPICInit,Core0Init
EXTERN TSSBusy,CPUStructInitCpp,MPInt,MPIntAll,MPNMInt,MPHalt
HOLYC_CPP TSSBusyHC,TSSBusy,2
HOLYC_COMMAND TSSNewHC,TSSNew,1,0,HC_CALL_USER
HOLYC_COMMAND CPUStructInit,CPUStructInitCpp,3,0,HC_CALL_USER
HOLYC_CPP MPIntHC,MPInt,2
HOLYC_CPP MPIntAllHC,MPIntAll,1
HOLYC_CPP MPNMIntHC,MPNMInt,0
HOLYC_CPP MPHaltHC,MPHalt,0
HOLYC_CPP MPAPICInitHC,MPAPICInit,0

GLOBAL CoreAPSethTaskHC,CoreAPSethInitHC,Core0StartMPHC
GLOBAL JobQueHC:function (JobQueHC.end-JobQueHC)
GLOBAL SpawnQueHC:function (SpawnQueHC.end-SpawnQueHC)
EXTERN CoreAPSethTaskCpp,JobQue,SpawnQue,CoreAPSethInitCpp,Core0StartMP
HOLYC_COMMAND CoreAPSethTaskHC,CoreAPSethTaskCpp,0,0,HC_CALL_USER
HOLYC_CPP JobQueHC,JobQue,8,0,HC_TASK_ARGS,HC_CALL_USER
JobQueHC.end:
HOLYC_CPP SpawnQueHC,SpawnQue,7,0,HC_TASK_ARGS,HC_CALL_USER
SpawnQueHC.end:
HOLYC_CPP CoreAPSethInitHC,CoreAPSethInitCpp,0
HOLYC_CPP Core0StartMPHC,Core0StartMP,0
HOLYC_CPP Core0InitHC,Core0Init,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
