%include "Kernel/KernelA.inc"

GLOBAL COREAP_16BIT_INIT,AP_GDT_PTR,COREAP_16BIT_INIT_END
EXTERN mp_cnt_initial,mp_cnt_lock,mp_admission_closed,mp_sipi_cpus,mp_start_ready
EXTERN SYS_ENTER_LONG_MODE,SET_GS_BASE,SET_FS_BASE,TASK_CONTEXT_RESTORE,SysHlt

SECTION .text
ALIGN 16
BITS 16

; Core 0 copies this part to the SIPI page and supplies the live GDT pointer.
COREAP_16BIT_INIT:
	JMP	SHORT COREAP_START
	ALIGN	4,DB 0x90
AP_GDT_PTR:
	DW	0
	DQ	0
COREAP_START:
	CLI
	WBINVD
	MOV	AX,MP_VECT_ADDR>>4
	MOV	DS,AX
	O32 LGDT [AP_GDT_PTR-COREAP_16BIT_INIT]
	MOV	EAX,SYS_START_CR0
	MOV	CR0,EAX
	JMP	DWORD GDT_CS32:AP_32BIT_INIT
COREAP_16BIT_INIT_END:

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
	MOV	EDI,EAX
	MOV	ESI,EAX
	SHL	ESI,8			; sizeof(CCPU)
	ADD	ESI,[mp_sipi_cpus]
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
	PAUSE
	MOV	EAX,[REL mp_start_ready]
	TEST	EAX,EAX
	JZ	.ready
	CMP	EDI,EAX
	JAE	SysHlt
	MOV	RSI,[RSI+CCPU_SETH_TASK]
	MOV	RAX,RSI
	CALL	SET_FS_BASE
	JMP	TASK_CONTEXT_RESTORE

BITS 32
.halt32:
	CLI
	HLT
	JMP	.halt32

SECTION .note.GNU-stack noalloc noexec nowrite progbits
