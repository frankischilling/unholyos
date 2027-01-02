%include "Kernel/KernelA.inc"

GLOBAL PopUp1HC,PopUp2HC,PopUpOkHC,PopUpCancelOkHC
EXTERN PopUp1Cpp,PopUp2Cpp,PopUpOkGuestCpp,PopUpCancelOkGuestCpp
GLOBAL AdamFileHC,PopUpFileHC,PopUpRunFileHC
EXTERN AdamFileCpp,PopUpFileCpp,PopUpRunFileCpp

SECTION .text
BITS 64

HC_KERNEL_FRAMES EXTERN
HOLYC_COMMAND PopUp1HC,PopUp1Cpp,4,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND PopUp2HC,PopUp2Cpp,6,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND PopUpOkHC,PopUpOkGuestCpp,2,1,HC_CALL_USER
HOLYC_COMMAND PopUpCancelOkHC,PopUpCancelOkGuestCpp,2,1,HC_CALL_USER
HOLYC_CPP AdamFileHC,AdamFileCpp,2
HOLYC_CPP PopUpFileHC,PopUpFileCpp,4
HOLYC_PRINT PopUpRunFileHC,PopUpRunFileCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
