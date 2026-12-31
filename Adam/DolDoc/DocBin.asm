%include "Kernel/KernelA.inc"

GLOBAL DocBinFindNumHC,DocBinFindTagHC,DocBinDelHC,DocBinPtrRstHC
EXTERN DocBinFindNum,DocBinFindTag,DocBinDel,DocBinPtrRstCpp

SECTION .text
BITS 64
HOLYC_CPP DocBinFindNumHC,DocBinFindNum,2
HOLYC_CPP DocBinFindTagHC,DocBinFindTag,2
HOLYC_COMMAND DocBinDelHC,DocBinDel,2,0,HC_CALL_USER
HOLYC_CPP DocBinPtrRstHC,DocBinPtrRstCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
