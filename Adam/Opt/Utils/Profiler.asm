%include "Kernel/KernelA.inc"

GLOBAL ProfTimerIntHC,ProfHC,ProfCompareHC,ProfRepHC
EXTERN ProfTimerIntCpp,ProfCpp,ProfCompareCpp,ProfRepCpp

SECTION .text
BITS 64

HOLYC_CPP ProfTimerIntHC,ProfTimerIntCpp,1
HOLYC_CPP ProfHC,ProfCpp,2
HOLYC_CPP ProfCompareHC,ProfCompareCpp,2
HOLYC_CPP ProfRepHC,ProfRepCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
