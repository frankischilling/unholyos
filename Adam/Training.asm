%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL KeyMapKeyMStrPrintHC,KeyMapKeyPrintHC,KeyMapCtrlAltFamilyHC
GLOBAL KMComparePrepareHC,KMCompareHC,KeyMapFamily2HC,KeyMapFamilyHC
GLOBAL KeyMapHC,TipOfDayHC
EXTERN KeyMapKeyMStrPrint,KeyMapKeyPrint,KeyMapCtrlAltFamily
EXTERN KMComparePrepare,KMCompare,KeyMapFamily2,KeyMapFamily
EXTERN KeyMapCpp,TipOfDayCpp

SECTION .text
BITS 64

HOLYC_CPP KeyMapKeyMStrPrintHC,KeyMapKeyMStrPrint,4
HOLYC_CPP KeyMapKeyPrintHC,KeyMapKeyPrint,4
HOLYC_CPP KeyMapCtrlAltFamilyHC,KeyMapCtrlAltFamily,2
HOLYC_CPP KMComparePrepareHC,KMComparePrepare,2
HOLYC_CPP KMCompareHC,KMCompare,2
HOLYC_CPP KeyMapFamily2HC,KeyMapFamily2,3
HOLYC_CPP KeyMapFamilyHC,KeyMapFamily,4
HOLYC_CPP KeyMapHC,KeyMapCpp,1
HOLYC_CPP TipOfDayHC,TipOfDayCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
