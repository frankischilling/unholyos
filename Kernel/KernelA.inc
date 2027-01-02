%define BOOT_RAM_BASE		0x7C00
%define BOOT_RAM_LIMIT		0x97000
%define BOOT_STK_SIZE		0x200
%define BOOT_SRC_NULL		0
%define BOOT_SRC_ROM		1
%define BOOT_SRC_RAM		2
%define BOOT_SRC_HARDDRV	3
%define BOOT_SRC_DVD		4
%define BLK_SIZE		512
%define BLKDEVS_NUM		26
%define BD_SIGNATURE_VAL	'BDSV'
%define DRV_SIGNATURE_VAL	'DVSV'
%define BDT_TYPES_NUM		6
%define CBlkDev_LOCK_FWDING	0
%define CBlkDev_LOCKED_FLAGS	8
%define CBlkDev_BD_SIGNATURE	16
%define CBlkDev_TYPE		20
%define CBlkDev_FIRST_DRV_LET	28
%define CBlkDev_OWNING_TASK	100
%define CDrv_LOCKED_FLAGS	0
%define CDrv_DV_SIGNATURE	8
%define CDrv_DRV_LET		12
%define CDrv_FAT1		48
%define CDrv_FAT2		56
%define CDrv_OWNING_TASK	96
%define CDrv_BD			104
%define CDrv_FAT_BLK_DIRTY	120
%define CDrv_CUR_FAT_BLK_NUM	128
%define CDrv_CUR_FAT_BLK	136
%define DVD_BLK_SIZE		2048
%define DVD_BOOT_LOADER_SIZE	DVD_BLK_SIZE
%define BOOT_DVD_RELOC_SIZE	DVD_BOOT_LOADER_SIZE
%define BOOT_DVD_RELOC_BASE	(BOOT_RAM_LIMIT-BOOT_STK_SIZE-BOOT_DVD_RELOC_SIZE)
%define BIN_HEADER_SIZE		32
%define SYS_KERNEL_BASE		(BOOT_RAM_BASE+BIN_HEADER_SIZE)
%define SYS_KERNEL_SEG		(SYS_KERNEL_BASE>>4)
%define SYS_RAM_BOOT_OFFSET	5280
%define SYS_RAM_BOOT_SIGNATURE	'RAM1'

%define SYS_START_CR0		0x31
%define RLf_16BIT		0
%define RLf_VGA		1
%define RLf_32BIT		2
%define RLf_PATCHED		3
%define RLf_16MEG_SYS_CODE_BP	4
%define RLf_64BIT		5
%define MEM_E820_ENTRIES_NUM	48
%define MEM_E820_SIZE		20
%define MP_PROCESSORS_NUM	128
%define MP_VECT_ADDR		0x97000
%define I_DBG			0x32

%define CDbgGlbls_MSG		8
%define CDbgGlbls_MSG_NUM	16
%define CDbgGlbls_PANIC		64

%define GDT_BOOT_DS		0x10
%define GDT_BOOT_CS		0x20
%define GDT_CS32		0x30
%define GDT_CS64		0x40
%define GDT_DS			0x60
%define SYS_FIXED_AREA		0x100000
%define SYS_FIXED_BOOT_CPU	(SYS_FIXED_AREA+0x200)
%define SYS_FIXED_ADAM		(SYS_FIXED_AREA+0x300)
%define SYS_FIXED_CODE_BP	(SYS_FIXED_AREA+0x7A8)
%define SYS_FIXED_AREA_SIZE	0x2000
%define SYS_16MEG_AREA_LIMIT	0x1000000

%define MEM_PAG_BITS		9
%define BP_ALLOCED_U8S		8
%define BP_MEM_FREE_LST		24
%define MB_SIGNATURE		16
%define MB_PAGS			20
%define MBS_UNUSED_SIGNATURE_VAL 'MBUn'

%define RLf_16MEG_ADAM_HEAP_CTRL	6
%define SYS_FIXED_ADAM_HC	(SYS_FIXED_AREA+0x1188)
%define SYS_FIXED_GR_TEXT_ROWS	(SYS_FIXED_AREA+0x15E8)
%define SYS_FIXED_GR_TEXT_CELLS	(SYS_FIXED_AREA+0x15F0)
%define MEM_ADAM_STK		(512<<MEM_PAG_BITS)
%define HC_BP			0
%define HC_SIGNATURE		8
%define HC_MEM_TASK		0x28
%ifdef UNHOLYOS_HEAP_DEBUG
%define CMemUsed_NEXT		24
%define CFG_HEAP_DBG		1
%else
%define CMemUsed_NEXT		8
%define CFG_HEAP_DBG		0
%endif
%define HC_NEXT_UM		0x50
%define HC_LAST_UM		0x58
%define CTask_SIGNATURE		8
%define CTask_CODE_HEAP		0x20
%define CTask_DATA_HEAP		0x28
%define CTask_RSP		0x128

