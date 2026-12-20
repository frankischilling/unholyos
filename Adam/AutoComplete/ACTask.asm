%include "Kernel/KernelA.inc"

GLOBAL ACDDictWordsAddHC,ACDocRstHC,ACSkipCrapHC,ACPriorWordInStrHC,ACFillInAddHC,ACPutChoicesHC
GLOBAL ACTaskNormalHC,ACTaskCtrlHC,ACTaskAltHC
EXTERN ACDDictWordsAddCpp,ACDocRstCpp,ACSkipCrapCpp,ACPriorWordInStrCpp,ACFillInAddCpp,ACPutChoicesCpp
EXTERN ACTaskNormalCpp,ACTaskCtrlCpp,ACTaskAltCpp

SECTION .text
BITS 64
HOLYC_CPP ACDDictWordsAddHC,ACDDictWordsAddCpp,1
HOLYC_CPP ACDocRstHC,ACDocRstCpp,2
HOLYC_CPP ACSkipCrapHC,ACSkipCrapCpp,2
HOLYC_CPP ACPriorWordInStrHC,ACPriorWordInStrCpp,4
HOLYC_CPP ACFillInAddHC,ACFillInAddCpp,1
HOLYC_CPP ACPutChoicesHC,ACPutChoicesCpp,4
HOLYC_CPP ACTaskNormalHC,ACTaskNormalCpp,4
HOLYC_CPP ACTaskCtrlHC,ACTaskCtrlCpp,4
HOLYC_CPP ACTaskAltHC,ACTaskAltCpp,4

SECTION .note.GNU-stack noalloc noexec nowrite progbits
