%include "Kernel/KernelA.inc"

BITS 64

GLOBAL GrPlotGuestHC,GrPeekGuestHC,GrPlot3BGuestHC,GrPlot3GuestHC
EXTERN GrPeekHC,GrPlotHC,GrPlot3BHC,GrPlot3HC
EXTERN sys_winmgr_task
EXTERN gr_plot_source,gr_peek_source,gr_plot3b_source,gr_plot3_source

%define CDC_WIDTH             16
%define CDC_WIDTH_INTERNAL    20
%define CDC_HEIGHT            24
%define CDC_FLAGS             28
%define CDC_COLOR             160
%define CDC_BKCOLOR           164
%define CDC_BRUSH             192
%define CDC_THICK             228
%define CDC_TRANSFORM         232
%define CDC_COLLISION_CNT     304
%define CDC_WIN_TASK          368
%define CDC_BODY              384
%define CDC_DEPTH_BUF         392
%define CDC_DB_Z              400

%define DCF_TRANSFORMATION    0x100
%define DCF_SYMMETRY          0x200
%define DCF_LOCATE_NEAREST    0x800
%define DCF_DONT_DRAW         0x1000
%define DCF_SCRN_BITMAP       0x4000
%define DCF_RECORD_EXTENTS    0x10000
%define DCF_ON_TOP            0x20000
%define POINT_FLAGS (DCF_LOCATE_NEAREST|DCF_DONT_DRAW|DCF_RECORD_EXTENTS)
%define ROPB_XOR              1
%define ROPB_COLLISION        2
%define ROPB_MONO             3
%define ROPF_DITHER           0x40000000
%define ROPF_PROBABILITY_DITHER 0x80000000
%define TRANSPARENT           0xFF

SECTION .text

; RAX is the DC. Leave the HolyC arguments intact for the C++ entry
; when the window needs the per-cell IsPixCovered0 test.
%macro GR_WINDOW 2
	MOV	R9,[RAX+CDC_WIN_TASK]
	TEST	DWORD [RAX+CDC_FLAGS],DCF_ON_TOP
	JNZ	%%translate
	MOV	RDX,[REL sys_winmgr_task]
	CMP	[R9+CTask_NEXT_TASK],RDX
	JNE	%1
%%translate:
	MOV	RCX,[RSP+16]
	ADD	RCX,[R9+CTask_PIX_LEFT]
	ADD	RCX,[R9+CTask_SCROLL_X]
	CMP	RCX,[R9+CTask_PIX_LEFT]
	JL	%2
	CMP	RCX,[R9+CTask_PIX_RIGHT]
	JG	%2
	MOV	RDX,[RSP+24]
	ADD	RDX,[R9+CTask_PIX_TOP]
	ADD	RDX,[R9+CTask_SCROLL_Y]
	CMP	RDX,[R9+CTask_PIX_TOP]
	JL	%2
	CMP	RDX,[R9+CTask_PIX_BOTTOM]
	JG	%2
%endmacro

; Clip RCX,RDX to the logical bitmap. R9 receives the padded index.
%macro GR_INDEX 1
	MOV	R9D,[RAX+CDC_WIDTH]
	TEST	R9D,R9D
	JLE	%1
	CMP	RCX,R9
	JAE	%1
	MOV	R9D,[RAX+CDC_HEIGHT]
	TEST	R9D,R9D
	JLE	%1
	CMP	RDX,R9
	JAE	%1
	MOVSXD	R9,DWORD [RAX+CDC_WIDTH_INTERNAL]
	IMUL	R9,RDX
	ADD	R9,RCX
%endmacro

GrPeekGuestHC:
	MOV	RAX,[RSP+8]
	TEST	RAX,RAX
	JZ	.source
	TEST	DWORD [RAX+CDC_FLAGS],DCF_SCRN_BITMAP
	JZ	GrPeekHC
	GR_WINDOW GrPeekHC,.outside
	GR_INDEX .outside
	MOV	RAX,[RAX+CDC_BODY]
	TEST	RAX,RAX
	JZ	.outside
	MOVZX	EAX,BYTE [RAX+R9]
	RET	24
.outside:
	MOV	RAX,-1
	RET	24
.source:
	JMP	[REL gr_peek_source]