%define CTask_WIN_INHIBIT	0x0C
%define CTask_WAKE_JIFFY		0x10
%define CTask_FLAGS		0x18
%define CTask_NEXT_TASK		0x80
%define CTask_STK		0x310
%define CTaskStk_NEXT		0
%define CTaskStk_SIZE		8
%define CTaskStk_PTR		16
%define CTaskStk_BASE		24
%define CTRL_ALT_DEL		0
%define CTRL_ALT_C		1
%define CTRL_ALT_X		2
%define CTRL_ALT_TAB		3
%define TASKf_KILL_TASK		1
%define TASKf_SUSPENDED		2
%define TASKf_IDLE		3
%define TASKf_AWAITING_MSG	9
%define TASKf_BREAK_LOCKED	10
%define TASKf_PENDING_BREAK	11
%define TASKf_BREAK_TO_SHIFT_ESC	12
%define WIf_SELF_FOCUS		0
%define EXT_WIN_TO_TOP		0
%define TASKf_NONTIMER_RAND	14
%define SEMA_DBG_MODE		4
%define SEMA_SINGLE_USER	10
%define DFT_CACHE_LINE_WIDTH	128
%define PROGRESS_BARS_NUM	4
%define PROGRESS_DESC_LEN	(64-8-8)
%define CProgress_SIZE		80
%define CTask_CUR_DV		0x68
%define CTask_RIP		0x118
%define CTask_RFLAGS		0x120
%define CTask_RSI		0x130
%define CTask_RAX		0x138
%define CTask_RCX		0x140
%define CTask_RBP		0x158
%define CTask_R15		0x1A0
%define CTask_GS		0x1A8
%define CTask_FPU		0x1B0
%define CTask_SWAP_CNT		0x1B8
%define CTask_BPT_LST		0x390
%define CTask_FAULT_NUM		0x440
%define CTask_FAULT_ERR_CODE	0x448
%define CTask_LAST_EXCEPT	0x320
%define CTask_EXCEPT_CH		0x330
%define CTask_CATCH_EXCEPT	0x378
%define CTask_HASH_TABLE	0x3D0
%define CTask_LAST_FUN		0x410
%define CTask_RAND_SEED		0x430
%define LIN_CONGRUE_A		6364136223846793005
%define LIN_CONGRUE_C		1442695040888963407
%define CHash_NEXT              0
%define CHash_STR               8
%define CHash_USE_CNT           20
%define CHashTable_NEXT         0
%define CHashTable_MASK         8
%define CHashTable_BODY         24
%define HTG_FLAGS_MASK          0xFF000000
%define CHash_TYPE		16
%define CHashGeneric_USER_DATA0	24
%define CHashExport_VAL		64
%define CHashFun_EXE_ADDR	152
%define HTT_EXPORT_SYS_SYM	1
%define HTT_FUN			0x40
%define HTT_FRAME_PTR		0x10000

%define CExcept_HNDLR_CATCH	16
%define CExcept_HNDLR_UNTRY	24
%define CExcept_RSP		32
%define CExcept_RBP		40
%define CExcept_RFLAGS		48
%define CExcept_RSI		56
%define CExcept_RDI		64
%define CExcept_R10		72
%define CExcept_R11		80
%define CExcept_R12		88
%define CExcept_R13		96
%define CExcept_R14		104
%define CExcept_R15		112
%define CExcept_SIZE		120

%define CBpt_NEXT		0
%define CBpt_ADDR		8
%define CBpt_VAL		16
%define OC_BPT			0xCC
%define TASKf_DISABLE_BPTS	8

%define CCPU_NUM		0x08
%define CCPU_FLAGS		0x10
%define CCPU_IDLE_PT_HITS	0x20
%define CCPU_TOTAL_JIFFIES	0x30
%define CCPU_SETH_TASK		0x38
%define CCPU_IDLE_TASK		0x40
%define CCPU_SWAP_CNT		0x50
%define CCPU_PROFILER_TIMER_IRQ	0x58
%define CCPU_SIZE		0x100

%define CTask_WIN_LEFT 0x48
%define CTask_WIN_RIGHT 0x50
%define CTask_WIN_TOP 0x58
%define CTask_WIN_BOTTOM 0x60
%define CTask_PIX_LEFT 0xD0
%define CTask_PIX_RIGHT 0xD8
%define CTask_PIX_TOP 0xE8
%define CTask_PIX_BOTTOM 0xF0
%define CTask_SCROLL_X 0x100
%define CTask_SCROLL_Y 0x108

; C++ ABI additions: the HolyC reference calls its implementations directly.
; Adapt HolyC stack arguments and callee cleanup to C++.
; Kernel/KMathB.HC: update the task seed once, including timer mode.
; RAX and RDX are scratch; %1 is the task and %4 holds the timer mix.
%macro RAND_STEP 4
	MOV	RDX,[%1+CTask_RAND_SEED]
	MOV	RAX,%2
	IMUL	RAX,RDX
	SHR	RDX,16
	MOV	EDX,EDX
	XOR	RAX,RDX
%ifnum %3
	MOV	RDX,%3
	ADD	RAX,RDX
%else
	ADD	RAX,%3
%endif
	BT	DWORD [%1+CTask_FLAGS],TASKf_NONTIMER_RAND
	JC	%%store
	MOV	%4,RAX
	RDTSC
	SHL	RDX,32
	OR	RAX,RDX
	XOR	RAX,%4
%%store:
	MOV	[%1+CTask_RAND_SEED],RAX
%endmacro

; A direct HolyC call can keep a temporary in R9 across the whole call.
%macro HC_FRAME_ENTER 0
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RSI
	PUSH	RDI
	PUSH	R10
	PUSH	R11
%ifndef HC_CLOBBER_R9
	PUSH	R9
%endif
%endmacro

%macro HC_FRAME_STACK 1-2 0
; Pad above the arguments so the seventh word borders the return address.
%if %1>6 && (%1-6)&1
	PUSH	RAX
