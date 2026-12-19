%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL HasLowerHC,HashFunSegFindHC,FunSegCacheAddHC,FunSegCacheFindHC,StrPrintFunSegHC
EXTERN HasLowerCpp,HashFunSegFindCpp,FunSegCacheAddCpp,FunSegCacheFindCpp,StrPrintFunSegCpp

SECTION .text
BITS 64
HOLYC_CPP HasLowerHC,HasLowerCpp,1
HOLYC_CPP HashFunSegFindHC,HashFunSegFindCpp,5
HOLYC_CPP FunSegCacheAddHC,FunSegCacheAddCpp,2
HOLYC_CPP FunSegCacheFindHC,FunSegCacheFindCpp,2
HOLYC_CPP StrPrintFunSegHC,StrPrintFunSegCpp,4

SECTION .note.GNU-stack noalloc noexec nowrite progbits
