BITS 64
SECTION .rodata

; Only substitute a native entry for the HolyC file it translates.
%MACRO ADAM_SOURCE 2
GLOBAL %1_source,%1_size
%1_source:
	INCBIN	%2
%%end:
	ALIGN	8, DB 0
%1_size:
	DQ	%%end-%1_source
%ENDMACRO

ADAM_SOURCE adam_math,"Adam/AMath.HC"
ADAM_SOURCE adam_training,"Adam/Training.HC"
ADAM_SOURCE adam_mem,"Adam/AMem.HC"
ADAM_SOURCE adam_tasks,"Adam/TaskRep.HC"
ADAM_SOURCE adam_ode,"Adam/AMathODE.HC"

ADAM_SOURCE gr_text,"Adam/Gr/GrTextBase.HC"
ADAM_SOURCE gr_dc,"Adam/Gr/GrDC.HC"
ADAM_SOURCE gr_math,"Adam/Gr/GrMath.HC"
ADAM_SOURCE gr_bitmap,"Adam/Gr/GrBitMap.HC"
ADAM_SOURCE gr_prim,"Adam/Gr/GrPrimatives.HC"
ADAM_SOURCE gr_comp,"Adam/Gr/GrComposites.HC"
ADAM_SOURCE spr_new,"Adam/Gr/SpriteNew.HC"
ADAM_SOURCE spr_plot,"Adam/Gr/GrSpritePlot.HC"
ADAM_SOURCE spr_mesh,"Adam/Gr/SpriteMesh.HC"
ADAM_SOURCE spr_code,"Adam/Gr/SpriteCode.HC"
ADAM_SOURCE spr_side,"Adam/Gr/SpriteSideBar.HC"
ADAM_SOURCE spr_main,"Adam/Gr/SpriteMain.HC"
ADAM_SOURCE doc_gr,"Adam/DolDoc/DocGr.HC"
