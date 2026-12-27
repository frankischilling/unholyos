%include "Kernel/KernelA.inc"

SECTION .text
BITS 64

GLOBAL _MALLOC,_FREE,_MSIZE,_MSIZE2,_MHEAP_CTRL
GLOBAL HeapLogCall:function (HeapLogCall.end-HeapLogCall)
EXTERN SysBadMAllocHC,SysBadFreeHC,MemPagTaskAllocHC,MemPagTaskFreeHC
EXTERN SysHlt,RaiseHolyC,SYS_SEMAS,ext,sys_heap_init_flag,sys_heap_init_val
EXTERN CAllocOrThrowCpp,AMAllocOrThrowCpp,ACAllocOrThrowFromHolyC
EXTERN MAllocIdentFromHolyC,AMAllocIdentCpp,MAllocAlignedCpp,CAllocAlignedCpp
EXTERN StrNewCpp,AStrNewCpp

; Terry A. Davis's Kernel/Mem/MAllocFree.HC, _CFG_HEAP_DBG=FALSE.
; Keep the HolyC register results, including the next free chunk in RCX.
; The C++ allocator also serves native calls that return NULL on exhaustion.
%define CMemUsed_HC        0
%define CMemUsed_SIZE      8
%define CMemUsed_START    16
%define CMemUnused_NEXT    0
%define CMemUnused_SIZE    8
%define CMemUnused_BYTES  16
%define CMemBlk_NEXT       0
%define CMemBlk_LAST       8
%define CMemBlk_BYTES     24
%define HC_LOCKED_FLAGS   0x10
%define HC_USED_U8S       0x20
%define HC_LAST_MERGABLE  0x40
%define HC_MALLOC_FREE_LST 0x48
%define HC_HEAP_HASH      0x60
%define HEAP_CTRL_SIGNATURE_VAL 'HcSV'
%define TASK_SIGNATURE_VAL 'TskS'
%define MEM_PAG_SIZE      (1<<MEM_PAG_BITS)
%define MEM_HEAP_HASH_SIZE 1024
%define SEMA_HEAPLOG_ACTIVE 6
%define EXT_HEAPLOG_MALLOC 2
%define EXT_HEAPLOG_FREE   3

; As in CMemLock, pause only on a contended heap.
%macro HEAP_LOCK 0
	CLI
%%try:	LOCK BTS DWORD [RDX+HC_LOCKED_FLAGS],0
	JNC	%%held
	PAUSE
	JMP	%%try
%%held:
%endmacro

_MALLOC:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RSI
	PUSH	RDI
	XOR	EBX,EBX
	MOV	RDX,[RBP+24]
	TEST	RDX,RDX
	JNZ	.task
	MOV	RDX,[FS:RBX]
.task:	CMP	DWORD [RDX+CTask_SIGNATURE],TASK_SIGNATURE_VAL
	JNE	.heap
	MOV	RDX,[RDX+CTask_DATA_HEAP]
.heap:	CMP	DWORD [RDX+HC_SIGNATURE],HEAP_CTRL_SIGNATURE_VAL
	JE	.size
	PUSH	RDX
	CALL	SysBadMAllocHC
	JMP	SysHlt
.size:	MOV	RAX,[RBP+16]
	PUSHFQ
	ADD	RAX,CMemUsed_START+7
	AND	AL,0xF8
	CMP	RAX,CMemUsed_START
	JAE	.lock
	MOV	EAX,CMemUsed_START
.lock:	HEAP_LOCK
	CMP	RAX,MEM_HEAP_HASH_SIZE
	JAE	.big
	MOV	RSI,[RDX+RAX+HC_HEAP_HASH]
	TEST	RSI,RSI
	JZ	.small
	MOV	RCX,[RSI+CMemUnused_NEXT]
	MOV	[RDX+RAX+HC_HEAP_HASH],RCX
	JMP	.almost_done

.big:	ADD	RAX,CMemBlk_BYTES+MEM_PAG_SIZE-1
	SHR	RAX,MEM_PAG_BITS
	PUSH	RDX
	PUSH	RDX
	PUSH	RAX
	CALL	MemPagTaskAllocHC
	POP	RDX
	TEST	RAX,RAX
	JZ	.out_mem
	MOV	RSI,RAX
	MOV	EAX,[RSI+MB_PAGS]
	SHL	RAX,MEM_PAG_BITS
	SUB	RAX,CMemBlk_BYTES
	ADD	RSI,CMemBlk_BYTES
	JMP	.almost_done

.small:	LEA	RSI,[RDX+HC_MALLOC_FREE_LST-CMemUnused_NEXT]
.next:	MOV	RBX,RSI
	MOV	RSI,[RBX+CMemUnused_NEXT]
	TEST	RSI,RSI
	JNZ	.fit
	PUSH	RAX
	ADD	RAX,16*MEM_PAG_SIZE-1
	SHR	RAX,MEM_PAG_BITS
	PUSH	RDX
	PUSH	RDX
	PUSH	RAX
	CALL	MemPagTaskAllocHC
	POP	RDX
	TEST	RAX,RAX
	JNZ	.chunk

