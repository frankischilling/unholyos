%include "Kernel/KernelA.inc"

; HolyC entry points for Terry A. Davis's Kernel/EdLite.HC.
GLOBAL EdLiteUpdateHC,EdLiteHC,ToFileLineHC,EdLiteFileLineHC,FixSetHC,FixHC
EXTERN EdLiteUpdate,EdLiteCpp,ToFileLineCpp,EdLiteFileLine,FixSetGuestCpp,FixCpp

SECTION .text
BITS 64
EXTERN _FREE,_MALLOC
HC_KERNEL_FRAMES EXTERN

HOLYC_CPP EdLiteUpdateHC,EdLiteUpdate,4
HOLYC_COMMAND EdLiteHC,EdLiteCpp,3,1
HOLYC_CPP ToFileLineHC,ToFileLineCpp,3
HOLYC_COMMAND EdLiteFileLineHC,EdLiteFileLine,2,1
GLOBAL FixSetHC.execute
HOLYC_COMMAND FixSetHC,FixSetGuestCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND FixHC,FixCpp,1,1,HC_CALL_USER

SECTION .note.GNU-stack noalloc noexec nowrite progbits
