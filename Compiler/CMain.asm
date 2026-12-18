%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL CmpHC,ExePutSHC,ExeFileHC,StreamExePrintHC
GLOBAL ExePutSBodyHC
EXTERN ExePutSBodyCpp
EXTERN CmpCpp,ExePutSCpp,ExeFileCpp,StreamExePrintCpp
GLOBAL LexStmt2BinHC
EXTERN LexStmt2BinCpp
GLOBAL CmpFixUpJITAsmHC,CmpFixUpAOTAsmHC
EXTERN CmpFixUpJITAsmCpp,CmpFixUpAOTAsmCpp
GLOBAL CmpJoinHC,CmpBufHC,CmpJoinBodyHC
EXTERN CmpJoinCpp,CmpBufCpp,CmpJoinBodyCpp
GLOBAL ExePrintHC,RunFileHC,ExePutS2HC,ExePrint2HC,ExeFile2HC,RunFile2HC
EXTERN ExePrintCpp,RunFileCpp,ExePutS2Cpp,ExePrint2Cpp,ExeFile2Cpp,RunFile2Cpp
GLOBAL CInitBootHC,CInitHC
EXTERN CInitBootCpp,CInitCpp
GLOBAL UHC,UiHC,UnHC
EXTERN UCpp,UiCpp,UnCpp
GLOBAL InstEntriesCompareHC,InstEntryFindHC,UAsmHashLoadHC
EXTERN InstEntriesCompareCpp,InstEntryFindCpp,UAsmHashLoadCpp

HOLYC_CPP LexStmt2BinHC,LexStmt2BinCpp,3
HOLYC_CPP CmpJoinHC,CmpJoinCpp,4
HOLYC_CPP CmpBufHC,CmpBufCpp,5
HOLYC_CPP CmpJoinBodyHC,CmpJoinBodyCpp,2
HOLYC_CPP CmpHC,CmpCpp,4
HOLYC_CPP ExePutSHC,ExePutSCpp,4
HOLYC_CPP ExePutSBodyHC,ExePutSBodyCpp,2
HOLYC_PRINT ExePrintHC,ExePrintCpp,1
HOLYC_CPP ExeFileHC,ExeFileCpp,2
HOLYC_PRINT RunFileHC,RunFileCpp,2
HOLYC_CPP ExePutS2HC,ExePutS2Cpp,3
HOLYC_PRINT ExePrint2HC,ExePrint2Cpp,1
HOLYC_CPP ExeFile2HC,ExeFile2Cpp,2
HOLYC_PRINT RunFile2HC,RunFile2Cpp,2
HOLYC_PRINT StreamExePrintHC,StreamExePrintCpp,1,1
HOLYC_CPP CmpFixUpJITAsmHC,CmpFixUpJITAsmCpp,2
HOLYC_CPP CmpFixUpAOTAsmHC,CmpFixUpAOTAsmCpp,2
HOLYC_CPP CInitBootHC,CInitBootCpp,0
; CompilerB.HH passes Bool first. CMain.HC leaves that word on the stack.
HOLYC_CPP CInitHC,CInitCpp,0
HOLYC_CPP InstEntriesCompareHC,InstEntriesCompareCpp,2
HOLYC_CPP InstEntryFindHC,InstEntryFindCpp,3
HOLYC_CPP UAsmHashLoadHC,UAsmHashLoadCpp,0
HOLYC_CPP UHC,UCpp,3
HOLYC_CPP UiHC,UiCpp,5
HOLYC_CPP UnHC,UnCpp,3

SECTION .note.GNU-stack noalloc noexec nowrite progbits
