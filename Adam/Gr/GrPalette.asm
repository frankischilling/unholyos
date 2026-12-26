BITS 64

SECTION .rodata
GLOBAL gr_palette_source,gr_palette_size
gr_palette_source:
	INCBIN	"Adam/Gr/GrPalette.HC"
gr_palette_end:
	ALIGN	8, DB 0
gr_palette_size:
	DQ	gr_palette_end-gr_palette_source

SECTION .note.GNU-stack noalloc noexec nowrite progbits
