%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL ATAPIStartStopHC,ATAReadBlksHC,ATAProbeHC,ATAWriteBlksHC
EXTERN ATAPIStartStopCpp,ATAReadBlksCpp,ATAProbeCpp,ATAWriteBlksCpp

SECTION .text
BITS 64
HOLYC_CPP ATAPIStartStopHC,ATAPIStartStopCpp,3,1
HOLYC_CPP ATAReadBlksHC,ATAReadBlksCpp,4
HOLYC_CPP ATAProbeHC,ATAProbeCpp,3
HOLYC_CPP ATAWriteBlksHC,ATAWriteBlksCpp,4

SECTION .note.GNU-stack noalloc noexec nowrite progbits