%endif
%if %2
	; The two words of CExeFrame no longer fit together in registers.
	LEA	RAX,[REL .execute]
	PUSH	RAX
	PUSH	RBP
%endif
%if %1>6
%assign %%arg %1-1
%rep %1-6
	PUSH	QWORD [RBP+16+%%arg*8]
%assign %%arg %%arg-1
%endrep
%endif
%endmacro

%macro HC_FRAME_ALIGN 1
	AND	RSP,-16
	HC_FRAME_STACK %1
%endmacro

%macro HC_FRAME_INVOKE 1-2 0
	HC_FRAME_ALIGN %2
	CALL	%1
%endmacro

%macro HC_FRAME_LEAVE 0
%ifdef HC_CLOBBER_R9
	LEA	RSP,[RBP-32]
%else
	LEA	RSP,[RBP-40]
	POP	R9
%endif
	POP	R11
	POP	R10
	POP	RDI
	POP	RSI
	POP	RBP
%endmacro

%macro HC_FRAME_CALL 1-2 0
	HC_FRAME_INVOKE %1,%2
	HC_FRAME_LEAVE
%endmacro

; The shared entry and return code lives in KUtils. Give the two
; return paths separate ranges where the byte result falls through.
%macro HC_FRAME_RANGE 1
GLOBAL %1:function (%1.end-%1)
%endmacro

; Keep the call site in each adapter. Variadic calls use the plain RET.
%macro HC_RETURN_TABLE 1
%assign %%argc 0
%rep %1+1
	HC_FRAME_RANGE HC_RETURN_U8_%+%%argc
HC_RETURN_U8_%+%%argc:
	MOVZX	EAX,AL
.end:
	HC_FRAME_RANGE HC_RETURN_%+%%argc
HC_RETURN_%+%%argc:
	HC_FRAME_LEAVE
%if %%argc
	RET	%%argc*8
%else
	RET
%endif
.end:
%assign %%argc %%argc+1
%endrep
%define HC_MAX_RETURN_ARGS %1
%endmacro

%macro HC_FRAME_REGS 1
%if %1>=1
	MOV	RDI,[RBP+16]
%endif
%if %1>=2
	MOV	RSI,[RBP+24]
%endif
%if %1>=3
	MOV	RDX,[RBP+32]
%endif
%if %1>=4
	MOV	RCX,[RBP+40]
%endif
%if %1>=5
	MOV	R8,[RBP+48]
%endif
%if %1>=6
	MOV	R9,[RBP+56]
%endif
%endmacro

%macro HC_FRAME_ARGS 1
	HC_FRAME_ENTER
	HC_FRAME_REGS %1
	HC_FRAME_ALIGN %1
%endmacro

; Remove the setup call's return address before saving RBP. The C++ call
; still belongs to the named HolyC entry and sees the original frame chain.
%macro HC_ENTRY_TABLE 1
%assign %%argc 0
%rep %1+1
	HC_FRAME_RANGE HC_ENTRY_%+%%argc
HC_ENTRY_%+%%argc:
	POP	RAX
%if %%argc>=6
	; Load the same six SysV registers after pushing any stack arguments.
	HC_FRAME_ENTER
	HC_FRAME_ALIGN %%argc
%if %%argc>6
	JMP	HC_ENTRY_6.registers
%else
.registers:
	HC_FRAME_REGS 6
	PUSH	RAX
	RET
%endif
%else
	HC_FRAME_ARGS %%argc
	PUSH	RAX
	RET
%endif
.end:
%assign %%argc %%argc+1
%endrep
%define HC_MAX_ENTRY_ARGS %1
%endmacro

; For up to four arguments, the two words of CExeFrame fit in registers.
; RAX points to the caller's five-byte CALL followed by a five-byte JMP.
; The next instruction starts the command's own .execute entry.
%define HC_COMMAND_SITE_SIZE 10
%macro HC_COMMAND_ENTRY 2-4
	HC_FRAME_RANGE %1
%1:
	POP	RAX
	HC_FRAME_ARGS %2
%if %2<=4
	MOV	%3,RBP
	LEA	%4,[RAX+HC_COMMAND_SITE_SIZE]
%else
	; With five or six fixed arguments SysV puts both frame words
	; on the stack. The original R10 is already in the HolyC frame.
	LEA	R10,[RAX+HC_COMMAND_SITE_SIZE]
	PUSH	R10
	PUSH	RBP
%endif
	PUSH	RAX
	RET
.end:
%endmacro

; argc follows the fixed arguments. Pass argv in the next register.
%macro HC_PRINT_ENTRY 5
	HC_FRAME_RANGE %1
%1:
	POP	RAX
	HC_FRAME_ARGS %2+1
	LEA	%3,[RBP+24+%2*8]
	MOV	%4,RBP
	LEA	%5,[RAX+HC_COMMAND_SITE_SIZE]
	PUSH	RAX
	RET
.end:
%endmacro

; Leave the original format, count and vector for StrPrintJoin.
%macro HC_JOIN_ENTRY 0
	HC_FRAME_RANGE HC_JOIN_1
HC_JOIN_1:
	POP	RAX
	HC_FRAME_ARGS 0
	LEA	RDX,[RBP+32]
	PUSH	RDX
	PUSH	QWORD [RBP+24]
	PUSH	QWORD [RBP+16]
	PUSH	BYTE 0
	PUSH	RAX
	RET
.end:
%endmacro

