BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL PrsClassHC
EXTERN PrsClassCpp
HOLYC_CPP PrsClassHC,PrsClassCpp,4

GLOBAL PrsFunJoinHC
EXTERN PrsFunJoinCpp
HOLYC_CPP PrsFunJoinHC,PrsFunJoinCpp,4

GLOBAL PrsFunHC
EXTERN PrsFunCpp
HOLYC_CPP PrsFunHC,PrsFunCpp,4

GLOBAL PrsGlblVarLstHC
EXTERN PrsGlblVarLstCpp
HOLYC_CPP PrsGlblVarLstHC,PrsGlblVarLstCpp,5

GLOBAL PrsIfHC
EXTERN PrsIfCpp
HOLYC_CPP PrsIfHC,PrsIfCpp,3

GLOBAL PrsWhileHC
EXTERN PrsWhileCpp
HOLYC_CPP PrsWhileHC,PrsWhileCpp,2

GLOBAL PrsDoWhileHC
EXTERN PrsDoWhileCpp
HOLYC_CPP PrsDoWhileHC,PrsDoWhileCpp,2

GLOBAL PrsForHC
EXTERN PrsForCpp
HOLYC_CPP PrsForHC,PrsForCpp,2

GLOBAL PrsSwitchHC
EXTERN PrsSwitchCpp
HOLYC_CPP PrsSwitchHC,PrsSwitchCpp,2

GLOBAL PrsNoWarnHC
EXTERN PrsNoWarnCpp
HOLYC_CPP PrsNoWarnHC,PrsNoWarnCpp,1

GLOBAL PrsStreamBlkHC
EXTERN PrsStreamBlkCpp
HOLYC_CPP PrsStreamBlkHC,PrsStreamBlkCpp,1

GLOBAL PrsTryBlkHC
EXTERN PrsTryBlkCpp
HOLYC_CPP PrsTryBlkHC,PrsTryBlkCpp,2

GLOBAL PrsStmtHC
EXTERN PrsStmtCpp
HOLYC_CPP PrsStmtHC,PrsStmtCpp,4,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
