%include "Kernel/KernelA.inc"

SECTION .text
BITS 64

GLOBAL GodCallHolyC1,GodCallHolyC2
CALL_HOLYC_CALLBACK GodCallHolyC1,1
CALL_HOLYC_CALLBACK GodCallHolyC2,2

GLOBAL BibleInitHC,BibleLine2VerseHC,BookLinesHC,BibleVerseHC
GLOBAL BibleDocHC,BibleViewHC,CtrlAltBHC
EXTERN BibleInit,BibleLine2VerseCpp,BookLinesCpp,BibleVerseCpp
EXTERN BibleDocCpp,BibleViewCpp,CtrlAltBCpp
EXTERN DefineLstLoadHC
HOLYC_COMMAND BibleInitHC,BibleInit,0,0,HC_CALL_PRINT

; DefineLstLoad records the return address. Keep a separate call site for
; each literal in BibleInit, just as in Adam/God/GodBible.HC.
%macro BIBLE_LIST 1
GLOBAL BibleInitHC.%1
.%1:
	PUSH	RBP
	MOV	RBP,RDX
	PUSH	RSI
	PUSH	RDI
	CALL	DefineLstLoadHC
	POP	RBP
	RET
%endmacro
BIBLE_LIST books
BIBLE_LIST lines

HOLYC_CPP BibleLine2VerseHC,BibleLine2VerseCpp,2
HOLYC_CPP BookLinesHC,BookLinesCpp,4
HOLYC_CPP BibleVerseHC,BibleVerseCpp,3
HOLYC_CPP BibleDocHC,BibleDocCpp,0
HOLYC_CPP BibleViewHC,BibleViewCpp,0
HOLYC_CPP CtrlAltBHC,CtrlAltBCpp,1

GLOBAL TimeStampCBHC,KbdMsTimeCBHC,PopUpTimerOkHC,GodPickHC
GLOBAL GodBitsInsHC,GodHexInsHC,GodBitsHC,GodInitHC
GLOBAL GodWordStrHC,GodWordHC,GodBiblePassageHC
EXTERN TimeStampCBCpp,KbdMsTimeCBCpp,PopUpTimerOk,GodPick
EXTERN GodBitsInsCpp,GodHexInsCpp,GodBitsCpp,GodInitCpp
EXTERN GodWordStrCpp,GodWordCpp,GodBiblePassageCpp
HOLYC_CPP TimeStampCBHC,TimeStampCBCpp,3
HOLYC_CPP KbdMsTimeCBHC,KbdMsTimeCBCpp,3
HOLYC_CPP PopUpTimerOkHC,PopUpTimerOk,2
HOLYC_CPP GodPickHC,GodPick,1
HOLYC_CPP GodBitsInsHC,GodBitsInsCpp,2
HOLYC_CPP GodHexInsHC,GodHexInsCpp,1
HOLYC_CPP GodBitsHC,GodBitsCpp,2
HOLYC_COMMAND GodInitHC,GodInitCpp,2
HOLYC_CPP GodWordStrHC,GodWordStrCpp,1
HOLYC_CPP GodWordHC,GodWordCpp,1
HOLYC_CPP GodBiblePassageHC,GodBiblePassageCpp,1

GLOBAL InsNoteHC,GodSongStrHC,GodSongHC
EXTERN InsNote,GodSongStrCpp,GodSongCpp
HOLYC_CPP InsNoteHC,InsNote,4
HOLYC_CPP GodSongStrHC,GodSongStrCpp,0
HOLYC_CPP GodSongHC,GodSongCpp,0

GLOBAL GodDoodleDrawHC,GodDoodleSmoothHC,GodDoodleBitsInsHC,GodDoodleHexInsHC
GLOBAL GodDoodleBitsHC,GodDoodleRunHC,GodDoodleSpriteHC,GodDoodleHC
EXTERN GodDoodleDrawCpp,GodDoodleSmooth,GodDoodleBitsIns,GodDoodleHexIns
EXTERN GodDoodleBits,GodDoodleRunCpp,GodDoodleSpriteCpp,GodDoodleCpp
HOLYC_CPP GodDoodleDrawHC,GodDoodleDrawCpp,2
HOLYC_CPP GodDoodleSmoothHC,GodDoodleSmooth,1
HOLYC_CPP GodDoodleBitsInsHC,GodDoodleBitsIns,2
HOLYC_CPP GodDoodleHexInsHC,GodDoodleHexIns,1
HOLYC_CPP GodDoodleBitsHC,GodDoodleBits,1
HOLYC_CPP GodDoodleRunHC,GodDoodleRunCpp,2
HOLYC_CPP GodDoodleSpriteHC,GodDoodleSpriteCpp,1
HOLYC_CPP GodDoodleHC,GodDoodleCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
