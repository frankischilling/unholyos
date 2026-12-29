BITS 64
%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN
SECTION .text

GLOBAL GR2MVHC,SndShiftHC,AUWriteHC
GLOBAL ScrnCastCDateDelta:function (ScrnCastCDateDelta.end-ScrnCastCDateDelta)
EXTERN GR2MVCpp,SndShiftCpp,AUWriteCpp

HOLYC_COMMAND GR2MVHC,GR2MVCpp,3
HOLYC_CPP SndShiftHC,SndShiftCpp,2
HOLYC_CPP AUWriteHC,AUWriteCpp,4

; AUWrite and WinMgrSleep round the scaled delta to F64 before ToI64.
ScrnCastCDateDelta:
	PUSH	RSI
	PUSH	RDI
	FLD	QWORD [RSP]
	FSUB	QWORD [RSP+8]
	FIMUL	DWORD [REL SCRNCAST_CDATE_FREQ]
	FSTP	QWORD [RSP]
	FLD	QWORD [RSP]
	FISTTP	QWORD [RSP]
	POP	RAX
	ADD	RSP,8
	RET
.end:

SECTION .rodata
SCRNCAST_CDATE_FREQ: DD 49710

SECTION .note.GNU-stack noalloc noexec nowrite progbits