; Kernel adapters in separate objects use the same frame code as KUtils.asm.
; Keep the C++ call inside each named adapter for Caller and the source map.
%macro HC_KERNEL_FRAMES 1
%define HC_KERNEL_ARGS 12
%define HC_SHARED_COMMANDS
%ifidni %1,GLOBAL
	HC_ENTRY_TABLE HC_KERNEL_ARGS
	HC_COMMAND_ENTRY HC_COMMAND_0,0,RDI,RSI
	HC_COMMAND_ENTRY HC_COMMAND_1,1,RSI,RDX
	HC_COMMAND_ENTRY HC_COMMAND_2,2,RDX,RCX
	HC_COMMAND_ENTRY HC_COMMAND_3,3,RCX,R8
	HC_COMMAND_ENTRY HC_COMMAND_4,4,R8,R9
	HC_COMMAND_ENTRY HC_COMMAND_5,5
	HC_COMMAND_ENTRY HC_COMMAND_6,6
	HC_PRINT_ENTRY HC_PRINT_1,1,RDX,RCX,R8
	HC_PRINT_ENTRY HC_PRINT_2,2,RCX,R8,R9
	HC_JOIN_ENTRY
	HC_RETURN_TABLE HC_KERNEL_ARGS
	HC_INVOKE_TABLE
%else
	%1 HC_COMMAND_0,HC_COMMAND_1,HC_COMMAND_2,HC_COMMAND_3,HC_COMMAND_4
	%1 HC_COMMAND_5,HC_COMMAND_6,HC_PRINT_1,HC_PRINT_2,HC_JOIN_1
	%1 HC_INVOKE,HC_INVOKE_USER,HC_INVOKE_PRINT
	%1 HC_INVOKE_HEAP,HC_INVOKE_GUARD,HC_INVOKE_LEAVE
	%1 HC_INVOKE_GUARD.body,HC_INVOKE_GUARD.result
%assign %%argc 0
%rep HC_KERNEL_ARGS+1
	%1 HC_ENTRY_%+%%argc,HC_RETURN_%+%%argc,HC_RETURN_U8_%+%%argc
%assign %%argc %%argc+1
%endrep
%define HC_MAX_ENTRY_ARGS HC_KERNEL_ARGS
%define HC_MAX_RETURN_ARGS HC_KERNEL_ARGS
%endif
%define HC_SHARED_RETURNS
%endmacro

%macro HC_FRAME_SETUP 1
%ifdef HC_MAX_ENTRY_ARGS
%ifdef HC_SHARED_RETURNS
%if %1<=HC_MAX_ENTRY_ARGS
	CALL	HC_ENTRY_%1
%exitmacro
%endif
%endif
%endif
	HC_FRAME_ARGS %1
%endmacro

; The private FileWrite entries receive a byte length. Keep it in %1
; and expose the sector count to the HolyC caller and its heap hooks.
%macro HC_FILE_BLOCKS 1
	MOV	%1,RCX
	ADD	RCX,BLK_SIZE-1
	SHR	RCX,9
	MOV	[RBP+40],RCX
%endmacro

; DefineLstLoad records its caller. Give every CDefineListInit a separate
; return address even when the host compiler would merge the final calls.
%macro HC_DEFINE_LISTS 2
EXTERN %1
	HC_FRAME_ENTER
%assign %%idx 0
%rep %2
	PUSH	QWORD [REL %1+16*%%idx+8]
	PUSH	QWORD [REL %1+16*%%idx]
	CALL	DefineLstLoadHC
..@define_ %+ %1 %+ _ %+ %%idx:
%assign %%idx %%idx+1
%endrep
	HC_FRAME_LEAVE
%endmacro

; Widen unsigned SysV results for HolyC. 1 selects the byte form.
; An optional fifth argument runs on the original HolyC stack.
; HC_TASK_ARGS appends the native holyc flag after the stack arguments.
; A sixth argument adds CExeFrame after that flag. Place any alignment
; padding above the whole frame so its two words stay together.
; Nearby wrappers with the same stack cleanup can jump to one direct
; branch. Keep each CALL and its return address in the named wrapper.
; Only direct branches become targets, so there is at most one extra hop.
%macro HC_ADAPTER_RETURN 1
%ifdef hc_site_%1
%ifidn __?SECT?__,hc_section_%1
	; A short jump measures its signed offset from the following byte.
%%branch EQU ($-hc_site_%1<=126 ? hc_site_%1 : $)
	JMP	(%%branch=$ ? %1 : %%branch)
%xdefine hc_site_%1 %%branch
%exitmacro
%endif
%endif
%xdefine hc_section_%1 __?SECT?__
%xdefine hc_site_%1 %%branch
%%branch:
	JMP	%1
%endmacro

%macro HOLYC_CPP 3-6 0
%1:
%ifidni %5,HC_TASK_ARGS
	HC_FRAME_SETUP 6
%if %3=8
	PUSH	RAX
%elif %3!=7
	%error "Task entries take seven or eight arguments"
%endif
%if %0=6
	HC_FRAME_STACK 6,1
%endif
	PUSH	BYTE 1
%if %3=8
	PUSH	QWORD [RBP+72]
%endif
	PUSH	QWORD [RBP+64]
	CALL	%2
	; KExcept walks the C++ body and resumes at its HolyC caller.
	GLOBAL	%1 %+ .return
.return:
%else
%if %0=5
	%5
%endif
	HC_FRAME_SETUP %3
	CALL	%2
