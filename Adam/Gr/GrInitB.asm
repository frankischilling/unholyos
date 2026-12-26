BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL GrSetUpTablesGuestHC,WinZBufFillGuestHC,WinZBufUpdateGuestHC,GrInit2GuestHC
EXTERN GrSetUpTablesHolyC,WinZBufFillCpp,WinZBufUpdateCpp,GrInit2HolyC
HOLYC_CPP GrSetUpTablesGuestHC,GrSetUpTablesHolyC,0
HOLYC_CPP WinZBufFillGuestHC,WinZBufFillCpp,1
HOLYC_CPP WinZBufUpdateGuestHC,WinZBufUpdateCpp,0
HOLYC_CPP GrInit2GuestHC,GrInit2HolyC,0

SECTION .rodata

; MakeGr compares the installed source before selecting native startup.
; Keep this copy in Compiler.BIN, outside the low BIOS kernel.
GLOBAL gr_init_source,gr_init_size
gr_init_source:
	INCBIN	"Adam/Gr/GrInitB.HC"
gr_init_end:
	ALIGN	8, DB 0
gr_init_size:
	DQ	gr_init_end-gr_init_source

SECTION .note.GNU-stack noalloc noexec nowrite progbits
