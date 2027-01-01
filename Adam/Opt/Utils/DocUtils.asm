%include "Kernel/KernelA.inc"

GLOBAL CursorRemFileHC,CollapseFileHC,DocOptEntryHC,DocOptDocHC,DocOptFileHC,DocOptLstHC
EXTERN CursorRemFileCpp,CollapseFileCpp,DocOptEntryCpp,DocOptDocCpp,DocOptFileCpp,DocOptLstCpp
GLOBAL CursorRemHC, CollapseHC, DocOptHC
EXTERN CursorRemCpp, CollapseCpp, DocOptCpp, _FREE, _MALLOC

SECTION .text
BITS 64
HOLYC_CPP CursorRemFileHC,CursorRemFileCpp,1
HOLYC_CPP CollapseFileHC,CollapseFileCpp,2
HOLYC_COMMAND DocOptEntryHC,DocOptEntryCpp,3,0,HC_CALL_USER
HOLYC_COMMAND DocOptDocHC,DocOptDocCpp,2,0,HC_CALL_USER
HOLYC_COMMAND DocOptFileHC,DocOptFileCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND DocOptLstHC,DocOptLstCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND CursorRemHC,CursorRemCpp,1
HOLYC_COMMAND CollapseHC,CollapseCpp,3
HOLYC_COMMAND DocOptHC,DocOptCpp,2,0,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
