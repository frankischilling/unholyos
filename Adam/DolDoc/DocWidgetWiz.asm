BITS 64
%include "Kernel/KernelA.inc"
SECTION .text
EXTERN _FREE,_MALLOC

SPRITE_DRAW_IMPORT WizDocForm,DocFormHC,5
SPRITE_DRAW_IMPORT WizPopUpColor,PopUpColorHC,3
SPRITE_DRAW_IMPORT WizPopUpOk,PopUpOkHC,2

GLOBAL PopUpLinkTypeHC
EXTERN PopUpLinkTypeCpp
HOLYC_COMMAND PopUpLinkTypeHC,PopUpLinkTypeCpp,1,0,HC_CALL_PRINT_HEAP

GLOBAL GetLinkHC
EXTERN GetLinkCpp
HOLYC_COMMAND GetLinkHC,GetLinkCpp,6,1,HC_CALL_PRINT_HEAP

GLOBAL EdInsLinkHC
EXTERN EdInsLinkCpp
HOLYC_COMMAND EdInsLinkHC,EdInsLinkCpp,0,0,HC_CALL_PRINT_HEAP

GLOBAL PopUpColorTypeHC
EXTERN PopUpColorTypeCpp
HOLYC_COMMAND PopUpColorTypeHC,PopUpColorTypeCpp,0,0,HC_CALL_PRINT_HEAP

GLOBAL PopUpPageSettingTypeHC
EXTERN PopUpPageSettingTypeCpp
HOLYC_COMMAND PopUpPageSettingTypeHC,PopUpPageSettingTypeCpp,0,0,HC_CALL_PRINT_HEAP

GLOBAL EdInsColorHC
EXTERN EdInsColorCmd
HOLYC_CPP EdInsColorHC,EdInsColorCmd,0

GLOBAL EdInsPageSettingHC
EXTERN EdInsPageSettingCmd
HOLYC_CPP EdInsPageSettingHC,EdInsPageSettingCmd,0

GLOBAL PopUpWidgetTypeHC
EXTERN PopUpWidgetTypeCpp
HOLYC_COMMAND PopUpWidgetTypeHC,PopUpWidgetTypeCpp,0,0,HC_CALL_PRINT_HEAP

GLOBAL EdInsTextHC
EXTERN EdInsTextCmd
HOLYC_CPP EdInsTextHC,EdInsTextCmd,0

GLOBAL EdInsSongHC
EXTERN EdInsSongCmd
HOLYC_CPP EdInsSongHC,EdInsSongCmd,0

GLOBAL EdInsHtmlHC
EXTERN EdInsHtmlCmd
HOLYC_CPP EdInsHtmlHC,EdInsHtmlCmd,0

GLOBAL EdInsMacroMenuHC
EXTERN EdInsMacroMenuCmd
HOLYC_CPP EdInsMacroMenuHC,EdInsMacroMenuCmd,1

GLOBAL EdInsBttnHC
EXTERN EdInsBttnCmd
HOLYC_CPP EdInsBttnHC,EdInsBttnCmd,0

GLOBAL EdInsCursorMovementHC
EXTERN EdInsCursorMovementCmd
HOLYC_CPP EdInsCursorMovementHC,EdInsCursorMovementCmd,0

GLOBAL EdInsDataHC
EXTERN EdInsDataCmd
HOLYC_CPP EdInsDataHC,EdInsDataCmd,0

GLOBAL EdInsCheckBoxHC
EXTERN EdInsCheckBoxCmd
HOLYC_CPP EdInsCheckBoxHC,EdInsCheckBoxCmd,0

GLOBAL EdInsLstHC
EXTERN EdInsLstCmd
HOLYC_CPP EdInsLstHC,EdInsLstCmd,0

GLOBAL EdInsHexEdHC
EXTERN EdInsHexEdCmd
HOLYC_CPP EdInsHexEdHC,EdInsHexEdCmd,0

GLOBAL EdInsBinHC
EXTERN EdInsBinCmd
HOLYC_CPP EdInsBinHC,EdInsBinCmd,2

GLOBAL EdInsTreeHC
EXTERN EdInsTreeCmd
HOLYC_CPP EdInsTreeHC,EdInsTreeCmd,0

GLOBAL EdInsWidgetWizHC
EXTERN EdInsWidgetWizCpp
HOLYC_COMMAND EdInsWidgetWizHC,EdInsWidgetWizCpp,0,0,HC_CALL_PRINT_HEAP

GLOBAL PopUpSpriteTypeHC
EXTERN PopUpSpriteTypeCpp
HOLYC_COMMAND PopUpSpriteTypeHC,PopUpSpriteTypeCpp,0,0,HC_CALL_PRINT_HEAP

GLOBAL EdSpriteLinkHC
EXTERN EdSpriteLinkCpp
HOLYC_COMMAND EdSpriteLinkHC,EdSpriteLinkCpp,2,0,HC_CALL_PRINT_HEAP

GLOBAL EdSpriteHC
EXTERN EdSpriteFixedCpp

HOLYC_CPP EdSpriteHC,EdSpriteFixedCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
