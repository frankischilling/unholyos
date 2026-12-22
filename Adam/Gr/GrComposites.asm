%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL GrFillPoly3HC,GrRectBHC,GrRect3HC,GrBorderHC,GrArrow3HC,GrTextBox3HC
GLOBAL GrTextDiamond3HC,Gr3MeshHC,DrawStdMsHC,DrawWaitMsHC,GRScrnCaptureReadHC
GLOBAL GRScrnCaptureWriteHC
EXTERN GrFillPoly3Cpp,GrRectBCpp,GrRect3Cpp,GrBorderCpp,GrArrow3Cpp,GrTextBox3Cpp
EXTERN GrTextDiamond3Cpp,Gr3MeshCpp,DrawStdMsCpp,DrawWaitMsCpp
EXTERN GRScrnCaptureReadCpp,GRScrnCaptureWriteCpp

BITS 64
SECTION .text
HOLYC_CPP GrFillPoly3HC,GrFillPoly3Cpp,3
HOLYC_CPP GrRectBHC,GrRectBCpp,5
HOLYC_CPP GrRect3HC,GrRect3Cpp,6
HOLYC_CPP GrBorderHC,GrBorderCpp,7
HOLYC_CPP GrArrow3HC,GrArrow3Cpp,10,1
HOLYC_CPP GrTextBox3HC,GrTextBox3Cpp,6,1
HOLYC_CPP GrTextDiamond3HC,GrTextDiamond3Cpp,6,1
HOLYC_CPP Gr3MeshHC,Gr3MeshCpp,5
HOLYC_CPP DrawStdMsHC,DrawStdMsCpp,3
HOLYC_CPP DrawWaitMsHC,DrawWaitMsCpp,3
HOLYC_CPP GRScrnCaptureReadHC,GRScrnCaptureReadCpp,4,1
HOLYC_CPP GRScrnCaptureWriteHC,GRScrnCaptureWriteCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
