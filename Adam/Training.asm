%include "Kernel/KernelA.inc"
EXTERN _MALLOC,_FREE

GLOBAL KeyMapKeyMStrPrintHC,KeyMapKeyPrintHC,KeyMapCtrlAltFamilyHC
GLOBAL KMComparePrepareHC,KMCompareHC,KeyMapFamily2HC,KeyMapFamilyHC
GLOBAL KeyMapHC,TipOfDayHC
EXTERN KeyMapKeyMStrPrint,KeyMapKeyPrint,KeyMapCtrlAltFamily
EXTERN KMComparePrepare,KMCompare,KeyMapFamily2,KeyMapFamily
EXTERN KeyMapCpp,TipOfDayCpp

SECTION .text
BITS 64

HOLYC_COMMAND KeyMapKeyMStrPrintHC,KeyMapKeyMStrPrint,4,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND KeyMapKeyPrintHC,KeyMapKeyPrint,4,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND KeyMapCtrlAltFamilyHC,KeyMapCtrlAltFamily,2,0,HC_CALL_USER
HOLYC_CPP KMComparePrepareHC,KMComparePrepare,2
HOLYC_CPP KMCompareHC,KMCompare,2
HOLYC_COMMAND KeyMapFamily2HC,KeyMapFamily2,3,0,HC_CALL_USER
HOLYC_COMMAND KeyMapFamilyHC,KeyMapFamily,4,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND KeyMapHC,KeyMapCpp,1,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND TipOfDayHC,TipOfDayCpp,1,0,HC_CALL_PRINT_HEAP

SECTION .note.GNU-stack noalloc noexec nowrite progbits
