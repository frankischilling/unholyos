%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL EdCharDelHC,ChkDollarBufSizeHC,EdCharInsHC,EdLineDelHC
EXTERN EdCharDel,ChkDollarBufSize,EdCharIns,EdLineDel

SECTION .text
BITS 64

HOLYC_CPP EdCharDelHC,EdCharDel,1
HOLYC_CPP ChkDollarBufSizeHC,ChkDollarBufSize,1
HOLYC_COMMAND EdCharInsHC,EdCharIns,3,0,HC_CALL_PRINT_HEAP
HOLYC_CPP EdLineDelHC,EdLineDel,1
