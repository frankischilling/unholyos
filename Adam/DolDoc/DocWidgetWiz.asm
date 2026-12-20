BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

SPRITE_DRAW_IMPORT WizDocForm,DocFormHC,5
SPRITE_DRAW_IMPORT WizPopUpColor,PopUpColorHC,3
SPRITE_DRAW_IMPORT WizPopUpOk,PopUpOkHC,2

GLOBAL PopUpLinkTypeHC
EXTERN PopUpLinkTypeCpp
HOLYC_CPP PopUpLinkTypeHC,PopUpLinkTypeCpp,1

GLOBAL GetLinkHC
EXTERN GetLinkCpp
HOLYC_CPP GetLinkHC,GetLinkCpp,6,1

GLOBAL EdInsLinkHC
EXTERN EdInsLinkCmd
HOLYC_CPP EdInsLinkHC,EdInsLinkCmd,0

GLOBAL PopUpColorTypeHC
EXTERN PopUpColorTypeCpp
HOLYC_CPP PopUpColorTypeHC,PopUpColorTypeCpp,0

GLOBAL PopUpPageSettingTypeHC
EXTERN PopUpPageSettingTypeCpp
HOLYC_CPP PopUpPageSettingTypeHC,PopUpPageSettingTypeCpp,0

GLOBAL EdInsColorHC
EXTERN EdInsColorCmd
HOLYC_CPP EdInsColorHC,EdInsColorCmd,0

GLOBAL EdInsPageSettingHC
EXTERN EdInsPageSettingCmd
HOLYC_CPP EdInsPageSettingHC,EdInsPageSettingCmd,0

GLOBAL PopUpWidgetTypeHC
EXTERN PopUpWidgetTypeCpp
HOLYC_CPP PopUpWidgetTypeHC,PopUpWidgetTypeCpp,0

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
EXTERN EdInsWidgetWizCmd
HOLYC_CPP EdInsWidgetWizHC,EdInsWidgetWizCmd,0

GLOBAL PopUpSpriteTypeHC
EXTERN PopUpSpriteTypeCpp
HOLYC_CPP PopUpSpriteTypeHC,PopUpSpriteTypeCpp,0

GLOBAL EdSpriteLinkHC
EXTERN EdSpriteLinkCpp
HOLYC_CPP EdSpriteLinkHC,EdSpriteLinkCpp,2

GLOBAL EdSpriteHC
EXTERN EdSpriteFixedCpp

HOLYC_CPP EdSpriteHC,EdSpriteFixedCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
