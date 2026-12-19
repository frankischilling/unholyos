%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL DocFormFwdHC,DocFormBwdHC,DocDataFmtHC,DocDataScanHC,DocFormHC
GLOBAL DocMenuEndTaskCBHC,DocMenuTryHC,DocMenuHC,PopUpMenuHC,PopUpFormHC
EXTERN DocFormFwdCpp,DocFormBwdCpp,DocDataFmtCpp,DocDataScanCpp,DocFormCpp
EXTERN DocMenuEndTaskCBCpp,DocMenuTryCpp,DocMenuCpp,PopUpMenuCpp,PopUpFormCpp

HC_KERNEL_FRAMES EXTERN
HOLYC_CPP DocFormFwdHC,DocFormFwdCpp,2
HOLYC_CPP DocFormBwdHC,DocFormBwdCpp,2
HOLYC_CPP DocDataFmtHC,DocDataFmtCpp,3
HOLYC_CPP DocDataScanHC,DocDataScanCpp,2
HOLYC_CPP DocFormHC,DocFormCpp,5
HOLYC_CPP DocMenuEndTaskCBHC,DocMenuEndTaskCBCpp,0
HOLYC_CPP DocMenuTryHC,DocMenuTryCpp,2
HOLYC_CPP DocMenuHC,DocMenuCpp,2
HOLYC_CPP PopUpMenuHC,PopUpMenuCpp,2
HOLYC_CPP PopUpFormHC,PopUpFormCpp,5

SECTION .note.GNU-stack noalloc noexec nowrite progbits
