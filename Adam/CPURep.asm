%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL MPCPURepEntry,CPURepHC
EXTERN MPCPURep,CPURep

HOLYC_CPP MPCPURepEntry,MPCPURep,1
HOLYC_CPP CPURepHC,CPURep,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
