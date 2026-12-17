%include "Kernel/KernelA.inc"

GLOBAL DocEntryDelHC,DocEntryCopyHC,DocInsEntryHC
GLOBAL DocUndoDelHC,DocUndoCntSetHC
EXTERN _Z10DocUndoDelP8CDocUndo,_Z13DocUndoCntSetR4CDoc
EXTERN _Z11DocEntryDelR4CDocR13CDocEntryBase
EXTERN _Z12DocEntryCopyR4CDocRK13CDocEntryBase
EXTERN _Z11DocInsEntryR4CDocR13CDocEntryBase

SECTION .text
BITS 64

HOLYC_CPP DocEntryDelHC,_Z11DocEntryDelR4CDocR13CDocEntryBase,2
DocUndoDelHC:
	HC_FRAME_ENTER
	MOV	RDI,[RBP+24]	; DocNew.HC leaves the first CDoc * unnamed.
	HC_FRAME_CALL _Z10DocUndoDelP8CDocUndo
	RET	16
HOLYC_CPP DocUndoCntSetHC,_Z13DocUndoCntSetR4CDoc,1
HOLYC_CPP DocEntryCopyHC,_Z12DocEntryCopyR4CDocRK13CDocEntryBase,2
HOLYC_CPP DocInsEntryHC,_Z11DocInsEntryR4CDocR13CDocEntryBase,2

SECTION .note.GNU-stack noalloc noexec nowrite progbits
