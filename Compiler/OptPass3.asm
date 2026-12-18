BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL OptPass3HC
EXTERN OptPass3Cpp
HOLYC_CPP OptPass3HC,OptPass3Cpp,2
