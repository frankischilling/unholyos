%include "Kernel/KernelA.inc"

GLOBAL EdCurU8HC,EdCursorLeftHC,EdCursorRightHC,EdLineUpHC,EdLineDownHC
EXTERN EdCurU8Cpp,EdCursorLeftCpp,EdCursorRightCpp,EdLineUpCpp,EdLineDownCpp
GLOBAL EdCharDelHC,ChkDollarBufSizeHC,EdCharInsHC,EdLineDelHC
EXTERN EdCharDel,ChkDollarBufSize,EdCharIns,EdLineDel
EXTERN _MALLOC,_FREE

SECTION .text
BITS 64

HOLYC_CPP EdCurU8HC,EdCurU8Cpp,1
HOLYC_CPP EdCursorLeftHC,EdCursorLeftCpp,2
HOLYC_CPP EdCursorRightHC,EdCursorRightCpp,2
HOLYC_CPP EdLineUpHC,EdLineUpCpp,2
HOLYC_CPP EdLineDownHC,EdLineDownCpp,2
HOLYC_COMMAND EdCharDelHC,EdCharDel,1,0,HC_CALL_USER
HOLYC_COMMAND ChkDollarBufSizeHC,ChkDollarBufSize,1,1,HC_CALL_PRINT_HEAP
HOLYC_COMMAND EdCharInsHC,EdCharIns,3,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND EdLineDelHC,EdLineDel,1,0,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
