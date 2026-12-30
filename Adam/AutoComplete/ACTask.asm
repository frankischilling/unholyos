%include "Kernel/KernelA.inc"

%ifdef AC_KERNEL
GLOBAL ACTaskEndCBHC,ACTaskHC,AutoCompleteHC
EXTERN ACTaskEndCBCpp,ACTaskCpp,AutoCompleteGuest

SECTION .text
BITS 64
HC_KERNEL_FRAMES EXTERN
HOLYC_CPP ACTaskEndCBHC,ACTaskEndCBCpp,0
HOLYC_CPP ACTaskHC,ACTaskCpp,1
HOLYC_COMMAND AutoCompleteHC,AutoCompleteGuest,1,0,HC_CALL_USER
%else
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

%endif
SECTION .note.GNU-stack noalloc noexec nowrite progbits
