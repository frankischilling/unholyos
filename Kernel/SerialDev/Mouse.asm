%include "Kernel/KernelA.inc"

GLOBAL GridInitHC,MsUpdateHC,MsSetHC,MsInitHC
GLOBAL MsHardPktReadHC,MsHardGetTypeHC,MsHardRstHC,KbdMsRstHC
EXTERN MsHardPktRead,MsHardGetTypeCpp,MsHardRst,KbdMsRst
GLOBAL MsHardSpeedSetHC,MsHardSetPreHC,MsHardSetPostHC,MsHardHndlrHC,MsHardSetHC
EXTERN GridInitCpp,MsUpdate,MsSetCpp,MsInit
EXTERN MsHardSpeedSet,MsHardSetPre,MsHardSetPost,MsHardHndlr,MsHardSet
GLOBAL MsHardDrvrInstallHC,KbdMsHndlrHC,KbdMsInitHC
EXTERN MsHardDrvrInstall,KbdMsHndlrGuestCpp,KbdMsInitCpp

SECTION .text
BITS 64
HC_KERNEL_FRAMES EXTERN
HOLYC_CPP GridInitHC,GridInitCpp,0
HOLYC_CPP MsUpdateHC,MsUpdate,5
HOLYC_CPP MsSetHC,MsSetCpp,5
HOLYC_CPP MsInitHC,MsInit,0
HOLYC_CPP MsHardPktReadHC,MsHardPktRead,0
HOLYC_CPP MsHardGetTypeHC,MsHardGetTypeCpp,0
HOLYC_CPP MsHardRstHC,MsHardRst,0,1
HOLYC_CPP MsHardSpeedSetHC,MsHardSpeedSet,0
HOLYC_CPP MsHardSetPreHC,MsHardSetPre,0
HOLYC_CPP MsHardSetPostHC,MsHardSetPost,0
HOLYC_CPP MsHardHndlrHC,MsHardHndlr,0
HOLYC_CPP MsHardSetHC,MsHardSet,5
HOLYC_CPP KbdMsRstHC,KbdMsRst,0
; Mouse.HC accepts a dummy argument for Spawn in KMain.HC.
HOLYC_CPP MsHardDrvrInstallHC,MsHardDrvrInstall,1,1
HOLYC_COMMAND KbdMsHndlrHC,KbdMsHndlrGuestCpp,2,0,HC_CALL_USER
HOLYC_CPP KbdMsInitHC,KbdMsInitCpp,0

; Mouse.HC mixes I64 and F64 operands. Follow the x87 stores emitted by
; Compiler/BackFA.HC. FSTP rounds to binary64, FISTTP truncates ST0 directly.
GLOBAL MsScalePos:function (MsScalePos.end-MsScalePos)
GLOBAL MsUnscalePos:function (MsUnscalePos.end-MsUnscalePos)
GLOBAL MsSnapPos:function (MsSnapPos.end-MsSnapPos)
GLOBAL MsHardScale:function (MsHardScale.end-MsHardScale)
GLOBAL MsHardUnscale:function (MsHardUnscale.end-MsHardUnscale)
GLOBAL MsHardEdge:function (MsHardEdge.end-MsHardEdge)
GLOBAL MsHardSpeed:function (MsHardSpeed.end-MsHardSpeed)

; Round at a HolyC temporary, without rounding the next operand.
%macro MS_F64 0
	FSTP	QWORD [RSP]
	FLD	QWORD [RSP]
%endmacro

; MsUpdate converts the product to F64 before ToI64.
MsScalePos:
	PUSH	RSI
	PUSH	RDI
	FILD	QWORD [RSP]
	FMUL	QWORD [RSP+8]
	MS_F64
	FISTTP	QWORD [RSP+8]
	ADD	RSP,8
	POP	RAX
	RET
.end:

; MsSet converts the difference to F64 before dividing.
MsUnscalePos:
	PUSH	RSI
	PUSH	RDI
	FILD	QWORD [RSP]
	MS_F64
	FDIV	QWORD [RSP+8]
	FISTTP	QWORD [RSP+8]
	ADD	RSP,8
	POP	RAX
	RET
.end:

; Inline KMathA.HC::_TRUNC with its F64 argument. The integral result
; can exceed the I64 range when the grid spacing is small.
%macro MS_TRUNC 0
	FSTP	QWORD [RSP]
	FSTCW	WORD [RSP+8]
	MOV	AX,[RSP+8]
	OR	AX,0x0C00
	MOV	[RSP+10],AX
	FLDCW	WORD [RSP+10]
	FLD	QWORD [RSP]
	FRNDINT
	FLDCW	WORD [RSP+8]
%endmacro

; presnap, grid spacing, grid offset
MsSnapPos:
	PUSH	RDX
	PUSH	RSI
	PUSH	RDI
	SUB	RSP,8
	FILD	QWORD [RSP+8]
	FDIV	QWORD [RSP+16]
	MS_TRUNC
	FMUL	QWORD [RSP+16]
	MS_F64
	FADD	QWORD [RSP+24]
	FISTTP	QWORD [RSP+24]
	ADD	RSP,24
	POP	RAX
	RET
.end:

; position, hardware scale, grid speed
%macro MS_HARD_AXIS 1
	PUSH	RDX
	PUSH	RSI
	PUSH	RDI
	FILD	QWORD [RSP]
	%1	QWORD [RSP+8]
	MS_F64
	%1	QWORD [RSP+16]
	FISTTP	QWORD [RSP+16]
	ADD	RSP,16
	POP	RAX
	RET
%endmacro

MsHardScale:
	MS_HARD_AXIS FMUL
.end:

MsHardUnscale:
	MS_HARD_AXIS FDIV
.end:

; MsHardSetPost uses the integer mouse offset, even with grid snap off.
MsHardEdge:
	PUSH	RCX
	PUSH	RDX
	PUSH	RSI
	PUSH	RDI
	FILD	QWORD [RSP]
	FMUL	QWORD [RSP+8]
	MS_F64
	FDIV	QWORD [RSP+16]
	MS_TRUNC
	FMUL	QWORD [RSP+16]
	FSTP	QWORD [RSP]
	FILD	QWORD [RSP+24]
	FADD	QWORD [RSP]
	FISTTP	QWORD [RSP+24]
	ADD	RSP,24
	POP	RAX
	RET
.end:

MsHardSpeed:
	PUSH	RDX
	PUSH	RSI
	PUSH	RDI
	FILD	QWORD [RSP]
	FSQRT
	FSTP	QWORD [RSP]
	FILD	QWORD [RSP+8]
	FMUL	QWORD [RSP]
	FSTP	QWORD [RSP]
	FILD	QWORD [RSP+16]
	FDIVR	QWORD [RSP]
	FSTP	QWORD [RSP+16]
	ADD	RSP,16
	POP	RAX
	RET
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