%endif
%ifdef HC_SHARED_RETURNS
%if %3<=HC_MAX_RETURN_ARGS && (%4=0 || %4=1)
%if %4=1
	HC_ADAPTER_RETURN HC_RETURN_U8_%3
%else
	HC_ADAPTER_RETURN HC_RETURN_%3
%endif
%if %0=6
	HC_COMMAND_EXECUTE %6
%endif
%exitmacro
%endif
%endif
	HC_FRAME_LEAVE
%if %4=16
	MOVZX	EAX,AX
%elif %4=32
	MOV	EAX,EAX
%elif %4
	MOVZX	EAX,AL
%endif
	RET	%3*8
%endmacro

; Format in the original frame. The caller removes the variadic words.
%macro GR_PRINT 2-3 0
%1:
	HC_FRAME_ENTER
	PUSH	RBX
	PUSH	R12
	PUSH	R13
	PUSH	R14
	PUSH	R15
	LEA	RAX,[RBP+56+8*%3]
	PUSH	RAX
	PUSH	QWORD [RBP+48+8*%3]
	PUSH	QWORD [RBP+40+8*%3]
	PUSH	BYTE 0
	CALL	StrPrintJoinHC
	PUSH	RAX
%if %3
	; A transform can change all three coordinates and the saved registers.
	MOV	RAX,[RBP+16]
	TEST	RAX,RAX
	JZ	.print
	TEST	DWORD [RAX+CDC_FLAGS],DCF_TRANSFORMATION
	JZ	.print
%assign %%off 40
%rep 3
	LEA	RCX,[RBP+%%off]
	PUSH	RCX
%assign %%off %%off-8
%endrep
	PUSH	RAX
	CALL	QWORD [RAX+CDC_TRANSFORM]
	CLD
.print:
	PUSH	QWORD [RSP]
	PUSH	BYTE 1
	LEA	RAX,[REL .fmt]
	PUSH	RAX
%else
	PUSH	RAX
%endif
	PUSH	QWORD [RBP+32]
	PUSH	QWORD [RBP+24]
	PUSH	QWORD [RBP+16]
	CALL	%2
%if %3
	ADD	RSP,48
%endif
	POP	RDX
	PUSH	RAX
	PUSH	RDX
	CALL	_FREE
	CLD
	POP	RAX
	POP	R15
	POP	R14
	POP	R13
	POP	R12
	POP	RBX
	HC_ADAPTER_RETURN HC_RETURN_0
%if %3
.fmt:	DB	"%s",0
%endif
%endmacro

; Pass the drawing calls through the existing HolyC exports. Each callee
; returns with its fixed arguments removed from the stack.
%macro SPRITE_DRAW_IMPORT 3
GLOBAL %1:function (%1.import_end-%1)
EXTERN %2
%1:
%if %3>6
		LEA	R11,[RSP+8]
%assign %%arg %3-7
%rep %3-6
		PUSH	QWORD [R11+%%arg*8]
%assign %%arg %%arg-1
%endrep
%endif
%if %3>=6
		PUSH	R9
%endif
%if %3>=5
		PUSH	R8
%endif
%if %3>=4
		PUSH	RCX
%endif
%if %3>=3
		PUSH	RDX
%endif
%if %3>=2
		PUSH	RSI
%endif
%if %3>=1
		PUSH	RDI
%endif
		CALL	%2
		RET
.import_end:
%endmacro

%macro CALL_HOLYC_CALLBACK 2-3
%1:
	PUSH	RBP
	MOV	RBP,RSP
%if %0=3
	; A HolyC caller can supply its frame across the native part of a call.
	TEST	%3,%3
	CMOVNZ	RBP,%3
%endif
	PUSH	RBX
	PUSH	R12
	PUSH	R13
	PUSH	R14
	PUSH	R15
%if %2 = 2 || %2 = 4
	SUB	RSP,8
%endif
%if %2 >= 5
	PUSH	R9
%endif
%if %2 >= 4
	PUSH	R8
%endif
%if %2 >= 3
	PUSH	RCX
%endif
%if %2 >= 2
	PUSH	RDX
%endif
	PUSH	RSI
	CALL	RDI
	CLD
%if %2 = 2 || %2 = 4
	ADD	RSP,8
%endif
	POP	R15
	POP	R14
	POP	R13
	POP	R12
	POP	RBX
	POP	RBP
	RET
%endmacro

; KUtils.HC, Call(machine_code). Keep the live HolyC caller in RBP
; while the compiled expression runs with its own register allocation.
%macro HC_CALL_CODE 0
	PUSH	RBP
	PUSH	RBX
	PUSH	R12
	PUSH	R13
	PUSH	R14
	PUSH	R15
	MOV	RBP,RSI
	PUSH	RDI
	CALL	_CALL
	CLD
	POP	R15
	POP	R14
	POP	R13
	POP	R12
	POP	RBX
	POP	RBP
	RET
%endmacro

; Callbacks can use the SysV nonvolatile registers. A variadic native
; adapter preserves RBX and leaves all its arguments on our stack.
%define HC_CALL_USER  2
%define HC_CALL_PRINT 3
%define HC_CALL_FILTER 4
; Directory and path commands mix variadic output with direct heap
; calls. A user heap hook can change RBX and the other saved registers.
%define HC_CALL_PRINT_HEAP 5
%define HC_CALL_DISK 6
%define HC_CALL_JOB 7
; Combine expression evaluation with the register and stack cleanup mode.
%define HC_CALL_EXPR 8
; A null target runs a protected body. Keep the normal cleanup mode
; for real callbacks, which can change RBX before returning.
%define HC_CALL_GUARD 32
%macro HC_INVOKE_SAVE_REGS 1
	PUSH	RBP
	MOV	RBP,RSI
