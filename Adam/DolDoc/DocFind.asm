%include "Kernel/KernelA.inc"

GLOBAL PopUpReplaceSkipAllCancelHC,EdFindReplaceHC,EdGoToLineHC
EXTERN PopUpReplaceSkipAllCancelCpp,EdFindReplace,EdGoToLine

SECTION .text
BITS 64
HOLYC_CPP PopUpReplaceSkipAllCancelHC,PopUpReplaceSkipAllCancelCpp,2
HOLYC_CPP EdFindReplaceHC,EdFindReplace,1
HOLYC_CPP EdGoToLineHC,EdGoToLine,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
