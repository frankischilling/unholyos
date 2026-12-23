%include "Kernel/KernelA.inc"

SECTION .text
GLOBAL DVDTableLenHC,DVDFillPathTableHC
EXTERN DVDTableLenCpp,DVDFillPathTableCpp
HOLYC_CPP DVDTableLenHC,DVDTableLenCpp,4
HOLYC_CPP DVDFillPathTableHC,DVDFillPathTableCpp,8

GLOBAL ISO9660ISOHC
EXTERN ISO9660ISOCpp
HOLYC_CPP ISO9660ISOHC,ISO9660ISOCpp,4

SECTION .note.GNU-stack noalloc noexec nowrite progbits
