%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL EdOverStrikeCBHC,EdAutoSaveCBHC,EdFilterCBHC
GLOBAL EdDollarCBHC,EdMoreCBHC,EdDollarTypeCBHC
GLOBAL PlainHC
EXTERN EdOverStrikeCBCpp,EdAutoSaveCBCpp,EdFilterCBCpp
EXTERN EdDollarCBCpp,EdMoreCBCpp,EdDollarTypeCBCpp
EXTERN PlainGuestCpp

SECTION .text
BITS 64

HOLYC_CPP EdOverStrikeCBHC,EdOverStrikeCBCpp,3
HOLYC_CPP EdAutoSaveCBHC,EdAutoSaveCBCpp,3
HOLYC_CPP EdFilterCBHC,EdFilterCBCpp,3
HOLYC_CPP EdDollarCBHC,EdDollarCBCpp,3
HOLYC_CPP EdMoreCBHC,EdMoreCBCpp,3
HOLYC_CPP EdDollarTypeCBHC,EdDollarTypeCBCpp,3
HOLYC_COMMAND PlainHC,PlainGuestCpp,2,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
