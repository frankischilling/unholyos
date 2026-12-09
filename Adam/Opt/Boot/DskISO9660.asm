%include "Kernel/KernelA.inc"

SECTION .text
GLOBAL ISO9660ISOHC
EXTERN ISO9660ISOCpp
HOLYC_CPP ISO9660ISOHC,ISO9660ISOCpp,4

SECTION .note.GNU-stack noalloc noexec nowrite progbits
