%include "Kernel/KernelA.inc"

BITS 64
GLOBAL PutKeyHC,PutCharsHC
EXTERN PutKey
GLOBAL PutSHC,KeyDescSetHC,KeyDevRemHC,KeyDevAddHC
EXTERN PutSGuestCpp,KeyDescSetCpp,KeyDevRemGuestCpp,KeyDevAddGuestCpp,StrPrintJoinHC
GLOBAL KDInputFilterPutKeyHC,KDInputFilterPutSHC,KDRawPutKeyHC,KDRawPutSHC
EXTERN KDInputFilterPutKeyCpp,KDInputFilterPutSCpp,KDRawPutKeyCpp,KDRawPutSCpp
GLOBAL CtrlAltCBSetHC,CtrlAltCHC,CtrlAltDHC,CtrlAltFHC,CtrlAltMHC
GLOBAL CtrlAltNHC,CtrlAltTHC,CtrlAltVHC,CtrlAltXHC
GLOBAL CtrlAltDelHC,KeyDevInitHC
EXTERN CtrlAltDelCpp,KeyDevInit
EXTERN CtrlAltCBSetGuestCpp,CtrlAltCCpp,CtrlAltDCpp,CtrlAltFCpp,CtrlAltMCpp
EXTERN CtrlAltNCpp,CtrlAltTCpp,CtrlAltVCpp,CtrlAltXCpp

SECTION .text
; The zero-input paths in Kernel/KeyDev.HC leave the caller's RAX alone.
PutKeyHC:
	CMP	QWORD [RSP+8],0
	JNE	.send
	CMP	QWORD [RSP+16],0
	JNE	.send
	RET	16
HOLYC_COMMAND .send,PutKey,2,0,HC_CALL_USER

PutCharsHC:
	CMP	QWORD [RSP+8],0
	JNE	.send
	RET	8
.send:
	; Keep the packed argument in its original slot during every callback.
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RBX
	MOV	RBX,[RBP+16]
.loop:
	MOVZX	EAX,BL
	PUSH	BYTE 0
	PUSH	RAX
	CALL	PutKeyHC
	SHR	RBX,8
	JNZ	.loop
	POP	RBX
	POP	RBP
	RET	8

HC_KERNEL_FRAMES EXTERN
HOLYC_COMMAND PutSHC,PutSGuestCpp,1,0,HC_CALL_USER
HOLYC_PRINT KeyDescSetHC,KeyDescSetCpp,1,HC_JOIN,HC_CALL_USER
HOLYC_COMMAND KeyDevRemHC,KeyDevRemGuestCpp,1,0,HC_CALL_USER
HOLYC_COMMAND KeyDevAddHC,KeyDevAddGuestCpp,4,0,HC_CALL_USER
HOLYC_CPP KDRawPutKeyHC,KDRawPutKeyCpp,2,1
HOLYC_CPP KDRawPutSHC,KDRawPutSCpp,1,1
HOLYC_COMMAND KDInputFilterPutKeyHC,KDInputFilterPutKeyCpp,2,1,HC_CALL_USER
HOLYC_COMMAND KDInputFilterPutSHC,KDInputFilterPutSCpp,1,1,HC_CALL_USER
HOLYC_CPP CtrlAltDelHC,CtrlAltDelCpp,1
HOLYC_CPP CtrlAltCHC,CtrlAltCCpp,1
HOLYC_CPP CtrlAltDHC,CtrlAltDCpp,1
HOLYC_CPP CtrlAltFHC,CtrlAltFCpp,1
HOLYC_CPP CtrlAltMHC,CtrlAltMCpp,1
HOLYC_CPP CtrlAltNHC,CtrlAltNCpp,1
HOLYC_CPP CtrlAltTHC,CtrlAltTCpp,1
HOLYC_CPP CtrlAltVHC,CtrlAltVCpp,1
HOLYC_CPP CtrlAltXHC,CtrlAltXCpp,1
HOLYC_COMMAND CtrlAltCBSetHC,CtrlAltCBSetGuestCpp,5,0,HC_CALL_USER
HOLYC_COMMAND KeyDevInitHC,KeyDevInit,0,1,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
