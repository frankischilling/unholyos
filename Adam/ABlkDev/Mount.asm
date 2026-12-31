%include "Kernel/KernelA.inc"

GLOBAL Mount2HC,MountHC,UnmountHC,MountFileHC
EXTERN Mount2Cpp,MountCpp,UnmountCpp,MountFileCpp

EXTERN _MALLOC,_FREE

SECTION .text
BITS 64
HOLYC_COMMAND Mount2HC,Mount2Cpp,3,1,HC_CALL_PRINT_HEAP
HOLYC_COMMAND MountHC,MountCpp,1,1,HC_CALL_PRINT_HEAP
HOLYC_COMMAND UnmountHC,UnmountCpp,1,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND MountFileHC,MountFileCpp,1,1,HC_CALL_PRINT_HEAP

SECTION .note.GNU-stack noalloc noexec nowrite progbits
