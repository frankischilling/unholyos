%include "Kernel/KernelA.inc"

GLOBAL MGFindHC,Merge2HC
EXTERN MGFindCpp,Merge2Cpp
GLOBAL MergeHC,NewFilesHC
EXTERN MergeCpp,NewFilesCpp

SECTION .text
BITS 64
HOLYC_CPP MGFindHC,MGFindCpp,2
HOLYC_CPP Merge2HC,Merge2Cpp,4
HOLYC_COMMAND MergeHC,MergeCpp,3
HOLYC_COMMAND NewFilesHC,NewFilesCpp,3

SECTION .note.GNU-stack noalloc noexec nowrite progbits
