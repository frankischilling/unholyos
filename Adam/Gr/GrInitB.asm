BITS 64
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
