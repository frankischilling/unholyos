%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL SortHC, WordsHC, LongLinesHC, SUHC, S2THC
EXTERN SortCpp, WordsCpp, LongLinesCpp, SUCpp, S2TCpp

SECTION .text
BITS 64
HOLYC_CPP SortHC,SortCpp,4
HOLYC_CPP WordsHC,WordsCpp,3
HOLYC_CPP LongLinesHC,LongLinesCpp,3
HOLYC_CPP SUHC,SUCpp,4
HOLYC_CPP S2THC,S2TCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
