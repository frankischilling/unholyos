%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL FileUtilityGuard
EXTERN FileUtilitySearchCpp,SysTryHC,SysUntryCpp
GLOBAL CopyHC,MoveHC,CopyTree2HC,CopyTreeHC,DelTreeDirsHC
GLOBAL DelTreeFilesHC,DelTreeHC,TouchFileHC,TouchHC
EXTERN CopyCpp,MoveCpp,CopyTree2Cpp,CopyTreeCpp,DelTreeDirsCpp
EXTERN DelTreeFilesCpp,DelTreeCpp,TouchFileCpp,TouchCpp

SECTION .text
BITS 64
; SysTry saves RDI (owner) and RSI (release). Like DskBlk.HC, clean up
; on the throw stack and leave catch_except clear for the next handler.
FileUtilityGuard:
	PUSH	R12
	MOV	R12,RDX
	LEA	RAX,[REL .accepted]
	PUSH	RAX
	LEA	RAX,[REL .release]
	PUSH	RAX
	CALL	SysTryHC
	MOV	RDI,R12
	CALL	FileUtilitySearchCpp
	MOV	R12,RAX
.done:
	CALL	SysUntryCpp
	MOV	RAX,R12
	POP	R12
	RET
.release:
	PUSH	RBP
	MOV	RBP,RSP
	AND	RSP,-16
	CALL	RSI
	LEAVE
	RET
.accepted:
	XOR	R12D,R12D
	JMP	.done

HOLYC_CPP CopyHC,CopyCpp,2
HOLYC_CPP MoveHC,MoveCpp,2
HOLYC_CPP CopyTree2HC,CopyTree2Cpp,4
HOLYC_CPP CopyTreeHC,CopyTreeCpp,3
HOLYC_CPP DelTreeDirsHC,DelTreeDirsCpp,1
HOLYC_CPP DelTreeFilesHC,DelTreeFilesCpp,1
HOLYC_COMMAND DelTreeHC,DelTreeCpp,2
HOLYC_COMMAND TouchFileHC,TouchFileCpp,3
HOLYC_COMMAND TouchHC,TouchCpp,4

SECTION .note.GNU-stack noalloc noexec nowrite progbits
