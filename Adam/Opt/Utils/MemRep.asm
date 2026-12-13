%include "Kernel/KernelA.inc"

BITS 64
SECTION .text

GLOBAL TSSSizeGuestHC
EXTERN TSSSizeCpp
HOLYC_CPP TSSSizeGuestHC,TSSSizeCpp,1

GLOBAL PenBrushesSizeGuestHC
EXTERN PenBrushesSizeCpp
HOLYC_CPP PenBrushesSizeGuestHC,PenBrushesSizeCpp,0

GLOBAL ScrnZoomTablesSizeGuestHC
EXTERN ScrnZoomTablesSizeCpp
HOLYC_CPP ScrnZoomTablesSizeGuestHC,ScrnZoomTablesSizeCpp,0

GLOBAL TaskStkSizeGuestHC
EXTERN TaskStkSizeCpp
HOLYC_CPP TaskStkSizeGuestHC,TaskStkSizeCpp,1

GLOBAL TaskQueSizeGuestHC
EXTERN TaskQueSizeCpp
HOLYC_CPP TaskQueSizeGuestHC,TaskQueSizeCpp,1

GLOBAL BlkDevsSizeGuestHC
EXTERN BlkDevsSizeCpp
HOLYC_CPP BlkDevsSizeGuestHC,BlkDevsSizeCpp,0

GLOBAL DrvsSizeGuestHC
EXTERN DrvsSizeCpp
HOLYC_CPP DrvsSizeGuestHC,DrvsSizeCpp,0

GLOBAL MemRepTaskGuestHC
EXTERN MemRepTaskCpp
HOLYC_CPP MemRepTaskGuestHC,MemRepTaskCpp,2

GLOBAL MemRepGuestHC
EXTERN MemRepCpp
HOLYC_CPP MemRepGuestHC,MemRepCpp,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
