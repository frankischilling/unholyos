%include "Kernel/KernelA.inc"

BITS 64
GLOBAL PutKeyHC,PutCharsHC
EXTERN PutKeyCpp,PutCharsCpp

SECTION .text
; The zero-input paths in Kernel/KeyDev.HC leave the caller's RAX alone.
PutKeyHC:
	CMP	QWORD [RSP+8],0
	JNE	.send
	CMP	QWORD [RSP+16],0
	JNE	.send
	RET	16
HOLYC_CPP .send,PutKeyCpp,2

PutCharsHC:
	CMP	QWORD [RSP+8],0
	JNE	.send
	RET	8
HOLYC_CPP .send,PutCharsCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
