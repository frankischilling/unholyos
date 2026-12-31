BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL OptLabelFwdHC
EXTERN OptLabelFwdCpp
HOLYC_CPP OptLabelFwdHC,OptLabelFwdCpp,1

GLOBAL OptClassFwdHC
EXTERN OptClassFwd
HOLYC_CPP OptClassFwdHC,OptClassFwd,1

GLOBAL OptSetNOP1HC
EXTERN OptSetNOP1Cpp
HOLYC_CPP OptSetNOP1HC,OptSetNOP1Cpp,1

GLOBAL OptSetNOP2HC
EXTERN OptSetNOP2Cpp
HOLYC_CPP OptSetNOP2HC,OptSetNOP2Cpp,2

GLOBAL OptFreeHC
EXTERN OptFreeGuestCpp
HOLYC_COMMAND OptFreeHC,OptFreeGuestCpp,1,0,HC_CALL_USER

GLOBAL OptLagHC
EXTERN OptLagCpp
HOLYC_CPP OptLagHC,OptLagCpp,1

GLOBAL OptLag1HC
EXTERN OptLag1Cpp
HOLYC_CPP OptLag1HC,OptLag1Cpp,1

GLOBAL OptLag2HC
EXTERN OptLag2Cpp
HOLYC_CPP OptLag2HC,OptLag2Cpp,1

GLOBAL OptLead1HC
EXTERN OptLead1Cpp
HOLYC_CPP OptLead1HC,OptLead1Cpp,1

GLOBAL CmpOffset2RegHC
EXTERN CmpOffset2RegCpp
HOLYC_CPP CmpOffset2RegHC,CmpOffset2RegCpp,2

GLOBAL OptFixupBinaryOp1HC
EXTERN OptFixupBinaryOp1Cpp
HOLYC_CPP OptFixupBinaryOp1HC,OptFixupBinaryOp1Cpp,4,1

GLOBAL OptFixupBinaryOp2HC
EXTERN OptFixupBinaryOp2Cpp
HOLYC_CPP OptFixupBinaryOp2HC,OptFixupBinaryOp2Cpp,2,1

GLOBAL OptFixupUnaryOpHC
EXTERN OptFixupUnaryOpCpp
HOLYC_CPP OptFixupUnaryOpHC,OptFixupUnaryOpCpp,3,1

GLOBAL OptBrZeroHC
EXTERN OptBrZeroCpp
HOLYC_COMMAND OptBrZeroHC,OptBrZeroCpp,2,0,HC_CALL_USER

GLOBAL OptBrNotZeroHC
EXTERN OptBrNotZeroCpp
HOLYC_COMMAND OptBrNotZeroHC,OptBrNotZeroCpp,2,0,HC_CALL_USER

GLOBAL OptFixSizeOfHC
EXTERN OptFixSizeOfCpp
HOLYC_CPP OptFixSizeOfHC,OptFixSizeOfCpp,3

GLOBAL CmpRawTypeHC
EXTERN CmpRawTypeCpp
HOLYC_CPP CmpRawTypeHC,CmpRawTypeCpp,1

GLOBAL CmpRawTypePointedHC
EXTERN CmpRawTypePointedCpp
HOLYC_CPP CmpRawTypePointedHC,CmpRawTypePointedCpp,1

GLOBAL CmpMinTypePointedHC
EXTERN CmpMinTypePointedCpp
HOLYC_CPP CmpMinTypePointedHC,CmpMinTypePointedCpp,2

GLOBAL CmpF1PushPopHC
EXTERN CmpF1PushPopCpp
HOLYC_CPP CmpF1PushPopHC,CmpF1PushPopCpp,2

GLOBAL CmpF2PushPopHC
EXTERN CmpF2PushPopCpp
HOLYC_CPP CmpF2PushPopHC,CmpF2PushPopCpp,3

GLOBAL OptMVCompareHC
EXTERN OptMVCompareCpp
HOLYC_CPP OptMVCompareHC,OptMVCompareCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
