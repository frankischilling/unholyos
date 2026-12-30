%include "Kernel/KernelA.inc"

GLOBAL LoadDocDefinesHC
EXTERN LoadDocDefinesGuestCpp

SECTION .text
BITS 64

HOLYC_COMMAND LoadDocDefinesHC,LoadDocDefinesGuestCpp,0,0,HC_CALL_PRINT
