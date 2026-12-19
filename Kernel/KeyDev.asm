%include "Kernel/KernelA.inc"

BITS 64
GLOBAL PutKeyHC,PutCharsHC
EXTERN PutKeyCpp,PutCharsCpp
GLOBAL PutSHC,KeyDescSetHC,KeyDevRemHC,KeyDevAddHC
EXTERN PutS,KeyDescSetCpp,KeyDevRemCpp,KeyDevAddCpp
GLOBAL KDInputFilterPutKeyHC,KDInputFilterPutSHC,KDRawPutKeyHC,KDRawPutSHC
EXTERN KDInputFilterPutKeyCpp,KDInputFilterPutSCpp,KDRawPutKeyCpp,KDRawPutSCpp
GLOBAL CtrlAltCBSetHC,CtrlAltCHC,CtrlAltDHC,CtrlAltFHC,CtrlAltMHC
GLOBAL CtrlAltNHC,CtrlAltTHC,CtrlAltVHC,CtrlAltXHC
GLOBAL CtrlAltDelHC,KeyDevInitHC
EXTERN CtrlAltDelCpp,KeyDevInit
EXTERN CtrlAltCBSetCpp,CtrlAltCCpp,CtrlAltDCpp,CtrlAltFCpp,CtrlAltMCpp
EXTERN CtrlAltNCpp,CtrlAltTCpp,CtrlAltVCpp,CtrlAltXCpp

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

HC_KERNEL_FRAMES EXTERN
HOLYC_CPP PutSHC,PutS,1
HOLYC_PRINT KeyDescSetHC,KeyDescSetCpp,1,1
HOLYC_CPP KeyDevRemHC,KeyDevRemCpp,1
HOLYC_CPP KeyDevAddHC,KeyDevAddCpp,4
HOLYC_CPP KDRawPutKeyHC,KDRawPutKeyCpp,2,1
HOLYC_CPP KDRawPutSHC,KDRawPutSCpp,1,1
HOLYC_CPP KDInputFilterPutKeyHC,KDInputFilterPutKeyCpp,2,1
HOLYC_CPP KDInputFilterPutSHC,KDInputFilterPutSCpp,1,1
HOLYC_CPP CtrlAltDelHC,CtrlAltDelCpp,1
HOLYC_CPP CtrlAltCHC,CtrlAltCCpp,1
HOLYC_CPP CtrlAltDHC,CtrlAltDCpp,1
HOLYC_CPP CtrlAltFHC,CtrlAltFCpp,1
HOLYC_CPP CtrlAltMHC,CtrlAltMCpp,1
HOLYC_CPP CtrlAltNHC,CtrlAltNCpp,1
HOLYC_CPP CtrlAltTHC,CtrlAltTCpp,1
HOLYC_CPP CtrlAltVHC,CtrlAltVCpp,1
HOLYC_CPP CtrlAltXHC,CtrlAltXCpp,1
HOLYC_CPP CtrlAltCBSetHC,CtrlAltCBSetCpp,5
HOLYC_CPP KeyDevInitHC,KeyDevInit,0,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
