%include "Kernel/KernelA.inc"

GLOBAL DocDumpHC,DocPutLineHC,DocDmHC,DocDHC
EXTERN DocDump,DocPutLineCpp,DocDmCpp,DocDCpp

SECTION .text
BITS 64
HOLYC_CPP DocDumpHC,DocDump,2
HOLYC_CPP DocPutLineHC,DocPutLineCpp,2
HOLYC_CPP DocDmHC,DocDmCpp,2
HOLYC_CPP DocDHC,DocDCpp,2
SPRITE_DRAW_IMPORT DocDumpBusy,BusyHC,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
