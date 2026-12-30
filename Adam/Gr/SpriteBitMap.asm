BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL GrInit4GuestHC
EXTERN DefineLstLoadHC
GrInit4GuestHC:
	HC_DEFINE_LISTS gr_init4_lists,1
	RET

SECTION .rodata
GLOBAL sprite_bitmap_source,sprite_bitmap_size
sprite_bitmap_source:
	INCBIN	"Adam/Gr/SpriteBitMap.HC"
sprite_bitmap_end:
	ALIGN	8, DB 0
sprite_bitmap_size:
	DQ	sprite_bitmap_end-sprite_bitmap_source

SECTION .text

GLOBAL PopUpSpriteBitMapGuestHC
EXTERN PopUpSpriteBitMapCpp
HOLYC_CPP PopUpSpriteBitMapGuestHC,PopUpSpriteBitMapCpp,2

GLOBAL GrBitMapEdPrepPersistentDCGuestHC
EXTERN GrBitMapEdPrepPersistentDCCpp
HOLYC_CPP GrBitMapEdPrepPersistentDCGuestHC,GrBitMapEdPrepPersistentDCCpp,4

GLOBAL GrBitMapEdTrimToExtentsGuestHC
EXTERN GrBitMapEdTrimToExtentsCpp
HOLYC_CPP GrBitMapEdTrimToExtentsGuestHC,GrBitMapEdTrimToExtentsCpp,6

GLOBAL GrBitMapEdAddOutlineGuestHC
EXTERN GrBitMapEdAddOutlineCpp
HOLYC_CPP GrBitMapEdAddOutlineGuestHC,GrBitMapEdAddOutlineCpp,4

GLOBAL GrBitMapEdEtchGuestHC
EXTERN GrBitMapEdEtchCpp
HOLYC_CPP GrBitMapEdEtchGuestHC,GrBitMapEdEtchCpp,3

GLOBAL SpriteBitMapEdGuestHC
EXTERN SpriteBitMapEdCpp
HOLYC_CPP SpriteBitMapEdGuestHC,SpriteBitMapEdCpp,9

SECTION .note.GNU-stack noalloc noexec nowrite progbits
