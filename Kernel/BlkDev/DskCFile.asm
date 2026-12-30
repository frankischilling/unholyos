%include "Kernel/KernelA.inc"

GLOBAL FileGuard:function (FileGuard.end-FileGuard)
GLOBAL FileCleanup:function (FileCleanup.end-FileCleanup)
GLOBAL FileGuard.release,FileCleanup.accepted
EXTERN SysTryHC,SysUntryHC,SysTryCpp,SysUntryCpp,_SAVE_EXCEPT_REGS

SECTION .text
BITS 64

; RDI and RSI survive in the SysTry record. Release the owner's
; allocations on the throw stack. A handler can set catch_except to
; resume with a zero result. CExcept restores R12-R15 but omits RBX,
; which a SysV caller may still be using when we resume.
FileGuard:
	PUSH	RBX
	PUSH	RCX
	PUSH	RDX
	LEA	RAX,[REL .accepted]
	PUSH	RAX
	LEA	RAX,[REL .release]
	PUSH	RAX
	CALL	SysTryHC
	POP	RDI
	POP	RAX
	CALL	RAX
	MOV	RBX,RAX
.done:
	CALL	SysUntryHC
	MOV	RAX,RBX
	POP	RBX
	RET
.release:
	PUSH	RBP
	MOV	RBP,RSP
	AND	RSP,-16
	CALL	RSI
	LEAVE
	RET
.accepted:
	ADD	RSP,16
	XOR	EBX,EBX
	JMP	.done
.end:

; A private owner has no matching try in the HolyC source. Link a
; stack record so a throw still releases its temporary objects without
; allocating from the guest's heap. RSP points at the record itself.
%define FILE_FRAME ((CExcept_SIZE+15) & -16)
FileCleanup:
	PUSH	RBX
	PUSH	RCX
	PUSH	RDX
	SUB	RSP,FILE_FRAME
	MOV	RAX,RSP
	LEA	RCX,[REL FileGuard.release]
	MOV	[RAX+CExcept_HNDLR_CATCH],RCX
	LEA	RCX,[REL .accepted]
	MOV	[RAX+CExcept_HNDLR_UNTRY],RCX
	MOV	[RAX+CExcept_RSP],RSP
	MOV	[RAX+CExcept_RBP],RBP
	PUSHFQ
	POP	QWORD [RAX+CExcept_RFLAGS]
	PUSH	RAX
	CALL	_SAVE_EXCEPT_REGS
	MOV	RDI,RAX
	CALL	SysTryCpp
	MOV	RDI,[RSP+FILE_FRAME]
	CALL	[RSP+FILE_FRAME+8]
	MOV	RBX,RAX
.done:
	CALL	SysUntryCpp
	MOV	RAX,RBX
	ADD	RSP,FILE_FRAME+16
	POP	RBX
	RET
.accepted:
	XOR	EBX,EBX
	JMP	.done
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
