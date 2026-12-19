%include "Kernel/KernelA.inc"

GLOBAL PopUp1HC,PopUp2HC,PopUpOkHC,PopUpCancelOkHC
EXTERN PopUp1Cpp,PopUp2Cpp,PopUpOkCpp,PopUpCancelOkCpp
GLOBAL AdamFileHC,PopUpFileHC,PopUpRunFileHC
EXTERN AdamFileCpp,PopUpFileCpp,PopUpRunFileCpp

SECTION .text
BITS 64

HC_KERNEL_FRAMES EXTERN
HOLYC_CPP PopUp1HC,PopUp1Cpp,4
HOLYC_CPP PopUp2HC,PopUp2Cpp,6
HOLYC_CPP PopUpOkHC,PopUpOkCpp,2,1
HOLYC_CPP PopUpCancelOkHC,PopUpCancelOkCpp,2,1
HOLYC_CPP AdamFileHC,AdamFileCpp,2
HOLYC_CPP PopUpFileHC,PopUpFileCpp,4
HOLYC_PRINT PopUpRunFileHC,PopUpRunFileCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
