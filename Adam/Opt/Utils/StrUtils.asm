%include "Kernel/KernelA.inc"

GLOBAL DEPtrCompareHC,DocWordsFileHC,LongLinesFileHC,SUFileHC
EXTERN DEPtrCompareCpp,DocWordsFileCpp,LongLinesFileCpp,SUFileCpp
GLOBAL SortHC, WordsHC, LongLinesHC, SUHC, S2THC
EXTERN SortCpp, WordsCpp, LongLinesCpp, SUCpp, S2TCpp

SECTION .text
BITS 64
HOLYC_CPP DEPtrCompareHC,DEPtrCompareCpp,2
HOLYC_CPP DocWordsFileHC,DocWordsFileCpp,3
HOLYC_CPP LongLinesFileHC,LongLinesFileCpp,2
HOLYC_CPP SUFileHC,SUFileCpp,3
HOLYC_CPP SortHC,SortCpp,4
HOLYC_COMMAND WordsHC,WordsCpp,3
HOLYC_COMMAND LongLinesHC,LongLinesCpp,3
HOLYC_COMMAND SUHC,SUCpp,4
HOLYC_COMMAND S2THC,S2TCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
