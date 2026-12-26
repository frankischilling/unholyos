%include "Kernel/KernelA.inc"

%ifdef AC_KERNEL
GLOBAL ACDWordsLoadHC,ACProgressTaskHC,ACInitHC,AutoCompleteSizeHC
EXTERN ACDWordsLoadCpp,ACProgressTaskCpp,ACInitCpp,AutoCompleteSizeCpp
GLOBAL ACScanFilesHC
EXTERN ACScanFilesCpp

SECTION .text
BITS 64
HC_KERNEL_FRAMES EXTERN
HOLYC_CPP ACDWordsLoadHC,ACDWordsLoadCpp,0
HOLYC_CPP ACScanFilesHC,ACScanFilesCpp,1
HOLYC_CPP ACProgressTaskHC,ACProgressTaskCpp,1
HOLYC_CPP ACInitHC,ACInitCpp,1
HOLYC_CPP AutoCompleteSizeHC,AutoCompleteSizeCpp,0
%else
GLOBAL ACHashAddHC,ACSingleFileAddHC,ACMainFileLstTraverseHC
EXTERN ACHashAddCpp,ACSingleFileAddCpp,ACMainFileLstTraverseCpp

SECTION .text
BITS 64
HOLYC_CPP ACHashAddHC,ACHashAddCpp,1
HOLYC_CPP ACSingleFileAddHC,ACSingleFileAddCpp,1
HOLYC_CPP ACMainFileLstTraverseHC,ACMainFileLstTraverseCpp,1

%endif
SECTION .note.GNU-stack noalloc noexec nowrite progbits
