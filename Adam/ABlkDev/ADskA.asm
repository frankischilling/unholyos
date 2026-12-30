%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL FileUtilityGuard:function (FileUtilityGuard.end-FileUtilityGuard)
EXTERN FileUtilitySearchCpp,FileGuard,_MALLOC,_FREE
GLOBAL CopyHC,MoveHC,CopyTree2HC,CopyTreeHC,DelTreeDirsHC
GLOBAL DelTreeFilesHC,DelTreeHC,TouchFileHC,TouchHC
EXTERN CopyCpp,MoveCpp,CopyTree2Cpp,CopyTreeCpp,DelTreeDirsCpp
EXTERN DelTreeFilesCpp,DelTreeCpp,TouchFileCpp,TouchCpp

SECTION .text
BITS 64
FileUtilityGuard:
	LEA	RCX,[REL FileUtilitySearchCpp]
	JMP	FileGuard
.end:

HOLYC_CPP CopyHC,CopyCpp,2
HOLYC_CPP MoveHC,MoveCpp,2
HOLYC_CPP CopyTree2HC,CopyTree2Cpp,4
HOLYC_CPP CopyTreeHC,CopyTreeCpp,3
HOLYC_CPP DelTreeDirsHC,DelTreeDirsCpp,1
HOLYC_CPP DelTreeFilesHC,DelTreeFilesCpp,1
HOLYC_COMMAND DelTreeHC,DelTreeCpp,2
HOLYC_COMMAND TouchFileHC,TouchFileCpp,3,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND TouchHC,TouchCpp,4,0,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
