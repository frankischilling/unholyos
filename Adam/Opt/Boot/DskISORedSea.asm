%include "Kernel/KernelA.inc"

GLOBAL FillU16PalindromeHC,FillU32PalindromeHC,RedSeaISO9660Stage1HC,RedSeaISOPass1HC
GLOBAL RedSeaISOHC,RedSeaISO9660HC
EXTERN RedSeaISOCpp,RedSeaISO9660Cpp
EXTERN FillU16PalindromeCpp,FillU32PalindromeCpp,RedSeaISO9660Stage1Cpp,RedSeaISOPass1Cpp

SECTION .text
BITS 64
HOLYC_CPP FillU16PalindromeHC,FillU16PalindromeCpp,2
HOLYC_CPP FillU32PalindromeHC,FillU32PalindromeCpp,2
HOLYC_COMMAND RedSeaISO9660Stage1HC,RedSeaISO9660Stage1Cpp,2
HOLYC_COMMAND RedSeaISO9660HC,RedSeaISO9660Cpp,2
HOLYC_CPP RedSeaISOPass1HC,RedSeaISOPass1Cpp,1
HOLYC_CPP RedSeaISOHC,RedSeaISOCpp,3
SPRITE_DRAW_IMPORT DirNameAbsCpp,DirNameAbsHC,1
SPRITE_DRAW_IMPORT IsDirCpp,IsDirHC,1
SPRITE_DRAW_IMPORT BlkDevAddCpp,BlkDevAddHC,4

SECTION .data
GLOBAL BDVD_START,BDVD_OFFSETS

BDVD_START:
	INCBIN	BDVD_FILE
BDVD_OFFSETS EQU $-11*2
%if BDVD_OFFSETS-BDVD_START >= DVD_BOOT_LOADER_SIZE
	%error Expected the live BootDVD template without sector padding
%endif

SECTION .note.GNU-stack noalloc noexec nowrite progbits
