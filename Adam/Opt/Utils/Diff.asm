%include "Kernel/KernelA.inc"

GLOBAL PopUpDiffMenuHC,DiffEntriesCompareHC,DiffSelHC,DiffSubHC,DiffBinsHC,ZRepCompareHC
EXTERN PopUpDiffMenuCpp,DiffEntriesCompareCpp,DiffSelCpp,DiffSubCpp,DiffBinsCpp,ZRepCompareCpp
GLOBAL DiffHC,ZipRepHC
EXTERN DiffCpp,ZipRepCpp

SECTION .text
BITS 64
HOLYC_CPP PopUpDiffMenuHC,PopUpDiffMenuCpp,0
HOLYC_CPP DiffEntriesCompareHC,DiffEntriesCompareCpp,2
HOLYC_CPP DiffSelHC,DiffSelCpp,10
HOLYC_CPP DiffSubHC,DiffSubCpp,12,1
HOLYC_CPP DiffBinsHC,DiffBinsCpp,2,1
HOLYC_CPP ZRepCompareHC,ZRepCompareCpp,2
HOLYC_CPP DiffHC,DiffCpp,3
HOLYC_COMMAND ZipRepHC,ZipRepCpp,3

SECTION .note.GNU-stack noalloc noexec nowrite progbits
