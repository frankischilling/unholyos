%include "Kernel/KernelA.inc"

GLOBAL ProgressBarsRegTfHC
EXTERN ProgressBarsRegTfCpp

SECTION .text
BITS 64

HOLYC_CPP ProgressBarsRegTfHC,ProgressBarsRegTfCpp,1
