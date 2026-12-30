%include "Kernel/KernelA.inc"

GLOBAL BootDefinesHC
EXTERN BootDefines

SECTION .text
BITS 64

HOLYC_COMMAND BootDefinesHC,BootDefines,0,0,HC_CALL_PRINT