.out_mem:
	LOCK BTR DWORD [RDX+HC_LOCKED_FLAGS],0
	POPFQ
	; RaiseHolyC reports OutMem on the test serial port and skips AdamLog.
	MOV	RDI,'OutMem'
	AND	RSP,-16
	CALL	RaiseHolyC
	UD2

.chunk:	MOV	RSI,RAX
	MOV	EAX,[RSI+MB_PAGS]
	SHL	RAX,MEM_PAG_BITS
	MOV	RDI,[RDX+HC_LAST_MERGABLE]
	LEA	RBX,[RSI+RAX]
	CMP	RDI,RBX
	JNE	.link
	PUSH	RAX
	MOV	EAX,[RDI+MB_PAGS]
	ADD	[RSI+MB_PAGS],EAX
	MOV	RAX,[RDI+CMemBlk_NEXT]
	MOV	RBX,[RDI+CMemBlk_LAST]
	MOV	[RAX+CMemBlk_LAST],RBX
	MOV	[RBX+CMemBlk_NEXT],RAX
	POP	RAX
.link:	MOV	[RDX+HC_LAST_MERGABLE],RSI
	ADD	RSI,CMemBlk_BYTES
	SUB	RAX,CMemBlk_BYTES
	LEA	RBX,[RDX+HC_MALLOC_FREE_LST-CMemUnused_NEXT]
	MOV	RDI,[RBX+CMemUnused_NEXT]
	MOV	[RSI+CMemUnused_NEXT],RDI
	MOV	[RSI+CMemUnused_SIZE],RAX
	MOV	[RBX+CMemUnused_NEXT],RSI
	POP	RAX
	JMP	.split
.fit:	CMP	[RSI+CMemUnused_SIZE],RAX
	JB	.next
	JNE	.split
	MOV	RDI,[RSI+CMemUnused_NEXT]
	MOV	[RBX+CMemUnused_NEXT],RDI
	JMP	.almost_done

.split:	SUB	[RSI+CMemUnused_SIZE],RAX
	CMP	QWORD [RSI+CMemUnused_SIZE],CMemUnused_BYTES
	JAE	.take
	ADD	[RSI+CMemUnused_SIZE],RAX
	JMP	.next
.take:	ADD	RSI,[RSI+CMemUnused_SIZE]
.almost_done:
	ADD	[RDX+HC_USED_U8S],RAX
	LOCK BTR DWORD [RDX+HC_LOCKED_FLAGS],0
	POPFQ
	MOV	[RSI+CMemUsed_SIZE],RAX
	MOV	[RSI+CMemUsed_HC],RDX
	LEA	RAX,[RSI+CMemUsed_START]
	TEST	BYTE [REL SYS_SEMAS+SEMA_HEAPLOG_ACTIVE*DFT_CACHE_LINE_WIDTH],1
	JZ	.init
	PUSH	RAX
	PUSH	RAX
	MOV	RAX,[REL ext]
	MOV	RAX,[RAX+EXT_HEAPLOG_MALLOC*8]
	TEST	RAX,RAX
	JZ	.skip
	CALL	RAX
	JMP	.restore
.skip:	ADD	RSP,8
.restore:
	POP	RAX
.init:	TEST	BYTE [REL sys_heap_init_flag],1
	JZ	.done
	PUSH	RAX
	MOV	RCX,[RAX+CMemUsed_SIZE-CMemUsed_START]
	SUB	RCX,CMemUsed_START
	MOV	RDI,RAX
	MOV	AL,[REL sys_heap_init_val]
	REP STOSB
	POP	RAX
.done:	POP	RDI
	POP	RSI
	POP	RBP
	RET	16

_FREE:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RSI
	PUSH	RDI
	TEST	BYTE [REL SYS_SEMAS+SEMA_HEAPLOG_ACTIVE*DFT_CACHE_LINE_WIDTH],1
	JZ	.load
	MOV	RBX,[RBP+16]
	TEST	RBX,RBX
	JZ	.log
	MOV	RAX,[RBX+CMemUsed_SIZE-CMemUsed_START]
	TEST	RAX,RAX
	JGE	.log
	ADD	RBX,RAX
.log:	PUSH	RBX
	MOV	RAX,[REL ext]
	MOV	RAX,[RAX+EXT_HEAPLOG_FREE*8]
	TEST	RAX,RAX
	JZ	.skip
	CALL	RAX
	JMP	.load
.skip:	ADD	RSP,8
.load:	MOV	RSI,[RBP+16]
	TEST	RSI,RSI
	JZ	.done
	MOV	RAX,[RSI+CMemUsed_SIZE-CMemUsed_START]
	TEST	RAX,RAX
	JGE	.base
	ADD	RSI,RAX
