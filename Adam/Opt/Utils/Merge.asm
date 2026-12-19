%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL MergeHC,NewFilesHC
EXTERN MergeCpp,NewFilesCpp

SECTION .text
BITS 64
HOLYC_CPP MergeHC,MergeCpp,3
HOLYC_CPP NewFilesHC,NewFilesCpp,3

SECTION .note.GNU-stack noalloc noexec nowrite progbits
