%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL PrsDocFlagSingleHC,PrsDocFlagsHC,DocEntryToggleHC,DocFlagsToggleHC
EXTERN PrsDocFlagSingleCpp,PrsDocFlagsCpp,DocEntryToggleCpp,DocFlagsToggleCpp
GLOBAL PrsDollarCmdBodyHC
EXTERN PrsDollarCmdBodyCpp

HOLYC_COMMAND PrsDocFlagSingleHC,PrsDocFlagSingleCpp,4
HOLYC_COMMAND PrsDocFlagsHC,PrsDocFlagsCpp,3
HOLYC_CPP PrsDollarCmdBodyHC,PrsDollarCmdBodyCpp,2,1
HOLYC_CPP DocEntryToggleHC,DocEntryToggleCpp,1
HOLYC_CPP DocFlagsToggleHC,DocFlagsToggleCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
