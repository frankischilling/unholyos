%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL CopyHC,MoveHC,CopyTree2HC,CopyTreeHC,DelTreeDirsHC
GLOBAL DelTreeFilesHC,DelTreeHC,TouchFileHC,TouchHC
EXTERN CopyCpp,MoveCpp,CopyTree2Cpp,CopyTreeCpp,DelTreeDirsCpp
EXTERN DelTreeFilesCpp,DelTreeCpp,TouchFileCpp,TouchCpp

SECTION .text
BITS 64
HOLYC_CPP CopyHC,CopyCpp,2
HOLYC_CPP MoveHC,MoveCpp,2
HOLYC_CPP CopyTree2HC,CopyTree2Cpp,4
HOLYC_CPP CopyTreeHC,CopyTreeCpp,3
HOLYC_CPP DelTreeDirsHC,DelTreeDirsCpp,1
HOLYC_CPP DelTreeFilesHC,DelTreeFilesCpp,1
HOLYC_CPP DelTreeHC,DelTreeCpp,2
HOLYC_CPP TouchFileHC,TouchFileCpp,3
HOLYC_CPP TouchHC,TouchCpp,4

SECTION .note.GNU-stack noalloc noexec nowrite progbits
