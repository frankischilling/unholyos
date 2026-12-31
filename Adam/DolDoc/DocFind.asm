%include "Kernel/KernelA.inc"

GLOBAL DocGoToLineHC,DocFindHC,DocAnchorFindHC,EdFindNextHC,EdSelAllHC
GLOBAL EdFindPairedHC,EdGoToFunHC,EdSelFunHC,EdReplaceHC
GLOBAL PopUpReplaceSkipAllCancelHC,EdFindReplaceHC,EdGoToLineHC
EXTERN DocGoToLineCpp,DocFindCpp,DocAnchorFindCpp,EdFindNextCpp,EdSelAllCpp
EXTERN EdFindPairedCpp,EdGoToFunCpp,EdSelFunCpp,EdReplaceCpp
EXTERN PopUpReplaceSkipAllCancelCpp,EdFindReplace,EdGoToLine

SECTION .text
BITS 64
HOLYC_COMMAND DocGoToLineHC,DocGoToLineCpp,2,1
HOLYC_CPP DocFindHC,DocFindCpp,4,1
HOLYC_CPP DocAnchorFindHC,DocAnchorFindCpp,2,1
HOLYC_CPP EdFindNextHC,EdFindNextCpp,1
HOLYC_CPP EdSelAllHC,EdSelAllCpp,2
HOLYC_CPP EdFindPairedHC,EdFindPairedCpp,5,1
HOLYC_CPP EdGoToFunHC,EdGoToFunCpp,3,1
HOLYC_CPP EdSelFunHC,EdSelFunCpp,2
HOLYC_CPP PopUpReplaceSkipAllCancelHC,PopUpReplaceSkipAllCancelCpp,2
HOLYC_CPP EdFindReplaceHC,EdFindReplace,1
HOLYC_CPP EdReplaceHC,EdReplaceCpp,6
HOLYC_CPP EdGoToLineHC,EdGoToLine,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
