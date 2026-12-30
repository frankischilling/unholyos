BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL OptPass3HC
EXTERN OptPass3Cpp
HOLYC_COMMAND OptPass3HC,OptPass3Cpp,2,0,HC_CALL_USER
