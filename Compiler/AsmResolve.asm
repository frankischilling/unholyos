%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
EXTERN _CALL,_MALLOC,_FREE
GLOBAL AsmResolveHC,AOTLocalsResolveHC,AOTGlblsResolveHC,AsmUnresolvedAddHC
EXTERN AsmResolveCpp,AOTLocalsResolveCpp,AOTGlblsResolveCpp,AsmUnresolvedAddCpp

HOLYC_COMMAND AsmResolveHC,AsmResolveCpp,4,0,HC_CALL_EXPR|HC_CALL_PRINT_HEAP
HOLYC_COMMAND AOTLocalsResolveHC,AOTLocalsResolveCpp,1,0,HC_CALL_USER
HOLYC_COMMAND AOTGlblsResolveHC,AOTGlblsResolveCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND AsmUnresolvedAddHC,AsmUnresolvedAddCpp,9,0,HC_CALL_USER
