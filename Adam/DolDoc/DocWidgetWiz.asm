BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

SPRITE_DRAW_IMPORT WizDocForm,DocFormHC,5
SPRITE_DRAW_IMPORT WizPopUpColor,PopUpColorHC,3
SPRITE_DRAW_IMPORT WizPopUpOk,PopUpOkHC,2

GLOBAL EdSpriteHC
EXTERN EdSpriteFixedCpp

HOLYC_CPP EdSpriteHC,EdSpriteFixedCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
