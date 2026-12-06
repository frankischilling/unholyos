%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL LexPushHC,LexPopRestoreHC,LexPopNoRestoreHC
EXTERN LexPushCpp,LexPopRestoreCpp,LexPopNoRestoreCpp
GLOBAL MemberMetaDataHC,MemberMetaFindHC,MemberFindHC
EXTERN MemberMetaDataCpp,MemberMetaFindCpp,MemberFindCpp
GLOBAL LexExtStrHC
EXTERN LexExtStrCpp

HOLYC_CPP LexPushHC,LexPushCpp,1
HOLYC_CPP LexPopRestoreHC,LexPopRestoreCpp,1
HOLYC_CPP LexPopNoRestoreHC,LexPopNoRestoreCpp,1
HOLYC_CPP LexExtStrHC,LexExtStrCpp,3
HOLYC_CPP MemberMetaDataHC,MemberMetaDataCpp,2
HOLYC_CPP MemberMetaFindHC,MemberMetaFindCpp,2
HOLYC_CPP MemberFindHC,MemberFindCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
