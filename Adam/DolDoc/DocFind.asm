%include "Kernel/KernelA.inc"

GLOBAL PopUpReplaceSkipAllCancelHC,EdFindReplaceHC
EXTERN PopUpReplaceSkipAllCancelCpp,_Z13EdFindReplaceR4CDoc

SECTION .text
BITS 64
HOLYC_CPP PopUpReplaceSkipAllCancelHC,PopUpReplaceSkipAllCancelCpp,2
HOLYC_CPP EdFindReplaceHC,_Z13EdFindReplaceR4CDoc,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