.base:	PUSHFQ
	SUB	RSI,CMemUsed_START
	MOV	RDX,[RSI+CMemUsed_HC]
	CMP	DWORD [RDX+HC_SIGNATURE],HEAP_CTRL_SIGNATURE_VAL
	JE	.size
	ADD	RSI,CMemUsed_START
	PUSH	RSI
	CALL	SysBadFreeHC
	JMP	SysHlt
.size:	MOV	RAX,[RSI+CMemUsed_SIZE]
	HEAP_LOCK
	; Keep the counter under the same lock as native frees on other CPUs.
	SUB	[RDX+HC_USED_U8S],RAX
	CMP	RAX,MEM_HEAP_HASH_SIZE
	JAE	.big
	MOV	RBX,[RDX+RAX+HC_HEAP_HASH]
	MOV	[RSI+CMemUnused_NEXT],RBX
	MOV	[RDX+RAX+HC_HEAP_HASH],RSI
	JMP	.unlock
.big:	SUB	RSI,CMemBlk_BYTES
	PUSH	RDX
	PUSH	RDX
	PUSH	RSI
	CALL	MemPagTaskFreeHC
	POP	RDX
.unlock:
	LOCK BTR DWORD [RDX+HC_LOCKED_FLAGS],0
	POPFQ
.done:	POP	RDI
	POP	RSI
	POP	RBP
	RET	8

; Aligned pointers store a negative displacement in the size slot.

%macro HEAP_QUERY 2
%1:
	PUSH	RBP
	MOV	RBP,RSP
	MOV	RBX,[RBP+16]
	XOR	RAX,RAX
	TEST	RBX,RBX
	JZ	.done
	MOV	RAX,[RBX+CMemUsed_SIZE-CMemUsed_START]
	TEST	RAX,RAX
	JGE	.found
	ADD	RBX,RAX
%ifidni %1,_MSIZE
	MOV	RAX,[RBX+CMemUsed_SIZE-CMemUsed_START]
.found:	SUB	RAX,CMemUsed_START
%else
.found:	MOV	RAX,[RBX+%2-CMemUsed_START]
%endif
.done:	POP	RBP
	RET	8
%endmacro

HEAP_QUERY _MSIZE,CMemUsed_SIZE
HEAP_QUERY _MSIZE2,CMemUsed_SIZE
HEAP_QUERY _MHEAP_CTRL,CMemUsed_HC

; Each HolyC convenience function originally calls MAlloc or another
; convenience function. Keep those return sites visible to Caller.
%macro HEAP_ALLOC_HOLYC 3-4
GLOBAL %1
%1:
	HC_FRAME_ENTER
	LEA	RAX,[REL .resume]
	PUSH	RAX
	PUSH	RBP
%if %0=4
	MOV	RAX,RSP
	LEA	R11,[REL %4]
	PUSH	R11
	PUSH	RAX
%endif
	MOV	RDI,[RBP+16]
%if %3=1
	MOV	RSI,RSP
%else
	MOV	RSI,[RBP+24]
%if %3=2
	MOV	RDX,RSP
%else
	MOV	RDX,[RBP+32]
	MOV	RCX,[RBP+40]
	MOV	R8,RSP
%endif
%endif
	HC_FRAME_CALL %2,%3+1
.resume:
	RET	8*%3
%endmacro

HEAP_ALLOC_HOLYC AMAllocHC,AMAllocOrThrowCpp,1
HEAP_ALLOC_HOLYC CAllocHC,CAllocOrThrowCpp,2
HEAP_ALLOC_HOLYC ACAllocHC,ACAllocOrThrowFromHolyC,1,CAllocHC.resume
HEAP_ALLOC_HOLYC MAllocIdentHC,MAllocIdentFromHolyC,2
HEAP_ALLOC_HOLYC AMAllocIdentHC,AMAllocIdentCpp,1,MAllocIdentHC.resume
HEAP_ALLOC_HOLYC MAllocAlignedHC,MAllocAlignedCpp,4
HEAP_ALLOC_HOLYC CAllocAlignedHC,CAllocAlignedCpp,4
HEAP_ALLOC_HOLYC StrNewHC,StrNewCpp,2
HEAP_ALLOC_HOLYC AStrNewHC,AStrNewCpp,1,StrNewHC.resume

; Put the HolyC allocator entry in the callback's frame chain.
HeapLogCall:
	PUSH	RBP
	MOV	RBP,RDX
	PUSH	RBX
	PUSH	R12
	PUSH	R13
	PUSH	R14
	PUSH	R15
	PUSH	RSI
	CALL	RDI
	CLD
	POP	R15
	POP	R14
	POP	R13
	POP	R12
	POP	RBX
	POP	RBP
	RET
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