%if %1=HC_CALL_USER || %1=HC_CALL_PRINT_HEAP || %1=HC_CALL_DISK
	PUSH	RBX
	PUSH	R12
	PUSH	R13
	PUSH	R14
	PUSH	R15
%endif
%endmacro

%macro HC_INVOKE_PUSH 1
%if %1=HC_CALL_PRINT_HEAP || %1=HC_CALL_DISK
	MOV	RBX,RSP
%elif %1=HC_CALL_PRINT
	PUSH	RBX
	MOV	RBX,RSP
%endif
	TEST	RCX,RCX
	JZ	.single
	JS	.invoke	; Invoke0 has no first argument.
.push:
	PUSH	QWORD [R8+RCX*8-8]
	DEC	RCX
	JNZ	.push
.single:
	PUSH	RDI
.invoke:
%endmacro

%macro HC_INVOKE_POP 1
%if %1=HC_CALL_USER || %1=HC_CALL_PRINT_HEAP || %1=HC_CALL_DISK
	CLD
	POP	R15
	POP	R14
	POP	R13
	POP	R12
	POP	RBX
%elif %1=HC_CALL_PRINT
	MOV	RSP,RBX
	POP	RBX
%endif
	POP	RBP
	RET
%endmacro

; Move the command's return address above the arguments. Jumping to the
; guest keeps Caller, SysTry and heap hooks in the command's own frame.
%define HC_RESTORE_RSP_SIZE 3
%macro HC_INVOKE_ENTRY 2
	HC_FRAME_RANGE %1
%1:
	POP	RAX
	HC_INVOKE_SAVE_REGS %2
	HC_INVOKE_PUSH %2
	PUSH	RAX
%if %2=HC_CALL_PRINT_HEAP
	; Only the variadic path restores RSP from RBX. Heap hooks can
	; overwrite RBX, so return past the command's MOV RSP,RBX.
	LEA	RAX,[REL _FREE]
	CMP	RDX,RAX
	JE	.heap
	LEA	RAX,[REL _MALLOC]
	CMP	RDX,RAX
	JNE	.call
.heap:
	ADD	QWORD [RSP],HC_RESTORE_RSP_SIZE
.call:
%endif
	JMP	RDX
.end:
%endmacro

; Two near calls, MOV RBX,RAX and a short jump precede the catch.
%define HC_GUARD_CATCH_OFFSET 15
%macro HC_INVOKE_TABLE 0
	HC_INVOKE_ENTRY HC_INVOKE,0
	HC_INVOKE_ENTRY HC_INVOKE_USER,HC_CALL_USER
	HC_INVOKE_ENTRY HC_INVOKE_PRINT,HC_CALL_PRINT
	HC_INVOKE_ENTRY HC_INVOKE_HEAP,HC_CALL_PRINT_HEAP
	; Keep the SysTry and SysUntry return addresses in the disk command.
	; RDI points to CFileGuard. SysTry saves the owner and release routine
	; in RDI and RSI and leaves the guard on the stack for the body.
	GLOBAL HC_INVOKE_GUARD.body,HC_INVOKE_GUARD.result
	HC_FRAME_RANGE HC_INVOKE_GUARD
HC_INVOKE_GUARD:
	POP	RAX
	HC_INVOKE_SAVE_REGS HC_CALL_DISK
	PUSH	RDI
	MOV	RSI,[RDI+8]
	MOV	RDI,[RDI]
	LEA	RCX,[RAX+HC_GUARD_CATCH_OFFSET]
	PUSH	RCX
	LEA	RCX,[REL FileGuard.release]
	PUSH	RCX
	PUSH	RAX
	RET
.body:
	MOV	RAX,[RSP+8]
	MOV	RDI,[RAX+16]
	JMP	[RAX+24]
.result:
	MOV	RAX,RBX
	ADD	RSP,8
.end:
	HC_FRAME_RANGE HC_INVOKE_LEAVE
HC_INVOKE_LEAVE:
	HC_INVOKE_POP HC_CALL_USER
.end:
%endmacro

; JobRunOne and InputFilterTask pass a CJob as the first word with a
; null target. Keep the catch and both call sites in the caller's frame.
%define JOBT_CALL 3
%define CJob_JOB_CODE 0x18
%define CJob_ADDR 0x30
%define CJob_FUN_ARG 0x38
%define CJob_AUX_STR 0x40
%define CJob_RES 0x58

%macro HC_INVOKE_JOB 1
	TEST	RDX,RDX
	JNZ	.dispatch
	HC_INVOKE_SAVE_REGS HC_CALL_USER
	PUSH	RDI
	LEA	RAX,[REL .accepted]
	PUSH	RAX
	LEA	RAX,[REL .catch]
	PUSH	RAX
	CALL	SysTryHC
	MOV	RDX,[RSP]
%if %1=HC_CALL_JOB
	CMP	QWORD [RDX+CJob_JOB_CODE],JOBT_CALL
	JNE	.text_job
	PUSH	QWORD [RDX+CJob_FUN_ARG]
	CALL	[RDX+CJob_ADDR]
	JMP	.store
