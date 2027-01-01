%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL MenuTaskHC,MenuNewSubHC,MenuDelSubHC,MenuEntryWidthHC,DrawMenuHC
EXTERN MenuTask,MenuNewSubCpp,MenuDelSub,MenuEntryWidth,DrawMenu

SECTION .text
BITS 64
HOLYC_CPP MenuTaskHC,MenuTask,0
HOLYC_COMMAND MenuNewSubHC,MenuNewSubCpp,2,0,HC_CALL_USER
HOLYC_COMMAND MenuDelSubHC,MenuDelSub,1,0,HC_CALL_USER
HOLYC_CPP MenuEntryWidthHC,MenuEntryWidth,1
HOLYC_COMMAND DrawMenuHC,DrawMenu,1,0,HC_CALL_PRINT_HEAP

SECTION .note.GNU-stack noalloc noexec nowrite progbits
