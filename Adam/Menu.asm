%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL MenuTaskHC,MenuNewSubHC,MenuDelSubHC,MenuEntryWidthHC,DrawMenuHC
EXTERN MenuTask,MenuNewSubCpp,MenuDelSub,MenuEntryWidth,DrawMenu

SECTION .text
BITS 64
HOLYC_CPP MenuTaskHC,MenuTask,0
HOLYC_COMMAND MenuNewSubHC,MenuNewSubCpp,2
GLOBAL MenuFileBodyHC
EXTERN MenuFileBodyCpp
HOLYC_CPP MenuFileBodyHC,MenuFileBodyCpp,4
HOLYC_CPP MenuDelSubHC,MenuDelSub,1
HOLYC_CPP MenuEntryWidthHC,MenuEntryWidth,1
HOLYC_CPP DrawMenuHC,DrawMenu,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
