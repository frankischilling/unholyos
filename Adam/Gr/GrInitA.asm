BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL GrInit1GuestHC
EXTERN GrInit1HolyC
HOLYC_CPP GrInit1GuestHC,GrInit1HolyC,0

SECTION .rodata
GLOBAL gr_lists_source,gr_lists_size
gr_lists_source:
	INCBIN	"Adam/Gr/GrInitA.HC"
gr_lists_end:
	ALIGN	8, DB 0
gr_lists_size:
	DQ	gr_lists_end-gr_lists_source

SECTION .note.GNU-stack noalloc noexec nowrite progbits
