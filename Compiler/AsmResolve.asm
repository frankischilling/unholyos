%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
EXTERN _CALL
GLOBAL AsmResolveHC,AOTLocalsResolveHC,AOTGlblsResolveHC,AsmUnresolvedAddHC
EXTERN AsmResolveCpp,AOTLocalsResolveCpp,AOTGlblsResolveCpp,AsmUnresolvedAddCpp

HOLYC_COMMAND AsmResolveHC,AsmResolveCpp,4,0,1
HOLYC_COMMAND AOTLocalsResolveHC,AOTLocalsResolveCpp,1
HOLYC_COMMAND AOTGlblsResolveHC,AOTGlblsResolveCpp,2
HOLYC_CPP AsmUnresolvedAddHC,AsmUnresolvedAddCpp,9
