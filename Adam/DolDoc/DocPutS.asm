%include "Kernel/KernelA.inc"

GLOBAL DocDumpHC,DocPutLineHC,DocDmHC,DocDHC
GLOBAL DocPrintPartialHC,DocPrintAtomicHC
EXTERN DocDump,DocPutLineCpp,DocDmCpp,DocDCpp
EXTERN DocPrintPartialCpp,DocPrintAtomicCpp

SECTION .text
BITS 64
HOLYC_PRINT DocPrintPartialHC,DocPrintPartialCpp,2,HC_PRINT_FRAME,HC_CALL_USER
HOLYC_PRINT DocPrintAtomicHC,DocPrintAtomicCpp,2,HC_PRINT_FRAME,HC_CALL_PRINT
HOLYC_CPP DocDumpHC,DocDump,2
HOLYC_CPP DocPutLineHC,DocPutLineCpp,2
HOLYC_CPP DocDmHC,DocDmCpp,2
HOLYC_CPP DocDHC,DocDCpp,2
SPRITE_DRAW_IMPORT DocDumpBusy,BusyHC,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
