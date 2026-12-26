%include "Kernel/KernelA.inc"

GLOBAL InGetStrHC,InPrintHC,InGetKeyHC,InGetCharHC,InUntilKeyHC,InUntilCharHC,InViewHC
GLOBAL InSetMsPlotHC,InSetMsHC
EXTERN InGetStrCpp,InPrintCpp,InGetKeyCpp,InGetCharCpp,InUntilKeyCpp,InUntilCharCpp,InViewCpp
EXTERN InSetMsPlotCpp,InSetMsCpp

SECTION .text
BITS 64

HOLYC_CPP InGetStrHC,InGetStrCpp,1
HOLYC_PRINT InPrintHC,InPrintCpp,2
HOLYC_CPP InGetKeyHC,InGetKeyCpp,2
HOLYC_PRINT InGetCharHC,InGetCharCpp,0
HOLYC_CPP InUntilKeyHC,InUntilKeyCpp,2
HOLYC_PRINT InUntilCharHC,InUntilCharCpp,0
HOLYC_CPP InViewHC,InViewCpp,0,1
HOLYC_CPP InSetMsPlotHC,InSetMsPlotCpp,4,1
HOLYC_CPP InSetMsHC,InSetMsCpp,6

SECTION .note.GNU-stack noalloc noexec nowrite progbits
