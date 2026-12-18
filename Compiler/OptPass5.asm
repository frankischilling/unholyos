BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL OptPass5HC
EXTERN OptPass5Cpp
HOLYC_CPP OptPass5HC,OptPass5Cpp,1
