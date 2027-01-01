%include "Kernel/KernelA.inc"

GLOBAL DocDumpHC,DocPutLineHC,DocDmHC,DocDHC
GLOBAL DocPrintPartialHC,DocPrintAtomicHC
EXTERN DocDumpGuestCpp,DocPutLine,DocDmCpp,DocDCpp
EXTERN DocPrintPartialCpp,DocPrintAtomicCpp,_MALLOC,_FREE

SECTION .text
BITS 64
HOLYC_PRINT DocPrintPartialHC,DocPrintPartialCpp,2,HC_PRINT_FRAME,HC_CALL_USER
HOLYC_PRINT DocPrintAtomicHC,DocPrintAtomicCpp,2,HC_PRINT_FRAME,HC_CALL_PRINT_HEAP
HOLYC_COMMAND DocDumpHC,DocDumpGuestCpp,2,0,HC_CALL_PRINT
HOLYC_COMMAND DocPutLineHC,DocPutLine,2,0,HC_CALL_PRINT
HOLYC_COMMAND DocDmHC,DocDmCpp,2,0,HC_CALL_PRINT
HOLYC_COMMAND DocDHC,DocDCpp,2,0,HC_CALL_PRINT
SPRITE_DRAW_IMPORT DocDumpBusy,BusyHC,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
