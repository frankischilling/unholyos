%include "Kernel/KernelA.inc"

GLOBAL HostChgDskHC,HostChgDskBodyHC
EXTERN HostChgDskCpp,HostChgDskBodyCpp

SECTION .text
BITS 64

HOLYC_CPP HostChgDskHC,HostChgDskCpp,1,1
HOLYC_CPP HostChgDskBodyHC,HostChgDskBodyCpp,1,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
