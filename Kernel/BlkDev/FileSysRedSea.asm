%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL RedSeaInitHC
EXTERN RedSeaInitCpp
GLOBAL RedSeaCdHC
GLOBAL RedSeaFileFindHC,RedSeaFileReadHC,RedSeaFileWriteHC
EXTERN RedSeaFileFindCpp,RedSeaFileReadCpp,RedSeaFileWriteCpp
GLOBAL RedSeaFilesDelHC,RedSeaFilesFindHC,RedSeaMkDirHC
EXTERN RedSeaFilesDelCpp,RedSeaFilesFindCpp,RedSeaMkDirCpp
EXTERN RedSeaCdCpp

SECTION .text
BITS 64
HOLYC_COMMAND RedSeaInitHC,RedSeaInitCpp,1
HOLYC_CPP RedSeaFileFindHC,RedSeaFileFindCpp,5
HOLYC_CPP RedSeaFileReadHC,RedSeaFileReadCpp,5
HOLYC_CPP RedSeaCdHC,RedSeaCdCpp,2,1
HOLYC_COMMAND RedSeaFilesDelHC,RedSeaFilesDelCpp,6
HOLYC_COMMAND RedSeaFileWriteHC,RedSeaFileWriteCpp,7
HOLYC_CPP RedSeaFilesFindHC,RedSeaFilesFindCpp,3
HOLYC_CPP RedSeaMkDirHC,RedSeaMkDirCpp,4,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