.text_job:
%endif
	PUSH	QWORD [RDX+CJob_AUX_STR]
	PUSH	BYTE 1
	LEA	RAX,[REL .format]
	PUSH	RAX
	CALL	KExePrintHC
	ADD	RSP,24
%if %1=HC_CALL_JOB
.store:
	MOV	RDX,[RSP]
	MOV	[RDX+CJob_RES],RAX
%endif
	JMP	.untry
.catch:
	MOV	RAX,[FS:0]
	MOV	BYTE [RAX+CTask_CATCH_EXCEPT],1
	RET
.accepted:
	CLD
.untry:
	ADD	RSP,8
	CALL	SysUntryHC
	HC_ADAPTER_RETURN HC_INVOKE_LEAVE
.format:
	DB	"%s",0
.dispatch:
%endmacro

%macro HC_COMMAND_EXECUTE 0-1 0
.execute:
%if (%1)=1 || ((%1) & HC_CALL_EXPR)
	TEST	RDX,RDX
	JNZ	.nested
	HC_CALL_CODE
.nested:
%endif
%assign %%mode ((%1) & (HC_CALL_EXPR-1))
%if %%mode=HC_CALL_JOB || %%mode=HC_CALL_FILTER
	HC_INVOKE_JOB %%mode
%assign %%mode HC_CALL_USER
%endif
%ifndef HC_SHARED_COMMANDS
	HC_INVOKE_SAVE_REGS %%mode
%endif
%if %%mode=HC_CALL_DISK || ((%1) & HC_CALL_GUARD)
	; A null entry runs a protected native body.
	TEST	RDX,RDX
	JNZ	.dispatch
%ifdef HC_SHARED_COMMANDS
	CALL	HC_INVOKE_GUARD
%%try:
	CALL	SysTryHC
	CALL	HC_INVOKE_GUARD.body
	MOV	RBX,RAX
	JMP	SHORT .untry
.accepted:
%if $-%%try!=HC_GUARD_CATCH_OFFSET
	%error "Unexpected command catch offset"
%endif
	XOR	EBX,EBX
.untry:
	CALL	SysUntryHC
	JMP	HC_INVOKE_GUARD.result
%else
	; Compiler.BIN has its own adapters. Keep the guard in the caller's
	; frame so both exception record hooks return to the HolyC command.
	PUSH	RDI
	MOV	RSI,[RDI+8]
	MOV	RDI,[RDI]
	LEA	RAX,[REL .accepted]
	PUSH	RAX
	LEA	RAX,[REL .release]
	PUSH	RAX
	CALL	SysTryHC
	MOV	RAX,[RSP]
	MOV	RDI,[RAX+16]
	CALL	[RAX+24]
	MOV	RBX,RAX
	JMP	SHORT .untry
.release:
	PUSH	RBP
	MOV	RBP,RSP
	AND	RSP,-16
	CALL	RSI
	LEAVE
	RET
.accepted:
	XOR	EBX,EBX
.untry:
	CALL	SysUntryHC
	MOV	RAX,RBX
	ADD	RSP,8
	HC_INVOKE_POP %%mode
%endif
.dispatch:
%endif
%ifdef HC_SHARED_COMMANDS
%if %%mode=HC_CALL_PRINT_HEAP || %%mode=HC_CALL_DISK
	CALL	HC_INVOKE_HEAP
%%restore:
	MOV	RSP,RBX
%if $-%%restore!=HC_RESTORE_RSP_SIZE
	%error "Unexpected variadic stack restore size"
%endif
%elif %%mode=HC_CALL_PRINT
	CALL	HC_INVOKE_PRINT
%elif %%mode=HC_CALL_USER
	CALL	HC_INVOKE_USER
%else
	CALL	HC_INVOKE
%endif
%if %%mode=HC_CALL_USER || %%mode=HC_CALL_PRINT_HEAP || %%mode=HC_CALL_DISK
	HC_ADAPTER_RETURN HC_INVOKE_LEAVE
%exitmacro
%endif
%else
	HC_INVOKE_PUSH %%mode
%if %%mode=HC_CALL_PRINT_HEAP || %%mode=HC_CALL_DISK
	LEA	RAX,[REL _FREE]
	CMP	RDX,RAX
	JE	.heap
	LEA	RAX,[REL _MALLOC]
	CMP	RDX,RAX
	JE	.heap
	CALL	RDX
	MOV	RSP,RBX
	JMP	.done
.heap:
%endif
	CALL	RDX
%if %%mode=HC_CALL_PRINT_HEAP || %%mode=HC_CALL_DISK
.done:
%endif
%endif
	HC_INVOKE_POP %%mode
%endmacro

%define HC_CALL_CHECK 16
; A command can return to HolyC while the parser is still running.
; As in HOLYC_CPP, %4 selects a byte result. Mode 1 in %5 lets a null
; target run Call(code). Private entries with extra arguments in the
; same object can share the public return site named by %6.
; HC_CALL_CHECK runs %6 on the original stack before building the frame.
; The low bits still select which callback registers to save.
%macro HOLYC_COMMAND 3-6 0,0
%1:
%if %0=6 && ((%5) & HC_CALL_CHECK)
	%6
%endif
%ifdef HC_SHARED_COMMANDS
%ifdef HC_SHARED_RETURNS
%if %3<=6 && (%0!=6 || ((%5) & HC_CALL_CHECK))
	CALL	HC_COMMAND_%3
%%site:
	CALL	%2
