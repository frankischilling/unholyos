%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL SysBadFreeHC,SysBadMAllocHC,MemPagAllocHC,MemPagFreeHC
GLOBAL MemPagTaskAllocHC,MemPagTaskFreeHC
EXTERN SysBadFreeCpp,SysBadMAllocCpp,MemPagAllocCpp,MemPagFree
EXTERN MemPagTaskAllocCpp,MemPagTaskFreeCpp

SECTION .text
BITS 64
HOLYC_CPP SysBadFreeHC,SysBadFreeCpp,1
HOLYC_CPP SysBadMAllocHC,SysBadMAllocCpp,1
HOLYC_CPP MemPagAllocHC,MemPagAllocCpp,2
HOLYC_CPP MemPagFreeHC,MemPagFree,2
HOLYC_CPP MemPagTaskAllocHC,MemPagTaskAllocCpp,2
HOLYC_CPP MemPagTaskFreeHC,MemPagTaskFreeCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
