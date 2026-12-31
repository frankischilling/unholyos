%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL LexFilePushHC,LexFilePopHC,LexDollarHC,LexIncludeStrHC,LexDocReadHC,LexInStrHC
EXTERN LexFilePushCpp,LexFilePopCpp,LexDollarCpp,LexIncludeStrGuestCpp,LexInStrCpp
EXTERN LexDocReadCpp
GLOBAL CmpCtrlNewHC,CmpCtrlDelHC,CmpCtrlSizeHC,LexHC,LexGetCharHC,LexFirstRemHC,LexAttachDocHC
GLOBAL PrsKeyWordHC,LexSkipEolHC
EXTERN CmpCtrlNewGuestCpp,CmpCtrlDelGuestCpp,CmpCtrlSizeCpp,LexEntryCpp,LexGetCharGuestCpp,LexFirstRemCpp,LexAttachDocCpp
EXTERN PrsKeyWordCpp,LexSkipEolGuestCpp

HOLYC_COMMAND LexFilePushHC,LexFilePushCpp,1,0,HC_CALL_USER
HOLYC_COMMAND LexFilePopHC,LexFilePopCpp,1,0,HC_CALL_USER
HOLYC_COMMAND CmpCtrlNewHC,CmpCtrlNewGuestCpp,3,0,HC_CALL_USER
HOLYC_COMMAND CmpCtrlDelHC,CmpCtrlDelGuestCpp,1,0,HC_CALL_USER
HOLYC_CPP CmpCtrlSizeHC,CmpCtrlSizeCpp,1
HOLYC_CPP LexDollarHC,LexDollarCpp,3
HOLYC_COMMAND LexGetCharHC,LexGetCharGuestCpp,1,0,HC_CALL_USER
HOLYC_COMMAND LexSkipEolHC,LexSkipEolGuestCpp,1,0,HC_CALL_USER
HOLYC_CPP LexFirstRemHC,LexFirstRemCpp,3
HOLYC_COMMAND LexIncludeStrHC,LexIncludeStrGuestCpp,4,0,HC_CALL_USER
HOLYC_COMMAND LexDocReadHC,LexDocReadCpp,2,0,HC_CALL_USER
HOLYC_COMMAND LexAttachDocHC,LexAttachDocCpp,6,0,HC_CALL_USER
HOLYC_COMMAND LexInStrHC,LexInStrCpp,4,0,HC_CALL_USER
HOLYC_COMMAND LexHC,LexEntryCpp,1,0,HC_CALL_USER
HOLYC_CPP PrsKeyWordHC,PrsKeyWordCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
