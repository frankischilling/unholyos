%include "Kernel/KernelA.inc"

GLOBAL DrawCtrlsHC
EXTERN DrawCtrlsCpp

SECTION .text
BITS 64
HOLYC_COMMAND DrawCtrlsHC,DrawCtrlsCpp,1,0,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
