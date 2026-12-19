%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL Mount2HC,MountHC,UnmountHC,MountFileHC
EXTERN Mount2Cpp,MountCpp,UnmountCpp,MountFileCpp

SECTION .text
BITS 64
HOLYC_CPP Mount2HC,Mount2Cpp,3,1
HOLYC_CPP MountHC,MountCpp,1,1
HOLYC_CPP UnmountHC,UnmountCpp,1
HOLYC_CPP MountFileHC,MountFileCpp,1,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