; GrPlot ignores depth and thickness. GrPlot3B ignores thickness alone.
; The fifth argument names the matching C++ adapter. It takes the
; original coordinates and performs its own clipping after callbacks.
%macro GR_POINT 5
%1:
	MOV	RAX,[RSP+8]
	TEST	RAX,RAX
	JZ	.source
	CMP	QWORD [RAX+CDC_BODY],0
	JE	.source
	MOV	R8D,[RAX+CDC_COLOR]
	CMP	BYTE [RAX+CDC_COLOR+1],ROPB_MONO
	JA	.source
	CMP	QWORD [RAX+CDC_BRUSH],0
	JNE	.general
	TEST	R8D,ROPF_PROBABILITY_DITHER
	JNZ	.general
%if %3 == 4
	TEST	DWORD [RAX+CDC_FLAGS],POINT_FLAGS|DCF_TRANSFORMATION|DCF_SYMMETRY
	JNZ	.general
%if %4
	CMP	DWORD [RAX+CDC_THICK],2
	JGE	.general
%endif
%else
	TEST	DWORD [RAX+CDC_FLAGS],POINT_FLAGS
	JNZ	%5
%endif
%if %3 == 4
	; Both 3D routines set db_z even if GrPlot1 clips the point.
	MOV	R9,[RSP+32]
	MOV	[RAX+CDC_DB_Z],R9
%endif
	TEST	DWORD [RAX+CDC_FLAGS],DCF_SCRN_BITMAP
	JNZ	.window
	MOV	RCX,[RSP+16]
	MOV	RDX,[RSP+24]
	JMP	.index
.window:
	GR_WINDOW %5,.done
.index:
	GR_INDEX .done
	XOR	ECX,EDX	; Screen coordinates determine dither parity.
%if %3 == 4
	MOV	CH,[RAX+CDC_BKCOLOR]	; GrPlot0 snapshots this before writing depth.
	MOV	RDX,[RAX+CDC_DEPTH_BUF]
	TEST	RDX,RDX
	JZ	.color
	; Only a nonnegative I64 within the signed depth range can pass.
	MOV	RAX,[RSP+32]
	CMP	RAX,0x7FFFFFFF
	JA	.done
	CMP	EAX,[RDX+R9*4]
	JG	.done
	MOV	[RDX+R9*4],EAX
	MOV	RAX,[RSP+8]
%endif
.color:
	ADD	R9,[RAX+CDC_BODY]
	MOV	EDX,R8D
	CMP	DH,ROPB_COLLISION
	JE	.collision
	TEST	R8D,ROPF_DITHER
	JZ	.write
	TEST	CL,1
	JZ	.write
	MOV	ECX,R8D
	SHR	ECX,16
	MOV	DL,CL
.write:
	CMP	DH,ROPB_XOR
	JE	.xor
	MOV	[R9],DL
.done:
%if %4
	MOV	RAX,[RSP+8]
	MOV	[RAX+CDC_COLOR],R8D
%endif
	MOV	EAX,1
	RET	%3*8
.xor:
	XOR	[R9],DL
	JMP	.done
.collision:
	MOV	DL,[R9]
	CMP	DL,TRANSPARENT
	JE	.done
%if %3 == 4
	CMP	DL,CH
%else
	CMP	DL,[RAX+CDC_BKCOLOR]
%endif
	JE	.done
	INC	QWORD [RAX+CDC_COLLISION_CNT]
	JMP	.done
.general:
%if %3 == 4
	TEST	DWORD [RAX+CDC_FLAGS],DCF_TRANSFORMATION
	JZ	.brush
	CMP	QWORD [RAX+CDC_TRANSFORM],0
	JE	.source
.brush:
%endif
	MOV	RDX,[RAX+CDC_BRUSH]
	TEST	RDX,RDX
	JZ	%5
	CMP	QWORD [RDX+CDC_BODY],0
	JNE	%5
.source:
	JMP	[REL %2]
%endmacro

GR_POINT GrPlotGuestHC,gr_plot_source,3,0,GrPlotHC
GR_POINT GrPlot3BGuestHC,gr_plot3b_source,4,0,GrPlot3BHC
GR_POINT GrPlot3GuestHC,gr_plot3_source,4,1,GrPlot3HC

SECTION .note.GNU-stack noalloc noexec nowrite progbits
