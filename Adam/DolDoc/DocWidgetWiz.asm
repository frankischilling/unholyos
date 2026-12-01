BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

SPRITE_DRAW_IMPORT WizDocForm,DocFormHC,5
SPRITE_DRAW_IMPORT WizPopUpColor,PopUpColorHC,3

SECTION .note.GNU-stack noalloc noexec nowrite progbits
