%include "Kernel/KernelA.inc"

GLOBAL ProgressBarsRegTfHC
EXTERN ProgressBarsRegTfCpp

SECTION .text
BITS 64

HOLYC_COMMAND ProgressBarsRegTfHC,ProgressBarsRegTfCpp,1,0,HC_CALL_PRINT
