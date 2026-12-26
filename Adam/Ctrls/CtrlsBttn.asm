%include "Kernel/KernelA.inc"

GLOBAL DrawCtrlBttnHC,LeftClickCtrlBttnHC,CtrlBttnNewHC,CtrlBttnDelHC
EXTERN DrawCtrlBttnCpp,LeftClickCtrlBttnCpp,CtrlBttnNewCpp,CtrlBttnDelCpp

SECTION .text
BITS 64

HOLYC_CPP DrawCtrlBttnHC,DrawCtrlBttnCpp,2
HOLYC_CPP LeftClickCtrlBttnHC,LeftClickCtrlBttnCpp,4
HOLYC_CPP CtrlBttnNewHC,CtrlBttnNewCpp,8
HOLYC_CPP CtrlBttnDelHC,CtrlBttnDelCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
