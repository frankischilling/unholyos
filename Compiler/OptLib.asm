BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL OptLabelFwdHC
EXTERN OptLabelFwdCpp
HOLYC_CPP OptLabelFwdHC,OptLabelFwdCpp,1

GLOBAL OptClassFwdHC
EXTERN OptClassFwd
HOLYC_CPP OptClassFwdHC,OptClassFwd,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
