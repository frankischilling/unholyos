BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL SpriteSideBarTaskHC,SpriteSideBarTask2HC
EXTERN SpriteSideBarTaskCpp,SpriteSideBarTask2Cpp

HOLYC_CPP SpriteSideBarTaskHC,SpriteSideBarTaskCpp,3
HOLYC_CPP SpriteSideBarTask2HC,SpriteSideBarTask2Cpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
