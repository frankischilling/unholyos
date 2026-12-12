BITS 64

GLOBAL GrPlotGuestHC,GrPeekGuestHC,GrPlot3BGuestHC,GrPlot3GuestHC
EXTERN GrPeekHC
EXTERN gr_plot_source,gr_peek_source,gr_plot3b_source,gr_plot3_source

%define CDC_WIDTH             16
%define CDC_WIDTH_INTERNAL    20
%define CDC_HEIGHT            24
%define CDC_FLAGS             28
%define CDC_COLOR             160
%define CDC_BKCOLOR           164
%define CDC_BRUSH             192
%define CDC_THICK             228
%define CDC_COLLISION_CNT     304
%define CDC_BODY              384
%define CDC_DEPTH_BUF         392
%define CDC_DB_Z              400

%define DCF_TRANSFORMATION    0x100
%define DCF_SYMMETRY          0x200
%define DCF_LOCATE_NEAREST    0x800
%define DCF_DONT_DRAW         0x1000
%define DCF_SCRN_BITMAP       0x4000
%define DCF_RECORD_EXTENTS    0x10000
%define POINT_FLAGS (DCF_SCRN_BITMAP|DCF_LOCATE_NEAREST|DCF_DONT_DRAW|DCF_RECORD_EXTENTS)
%define ROPB_XOR              1
%define ROPB_COLLISION        2
%define ROPB_MONO             3
%define ROPF_DITHER           0x40000000
%define ROPF_PROBABILITY_DITHER 0x80000000
%define TRANSPARENT           0xFF

SECTION .text

GrPeekGuestHC:
	MOV	RAX,[RSP+8]
	TEST	RAX,RAX
	JZ	.source
	TEST	DWORD [RAX+CDC_FLAGS],DCF_SCRN_BITMAP
	JNZ	.source
	JMP	GrPeekHC
.source:
	JMP	[REL gr_peek_source]

; GrPlot ignores depth and thickness. GrPlot3B ignores thickness alone.
; Keep the original stack intact until all checks for a HolyC fallback pass.
%macro GR_POINT 4
%1:
	MOV	RAX,[RSP+8]
	TEST	RAX,RAX
	JZ	.source
%if %3 == 4
	TEST	DWORD [RAX+CDC_FLAGS],POINT_FLAGS|DCF_TRANSFORMATION|DCF_SYMMETRY
	JNZ	.source
%if %4
	CMP	DWORD [RAX+CDC_THICK],2
	JGE	.source
%endif
%else
	TEST	DWORD [RAX+CDC_FLAGS],POINT_FLAGS
	JNZ	.source
	CMP	QWORD [RAX+CDC_DEPTH_BUF],0
	JNE	.source
%endif
	CMP	QWORD [RAX+CDC_BRUSH],0
	JNE	.source
	CMP	QWORD [RAX+CDC_BODY],0
	JE	.source
	MOV	R8D,[RAX+CDC_COLOR]
	TEST	R8D,ROPF_PROBABILITY_DITHER
	JNZ	.source
	CMP	BYTE [RAX+CDC_COLOR+1],ROPB_MONO
	JA	.source
%if %3 == 4
	; Both 3D routines set db_z even if GrPlot1 clips the point.
	MOV	R9,[RSP+32]
	MOV	[RAX+CDC_DB_Z],R9
%endif
	MOV	ECX,[RAX+CDC_WIDTH]
	TEST	ECX,ECX
	JLE	.done
	CMP	[RSP+16],RCX
	JAE	.done
	MOV	EDX,[RAX+CDC_HEIGHT]
	TEST	EDX,EDX
	JLE	.done
	CMP	[RSP+24],RDX
	JAE	.done
	MOVSXD	RCX,DWORD [RAX+CDC_WIDTH_INTERNAL]
	IMUL	RCX,[RSP+24]
	ADD	RCX,[RSP+16]
%if %3 == 4
	MOV	RDX,[RAX+CDC_DEPTH_BUF]
	TEST	RDX,RDX
	JZ	.color
	; Only a nonnegative I64 within the signed depth range can pass.
	CMP	R9,0x7FFFFFFF
	JA	.done
	CMP	R9D,[RDX+RCX*4]
	JG	.done
	MOV	[RDX+RCX*4],R9D
%endif
.color:
	ADD	RCX,[RAX+CDC_BODY]
	MOV	EDX,R8D
	TEST	R8D,ROPF_DITHER
	JZ	.write
	MOV	R9,[RSP+16]
	XOR	R9,[RSP+24]
	TEST	R9B,1
	JZ	.write
	MOV	R9D,R8D
	SHR	R9D,16
	MOV	DL,R9B
.write:
	CMP	DH,ROPB_XOR
	JE	.xor
	CMP	DH,ROPB_COLLISION
	JE	.collision
	MOV	[RCX],DL
.done:
%if %4
	MOV	[RAX+CDC_COLOR],R8D
%endif
	MOV	EAX,1
	RET	%3*8
.xor:
	XOR	[RCX],DL
	JMP	.done
.collision:
	MOV	DL,[RCX]
	CMP	DL,TRANSPARENT
	JE	.done
	CMP	DL,[RAX+CDC_BKCOLOR]
	JE	.done
	INC	QWORD [RAX+CDC_COLLISION_CNT]
	JMP	.done
.source:
	JMP	[REL %2]
%endmacro

GR_POINT GrPlotGuestHC,gr_plot_source,3,0
GR_POINT GrPlot3BGuestHC,gr_plot3b_source,4,0
GR_POINT GrPlot3GuestHC,gr_plot3_source,4,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
