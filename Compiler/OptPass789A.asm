BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL OptPass789AHC
EXTERN OptPass789ACpp
HOLYC_CPP OptPass789AHC,OptPass789ACpp,4
