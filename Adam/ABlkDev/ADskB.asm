%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL DirTreeSerializeSizeHC,DirTreeSerializeFillHC,DirTreeSerializeHC
GLOBAL DirTreeUnserialize2HC,DirTreeUnserializeHC,FOFlattenHC
GLOBAL Size1HC,SizeHC,FileCntHC,FFHC,ZipHC,UnzipHC
EXTERN DirTreeSerializeSizeCpp,DirTreeSerializeFillCpp,DirTreeSerializeCpp
EXTERN DirTreeUnserialize2Cpp,DirTreeUnserializeCpp,FOFlattenCpp
EXTERN Size1Cpp,SizeCpp,FileCntCpp,FFCpp,ZipCpp,UnzipCpp
GLOBAL FileUtilityFindHC
EXTERN FilesFindGuestCpp

SECTION .text
BITS 64
HOLYC_CPP DirTreeSerializeSizeHC,DirTreeSerializeSizeCpp,1
HOLYC_CPP DirTreeSerializeFillHC,DirTreeSerializeFillCpp,2
HOLYC_CPP DirTreeSerializeHC,DirTreeSerializeCpp,2
HOLYC_CPP DirTreeUnserialize2HC,DirTreeUnserialize2Cpp,2
HOLYC_CPP DirTreeUnserializeHC,DirTreeUnserializeCpp,1
HOLYC_CPP FOFlattenHC,FOFlattenCpp,3
HOLYC_CPP FileUtilityFindHC,FilesFindGuestCpp,3
HOLYC_CPP Size1HC,Size1Cpp,3
HOLYC_COMMAND SizeHC,SizeCpp,3
HOLYC_CPP FileCntHC,FileCntCpp,1
HOLYC_COMMAND FFHC,FFCpp,2
HOLYC_COMMAND ZipHC,ZipCpp,2
HOLYC_COMMAND UnzipHC,UnzipCpp,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
