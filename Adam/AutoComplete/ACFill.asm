%include "Kernel/KernelA.inc"

GLOBAL ACDFillinHC,ACDDefHC,ACFillInHC,ACManHC
EXTERN ACDFillin,ACDDef,ACFillIn,ACMan

SECTION .text
BITS 64
HOLYC_CPP ACDFillinHC,ACDFillin,1
HOLYC_CPP ACDDefHC,ACDDef,2
HOLYC_CPP ACFillInHC,ACFillIn,1
HOLYC_CPP ACManHC,ACMan,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
