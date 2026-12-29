%include "Kernel/KernelA.inc"

GLOBAL CursorRemFileHC,CollapseFileHC,DocOptEntryHC,DocOptDocHC,DocOptFileHC,DocOptLstHC
EXTERN CursorRemFileCpp,CollapseFileCpp,DocOptEntryCpp,DocOptDocCpp,DocOptFileCpp,DocOptLstCpp
GLOBAL CursorRemHC, CollapseHC, DocOptHC
EXTERN CursorRemCpp, CollapseCpp, DocOptCpp

SECTION .text
BITS 64
HOLYC_CPP CursorRemFileHC,CursorRemFileCpp,1
HOLYC_CPP CollapseFileHC,CollapseFileCpp,2
HOLYC_CPP DocOptEntryHC,DocOptEntryCpp,3
HOLYC_CPP DocOptDocHC,DocOptDocCpp,2
HOLYC_CPP DocOptFileHC,DocOptFileCpp,2
HOLYC_CPP DocOptLstHC,DocOptLstCpp,2
HOLYC_COMMAND CursorRemHC,CursorRemCpp,1
HOLYC_COMMAND CollapseHC,CollapseCpp,3
HOLYC_COMMAND DocOptHC,DocOptCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
