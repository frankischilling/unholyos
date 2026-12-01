%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL PopUpGetStr2HC,PopUpGetStrHC
EXTERN PopUpGetStr2Cpp,PopUpGetStrCpp
GLOBAL PopUpPickFileHC,PopUpPickDirHC
EXTERN PopUpPickFileCpp,PopUpPickDirCpp
GLOBAL FileNameFormHC,PopUpFileNameHC
EXTERN FileNameFormCpp,PopUpFileNameCpp
GLOBAL PopUpCdHC
EXTERN PopUpCdCpp
GLOBAL PopUpPickLstHC,PopUpPickDefineSubHC
EXTERN PopUpPickLstCpp,PopUpPickDefineSubCpp

HOLYC_CPP PopUpPickFileHC,PopUpPickFileCpp,1
HOLYC_CPP PopUpPickDirHC,PopUpPickDirCpp,1
HOLYC_CPP FileNameFormHC,FileNameFormCpp,3
HOLYC_CPP PopUpFileNameHC,PopUpFileNameCpp,2
HOLYC_CPP PopUpCdHC,PopUpCdCpp,0
HOLYC_CPP PopUpPickLstHC,PopUpPickLstCpp,1
HOLYC_CPP PopUpPickDefineSubHC,PopUpPickDefineSubCpp,1
HOLYC_CPP PopUpGetStr2HC,PopUpGetStr2Cpp,2
HOLYC_CPP PopUpGetStrHC,PopUpGetStrCpp,1
SPRITE_DRAW_IMPORT PopUpDefine,DefineHC,1
SPRITE_DRAW_IMPORT PopUpChangeDir,CdHC,2
SPRITE_DRAW_IMPORT PopUpDocForm,DocFormHC,5

SECTION .note.GNU-stack noalloc noexec nowrite progbits
