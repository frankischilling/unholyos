%include "Kernel/KernelA.inc"

GLOBAL DirTreeSerializeSizeHC,DirTreeSerializeFillHC,DirTreeSerializeHC
GLOBAL DirTreeUnserialize2HC,DirTreeUnserializeHC,FOFlattenHC
GLOBAL Size1HC,SizeHC,FileCntHC,FFHC,ZipHC,UnzipHC
EXTERN DirTreeSerializeSizeCpp,DirTreeSerializeFillCpp,DirTreeSerializeCpp
EXTERN DirTreeUnserialize2Cpp,DirTreeUnserializeCpp,FOFlattenCpp
EXTERN _MALLOC,_FREE
EXTERN Size1Cpp,SizeCpp,FileCntCpp,FFCpp,ZipCpp,UnzipCpp

SECTION .text
BITS 64
HOLYC_CPP DirTreeSerializeSizeHC,DirTreeSerializeSizeCpp,1
HOLYC_CPP DirTreeSerializeFillHC,DirTreeSerializeFillCpp,2
HOLYC_COMMAND DirTreeSerializeHC,DirTreeSerializeCpp,2,0,HC_CALL_USER

; ADskB.HC recurses into both sub and next. Keep just the HolyC frame
; for a sibling. CDirTreeStep returns the cursor in RAX and slot in RDX.
DirTreeUnserialize2HC:
	HC_FRAME_SETUP 2
	MOV	RDX,RBP
	LEA	RCX,[REL .execute]
	CALL	DirTreeUnserialize2Cpp
	HC_FRAME_LEAVE
	TEST	RDX,RDX
	JZ	.done
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RDX
	PUSH	RAX
	CALL	DirTreeUnserialize2HC
	POP	RBP
.done:	RET	16
	HC_COMMAND_EXECUTE HC_CALL_USER

HOLYC_COMMAND DirTreeUnserializeHC,DirTreeUnserializeCpp,1,0,HC_CALL_USER
HOLYC_COMMAND FOFlattenHC,FOFlattenCpp,3,0,HC_CALL_USER
HOLYC_COMMAND Size1HC,Size1Cpp,3
HOLYC_COMMAND SizeHC,SizeCpp,3,0,HC_CALL_USER
HOLYC_CPP FileCntHC,FileCntCpp,1
HOLYC_COMMAND FFHC,FFCpp,2,0,HC_CALL_USER
HOLYC_COMMAND ZipHC,ZipCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND UnzipHC,UnzipCpp,2,0,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
