%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL CursorRemHC, CollapseHC, DocOptHC
EXTERN CursorRemCpp, CollapseCpp, DocOptCpp

SECTION .text
BITS 64
HOLYC_CPP CursorRemHC,CursorRemCpp,1
HOLYC_CPP CollapseHC,CollapseCpp,3
HOLYC_CPP DocOptHC,DocOptCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
