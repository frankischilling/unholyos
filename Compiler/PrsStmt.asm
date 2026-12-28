BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL PrsClassHC
EXTERN PrsClassCpp
HOLYC_COMMAND PrsClassHC,PrsClassCpp,4

GLOBAL PrsFunJoinHC
EXTERN PrsFunJoinCpp
HOLYC_COMMAND PrsFunJoinHC,PrsFunJoinCpp,4

GLOBAL PrsFunHC
EXTERN PrsFunCpp
HOLYC_COMMAND PrsFunHC,PrsFunCpp,4

GLOBAL PrsGlblVarLstHC
EXTERN PrsGlblVarLstCpp
HOLYC_COMMAND PrsGlblVarLstHC,PrsGlblVarLstCpp,5

GLOBAL PrsIfHC
EXTERN PrsIfCpp
HOLYC_COMMAND PrsIfHC,PrsIfCpp,3

GLOBAL PrsWhileHC
EXTERN PrsWhileCpp
HOLYC_COMMAND PrsWhileHC,PrsWhileCpp,2

GLOBAL PrsDoWhileHC
EXTERN PrsDoWhileCpp
HOLYC_COMMAND PrsDoWhileHC,PrsDoWhileCpp,2

GLOBAL PrsForHC
EXTERN PrsForCpp
HOLYC_COMMAND PrsForHC,PrsForCpp,2

GLOBAL PrsSwitchHC
EXTERN PrsSwitchCpp
HOLYC_COMMAND PrsSwitchHC,PrsSwitchCpp,2

GLOBAL PrsNoWarnHC
EXTERN PrsNoWarnCpp
HOLYC_COMMAND PrsNoWarnHC,PrsNoWarnCpp,1

GLOBAL PrsStreamBlkHC
EXTERN PrsStreamBlkCpp
HOLYC_COMMAND PrsStreamBlkHC,PrsStreamBlkCpp,1

GLOBAL PrsTryBlkHC
EXTERN PrsTryBlkCpp
HOLYC_COMMAND PrsTryBlkHC,PrsTryBlkCpp,2

GLOBAL PrsStmtHC
EXTERN PrsStmtCpp
HOLYC_COMMAND PrsStmtHC,PrsStmtCpp,4,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
