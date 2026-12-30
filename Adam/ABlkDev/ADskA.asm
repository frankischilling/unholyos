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

HOLYC_COMMAND CopyHC,CopyCpp,2,0,HC_CALL_USER
HOLYC_COMMAND MoveHC,MoveCpp,2,0,HC_CALL_USER
HOLYC_COMMAND CopyTree2HC,CopyTree2Cpp,4,0,HC_CALL_USER
HOLYC_COMMAND CopyTreeHC,CopyTreeCpp,3,0,HC_CALL_USER
HOLYC_COMMAND DelTreeDirsHC,DelTreeDirsCpp,1,0,HC_CALL_USER
HOLYC_COMMAND DelTreeFilesHC,DelTreeFilesCpp,1,0,HC_CALL_USER
HOLYC_COMMAND DelTreeHC,DelTreeCpp,2,0,HC_CALL_USER
HOLYC_COMMAND TouchFileHC,TouchFileCpp,3,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND TouchHC,TouchCpp,4,0,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
