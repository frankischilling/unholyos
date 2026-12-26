%include "Kernel/KernelA.inc"

SECTION .text
GLOBAL BootProbePutKeyHC,BootProbePutSHC
EXTERN BootProbePutKeyCpp,BootProbePutSCpp

HOLYC_CPP BootProbePutKeyHC,BootProbePutKeyCpp,2
HOLYC_CPP BootProbePutSHC,BootProbePutSCpp,1

GLOBAL BootGrSetupHC
EXTERN BootGrSetupCpp
HOLYC_CPP BootGrSetupHC,BootGrSetupCpp,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
