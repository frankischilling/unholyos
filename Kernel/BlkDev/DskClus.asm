%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL ClusNumNextHC:function (ClusNumNextHC.end-ClusNumNextHC)
GLOBAL ClusBlkReadHC:function (ClusBlkReadHC.end-ClusBlkReadHC)
GLOBAL ClusBlkWriteHC:function (ClusBlkWriteHC.end-ClusBlkWriteHC)
EXTERN ClusNumNext,ClusBlkReadCpp,ClusBlkWriteCpp
EXTERN DrvChkHC,DrvLockHC,DrvUnlockHC,SysTryHC,SysUntryHC,RaiseHolyC

SECTION .text
BITS 64

; DskClus.HC checks the drive even for an empty request. SysTry saves
; R12 before DrvLock returns. Keep the ownership bit in the saved frame.
; Preserve FileWrite's byte length beside that bit. The public
; ClusBlkWrite always supplies a whole number of sectors.
%macro CLUS_REQUEST 3
%1:
	HC_FRAME_SETUP %3
%ifidn %1,ClusBlkWriteHC
EXTERN ClusBlkWriteFileCpp
GLOBAL ClusBlkWriteHC.file
	XOR	EAX,EAX
	JMP	SHORT .save
.file:
	HC_FRAME_SETUP %3
	HC_FILE_BLOCKS RAX
.save:
	PUSH	RAX
%endif
	PUSH	BYTE 1
	PUSH	QWORD [RBP+16]
	CALL	DrvChkHC
%ifidn %1,ClusBlkWriteHC
	POP	R11
%endif
	MOV	RAX,[RBP+%3*8]
	CMP	QWORD [RBP+%3*8+8],0
	JLE	HC_RETURN_%3
	PUSH	R12
	PUSH	R13
	SUB	RSP,16
	MOV	R12,RSP
	MOV	QWORD [R12],0
%ifidn %1,ClusBlkWriteHC
	MOV	[R12+8],R11
%endif
	LEA	RAX,[REL .accepted]
	PUSH	RAX
	LEA	RAX,[REL .catch]
	PUSH	RAX
	CALL	SysTryHC
	PUSH	QWORD [RBP+16]
	CALL	DrvLockHC
	MOV	[R12],RAX
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RDX,[RBP+32]
%if %3=4
	MOV	RCX,[RBP+40]
	MOV	R8,RBP
	LEA	R9,[REL .execute]
%else
	MOV	RCX,RBP
	LEA	R8,[REL .execute]
%endif
%ifidn %1,ClusBlkWriteHC
	CMP	QWORD [R12+8],0
	JE	.public
	MOV	RCX,[R12+8]
	CALL	ClusBlkWriteFileCpp
	JMP	.result
.public:
%endif
	CALL	%2
.result:
	TEST	RDX,RDX
	JZ	.normal
	MOV	RDI,RDX
	CALL	RaiseHolyC
	UD2
.normal:
	MOV	R13,RAX
	CALL	.catch
	JMP	.cleanup
.catch:
	CMP	QWORD [R12],0
	JE	.leave
	MOV	QWORD [R12],0
	PUSH	BYTE 0
	PUSH	QWORD [RBP+16]
	CALL	DrvUnlockHC
.leave:
	RET
.accepted:
	XOR	R13D,R13D
.cleanup:
	CALL	SysUntryHC
	MOV	RAX,R13
	ADD	RSP,16
	POP	R13
	POP	R12
	JMP	HC_RETURN_%3
	HC_COMMAND_EXECUTE
%1 %+ .end:
%endmacro

CLUS_REQUEST ClusNumNextHC,ClusNumNext,3

CLUS_REQUEST ClusBlkReadHC,ClusBlkReadCpp,4

CLUS_REQUEST ClusBlkWriteHC,ClusBlkWriteCpp,4

SECTION .note.GNU-stack noalloc noexec nowrite progbits
