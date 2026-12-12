BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

; Keep the original menu literal shared by the list indices. DefineLstLoad
; records its HolyC caller and installs a new entry in the calling task.
GLOBAL GrInit4GuestHC
EXTERN sprite_bitmap_menu,DefineLstLoadHC
GrInit4GuestHC:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	QWORD [REL sprite_bitmap_menu]
	LEA	RAX,[REL .name]
	PUSH	RAX
	CALL	DefineLstLoadHC
	POP	RBP
	RET
.name:	DB	"ST_SPRITE_BITMAP_MENU",0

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
