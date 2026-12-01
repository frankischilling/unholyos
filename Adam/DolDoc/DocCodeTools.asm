%include "Kernel/KernelA.inc"

BITS 64
SECTION .text
GLOBAL EdRenumAsmHC,EdCodeTools2HC,EdPopUpChSCHC,EdCodeToolsHC
GLOBAL CtrlSliderGetHC,TemplateCtrlSliderHC
EXTERN EdRenumAsmCpp,EdCodeTools2Cpp,EdPopUpChSCCpp,EdCodeToolsCpp
EXTERN CtrlSliderGetCpp,TemplateCtrlSliderCpp

HOLYC_CPP EdRenumAsmHC,EdRenumAsmCpp,1
HOLYC_CPP EdCodeTools2HC,EdCodeTools2Cpp,3
HOLYC_CPP EdPopUpChSCHC,EdPopUpChSCCpp,2
HOLYC_CPP EdCodeToolsHC,EdCodeToolsCpp,1
HOLYC_CPP CtrlSliderGetHC,CtrlSliderGetCpp,0
HOLYC_CPP TemplateCtrlSliderHC,TemplateCtrlSliderCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
