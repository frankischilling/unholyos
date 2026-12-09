%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL CmpCtrlNewHC,CmpCtrlDelHC,CmpCtrlSizeHC,LexHC,LexGetCharHC,LexFirstRemHC,LexAttachDocHC
GLOBAL PrsKeyWordHC,LexSkipEolHC
EXTERN CmpCtrlNewCpp,CmpCtrlDelCpp,CmpCtrlSizeCpp,LexCpp,_Z10LexGetCharR8CCmpCtrl,LexFirstRemCpp,LexAttachDocCpp
EXTERN PrsKeyWordCpp,LexSkipEolCpp

HOLYC_CPP CmpCtrlNewHC,CmpCtrlNewCpp,3
HOLYC_CPP CmpCtrlDelHC,CmpCtrlDelCpp,1
HOLYC_CPP CmpCtrlSizeHC,CmpCtrlSizeCpp,1
HOLYC_CPP LexGetCharHC,_Z10LexGetCharR8CCmpCtrl,1
HOLYC_CPP LexSkipEolHC,LexSkipEolCpp,1
HOLYC_CPP LexFirstRemHC,LexFirstRemCpp,3
HOLYC_CPP LexAttachDocHC,LexAttachDocCpp,6
HOLYC_CPP LexHC,LexCpp,1
HOLYC_CPP PrsKeyWordHC,PrsKeyWordCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
