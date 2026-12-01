%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL PopUpGetStr2HC,PopUpGetStrHC
EXTERN PopUpGetStr2Cpp,PopUpGetStrCpp
GLOBAL PopUpPickFileHC,PopUpPickDirHC
EXTERN PopUpPickFileCpp,PopUpPickDirCpp

HOLYC_CPP PopUpPickFileHC,PopUpPickFileCpp,1
HOLYC_CPP PopUpPickDirHC,PopUpPickDirCpp,1
HOLYC_CPP PopUpGetStr2HC,PopUpGetStr2Cpp,2
HOLYC_CPP PopUpGetStrHC,PopUpGetStrCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
