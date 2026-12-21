%include "Kernel/KernelA.inc"

GLOBAL LoadDocDefinesHC
EXTERN LoadDocDefines

SECTION .text
BITS 64

HOLYC_CPP LoadDocDefinesHC,LoadDocDefines,0