%if %4
	JMP	NEAR HC_RETURN_U8_%3
%else
	JMP	NEAR HC_RETURN_%3
%endif
%if $-%%site!=HC_COMMAND_SITE_SIZE
	%error "Unexpected command callback offset"
%endif
	HC_COMMAND_EXECUTE %5
%exitmacro
%endif
%endif
%endif
%if %3>6
	HC_FRAME_SETUP 6
%else
	HC_FRAME_SETUP %3
%endif
%if %3=0
	MOV	RDI,RBP
	LEA	RSI,[REL .execute]
%elif %3=1
	MOV	RSI,RBP
	LEA	RDX,[REL .execute]
%elif %3=2
	MOV	RDX,RBP
	LEA	RCX,[REL .execute]
%elif %3=3
	MOV	RCX,RBP
	LEA	R8,[REL .execute]
%elif %3=4
	MOV	R8,RBP
	LEA	R9,[REL .execute]
%else
	HC_FRAME_STACK %3,1
%endif
	CALL	%2
%if %4
	MOVZX	EAX,AL
%endif
%ifdef HC_SHARED_RETURNS
	HC_ADAPTER_RETURN HC_RETURN_%3
%else
	HC_FRAME_LEAVE
	RET	%3*8
%endif
%if %0=6 && !((%5) & HC_CALL_CHECK)
.execute equ %6 %+ .execute
%else
	HC_COMMAND_EXECUTE %5
%endif
%endmacro

; The caller pops fixed arguments, argc, and the inline argv for variadics.
%macro HOLYC_PRINT 3-5 0,0
%1:
; The count follows the fixed arguments. Pass a pointer to the remaining
; words in the original HolyC frame and leave them for the caller to pop.
%assign %%argc %3+1
%ifdef HC_SHARED_COMMANDS
%ifdef HC_SHARED_RETURNS
%ifidni %4,HC_PRINT_FRAME
%if %3=1 || %3=2
	CALL	HC_PRINT_%3
%%site:
	CALL	%2
	JMP	NEAR HC_RETURN_0
%if $-%%site!=HC_COMMAND_SITE_SIZE
	%error "Unexpected variadic callback offset"
%endif
	HC_COMMAND_EXECUTE %5
%exitmacro
%endif
%endif
%endif
%endif
%ifidni %4,HC_JOIN
; KExcept walks the return sites in StrPrintJoin, then the public
; formatter and its caller. Keep those calls on the HolyC stack.
%ifdef HC_SHARED_COMMANDS
%if %3=1
%define %%join_one
%endif
%endif
%ifdef %%join_one
	CALL	HC_JOIN_1
%else
	HC_FRAME_SETUP 0
	LEA	RAX,[RBP+16+%%argc*8]
	PUSH	RAX
	PUSH	QWORD [RBP+8+%%argc*8]
	PUSH	QWORD [RBP+%%argc*8]
%endif
%if %3=2
	MOV	RDI,[RBP+16]
%ifidni %1,CatPrintHC
	XOR	EAX,EAX
	MOV	RCX,-1
	CLD
	REPNE	SCASB
	DEC	RDI
%endif
	PUSH	RDI
	CALL	StrPrintJoinHC
%ifidni %1,CatPrintHC
	MOV	RAX,[RBP+16]
%endif
%else
%ifndef %%join_one
	PUSH	BYTE 0
%endif
	CALL	StrPrintJoinHC
%ifidni %1,PrintHC
	; Print in StrPrint.HC passes its buffer to PutS and then to Free.
	PUSH	RAX
	PUSH	RAX
	CALL	%2
	POP	RAX
	PRINT_HEAP _FREE
%elifidni %2,StrNewHC
	PUSH	RAX
%ifidni %1,MStrPrintImageHC
	PUSH	QWORD [REL adam_task]
%else
	PUSH	BYTE 0
%endif
	PUSH	RAX
	CALL	%2
	POP	RCX
	PUSH	RAX
	MOV	RAX,RCX
	PRINT_HEAP _FREE
	POP	RAX
%else
%ifidni %1,PrintErrHC
%define %%close_dollar
%elifidni %1,PrintWarnHC
%define %%close_dollar
%endif
%ifdef %%close_dollar
	; PrintErr and PrintWarn close any open command before printing.
	PUSH	RAX
	CALL	GetOutOfDollarHC
	POP	RAX
%endif
	MOV	RDI,RAX
	MOV	RSI,RBP
%if %5
	LEA	RDX,[REL .execute]
%endif
	CALL	%2
%endif
%endif
%else
	HC_FRAME_SETUP %%argc
%if %3=0
	LEA	RSI,[RBP+24]
%elif %3=1
	LEA	RDX,[RBP+32]
%ifnidni %4,0
	MOV	RCX,RBP
%endif
%ifidni %4,HC_PRINT_FRAME
	LEA	R8,[REL .execute]
%endif
%else
	LEA	RCX,[RBP+40]
%ifidni %4,HC_PRINT_FRAME
	MOV	R8,RBP
	LEA	R9,[REL .execute]
%endif
%endif
	CALL	%2
%endif
%ifdef HC_SHARED_RETURNS
	HC_ADAPTER_RETURN HC_RETURN_0
%else
	HC_FRAME_LEAVE
	RET
%endif
%if %5
	HC_COMMAND_EXECUTE %5
%elifidni %4,HC_PRINT_FRAME
	HC_COMMAND_EXECUTE
%endif
%endmacro
