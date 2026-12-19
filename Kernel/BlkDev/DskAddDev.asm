%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL BlkDevLockFwdingSetHC,SysGetI64HC
EXTERN BlkDevLockFwdingSetCpp,SysGetI64Cpp
GLOBAL GetBaseUnitHC
EXTERN GetBaseUnitCpp
GLOBAL BlkDevsInitAllHC
EXTERN BlkDevsInitAllCpp

SECTION .text
BITS 64
HOLYC_CPP BlkDevLockFwdingSetHC,BlkDevLockFwdingSetCpp,1
HOLYC_CPP SysGetI64HC,SysGetI64Cpp,0
HOLYC_CPP GetBaseUnitHC,GetBaseUnitCpp,1,1
HOLYC_CPP BlkDevsInitAllHC,BlkDevsInitAllCpp,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
