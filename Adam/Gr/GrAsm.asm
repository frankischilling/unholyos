%include "Kernel/KernelA.inc"

GLOBAL GrUpdateLine64:function (GrUpdateLine64.end-GrUpdateLine64)
GLOBAL GrUpdateLine64FlushCache:function (GrUpdateLine64FlushCache.end-GrUpdateLine64FlushCache)
GLOBAL DCBlotColor4:function (DCBlotColor4.end-DCBlotColor4)
GLOBAL IsPixCovered0Cpp:function (IsPixCovered0Cpp.end-IsPixCovered0Cpp)
GLOBAL GrUpdateVGAWords:function (GrUpdateVGAWords.end-GrUpdateVGAWords)
GLOBAL GrUpdateVGAFlushPlane:function (GrUpdateVGAFlushPlane.end-GrUpdateVGAFlushPlane)
GLOBAL GrUpdateTextBGRow:function (GrUpdateTextBGRow.end-GrUpdateTextBGRow)
GLOBAL GrUpdateTextFGRow:function (GrUpdateTextFGRow.end-GrUpdateTextFGRow)
GLOBAL GrUpdateTextModeCells:function (GrUpdateTextModeCells.end-GrUpdateTextModeCells)
GLOBAL _GR_ROP_EQU_U8_NO_CLIPPING:function (_GR_ROP_EQU_U8_NO_CLIPPING.end-_GR_ROP_EQU_U8_NO_CLIPPING)
GLOBAL GrBlot3Outside:function (GrBlot3Outside.end-GrBlot3Outside)
GLOBAL GrZoomPlane:function (GrZoomPlane.end-GrZoomPlane)
EXTERN gr,text,rev_bits_table

SECTION .text
BITS 64

; A radius of |axis 1| + |axis 2| bounds the whole 32.32 sampling grid.
; Keep the sample walk for depth blits, which write db_z even off screen.
%define CDC_WIDTH	16
%define CDC_HEIGHT	24
%define CDC_FLAGS_HIGH	29
%define CDC_WIN_TASK	368
%define CDC_DEPTH_BUF	392
%define CDC_SCRN_HIGH	0x40
%define CTASK_PIX_LEFT	0xD0
%define CTASK_PIX_TOP	0xE8
%define CTASK_SCROLL_X	0x100
%define CTASK_SCROLL_Y	0x108

GrBlot3Outside:
	XOR	EAX,EAX
	CMP	RCX,0xFFFF
	JA	.done
	CMP	QWORD [RDI+CDC_DEPTH_BUF],0
	JNE	.done
	TEST	BYTE [RSI+CDC_FLAGS_HIGH],CDC_SCRN_HIGH
	JNZ	.done
	MOVSXD	R8,DWORD [RDX]
	MOVSXD	R9,DWORD [RDX+8]
	; Leave room for both projected axes without a signed 32.32 wrap.
	LEA	ESI,[R8+0x40000000]
	LEA	EDX,[R9+0x40000000]
	OR	ESI,EDX
	JS	.done
	TEST	BYTE [RDI+CDC_FLAGS_HIGH],CDC_SCRN_HIGH
	JZ	.bounds
	MOV	RDX,[RDI+CDC_WIN_TASK]
	ADD	R8,[RDX+CTASK_PIX_LEFT]
	ADD	R8,[RDX+CTASK_SCROLL_X]
	ADD	R9,[RDX+CTASK_PIX_TOP]
	ADD	R9,[RDX+CTASK_SCROLL_Y]
.bounds:
	ADD	R8,RCX
	ADD	R9,RCX
	MOVSXD	RDX,DWORD [RDI+CDC_WIDTH]
	LEA	RDX,[RDX+RCX*2]
	CMP	R8,RDX
	JAE	.outside
	MOVSXD	RDX,DWORD [RDI+CDC_HEIGHT]
	LEA	RDX,[RDX+RCX*2]
	CMP	R9,RDX
	SETAE	AL
.done:
	RET
.outside:
	INC	EAX
	RET
.end:

; Translate RAX through the live byte table in RBX. Keep the original
; bytes separate from the result in R8 so each lookup can start early.
%macro GR_REVERSE_BYTES 0
	MOVZX	R8D,AL
	MOVZX	R8D,BYTE [RBX+R8]
%assign lane 1
%rep 7
	SHR	RAX,8
	MOVZX	R9D,AL
	MOVZX	R9D,BYTE [RBX+R9]
	SHL	R9,lane*8
	OR	R8,R9
%assign lane lane+1
%endrep
%undef lane
%endmacro

; GrScrn.HC passes one row at a time. Preserve the source, cache, VGA
; order for every word, including redirected and overlapping buffers.
%macro GR_UPDATE_LINE64 1
	TEST	RDX,RDX
	JZ	%%empty
	PUSH	RBX
	PUSH	RCX
	MOV	R11,RDI
	MOV	R10,RSI
	MOV	RSI,[R10]
	MOV	RBX,[REL rev_bits_table]
	MOV	RDI,[RCX]
	MOV	RCX,RDX
	MOV	RDX,[R11]
%%next:
	MOV	RAX,[RSI]
%if %1
	MOV	[RDI],RAX
	GR_REVERSE_BYTES
	MOV	[RDX],R8
%else
	CMP	[RDI],RAX
	JNE	%%dirty
%endif
%%advance:
	ADD	RSI,8
	ADD	RDI,8
	ADD	RDX,8
	DEC	RCX
	JNZ	%%next
	POP	RCX
	MOV	[R11],RDX
	MOV	[RCX],RDI
	MOV	[R10],RSI
	POP	RBX
%%empty:
	RET
%if !%1
%%dirty:
	MOV	[RDI],RAX
	GR_REVERSE_BYTES
	MOV	[RDX],R8
	JMP	%%advance
%endif
%endmacro

GrUpdateLine64:
	GR_UPDATE_LINE64 0
.end:

GrUpdateLine64FlushCache:
	GR_UPDATE_LINE64 1
.end:

%define VGA_RUN_BYTES 512

; The list is one-based and runs backwards. Stage adjacent words in
; address order. GrAsm.HC writes one U64 per 64 pixels to the aperture.
; GrUpdateVGAPlanes only uses this entry for disjoint RAM and VGA.
GrUpdateVGAWords:
	PUSH	RBX
	SUB	RSP,VGA_RUN_BYTES
	MOV	R10,RDI
	MOV	R11,RSI
	MOV	RBX,[REL rev_bits_table]
.next:
	LEA	RSI,[RSP+VGA_RUN_BYTES]
.word:
	DEC	ECX
	MOV	RAX,[R11+RCX*8]
	GR_REVERSE_BYTES
	SUB	RSI,8
	MOV	[RSI],R8
	MOVZX	EAX,WORD [RDX+RCX*2]
	TEST	EAX,EAX
	JZ	.emit
	CMP	EAX,ECX
	JNE	.emit
	CMP	RSI,RSP
	JNE	.word
.emit:
	LEA	RDI,[R10+RCX*8]
	LEA	RCX,[RSP+VGA_RUN_BYTES]
	SUB	RCX,RSI
	SHR	ECX,3
	CMP	ECX,1
	JNE	.run
	; A single changed word is still in R8.
	MOV	[RDI],R8
	JMP	.done
.run:
	REP MOVSQ
.done:
	MOV	ECX,EAX
	TEST	ECX,ECX
	JNZ	.next
	ADD	RSP,VGA_RUN_BYTES
	POP	RBX
	RET
.end:

; Forced updates visit every word in plane order, including cache hits.
; Keep the unmodified word in the cache and reverse only the VGA copy.
GrUpdateVGAFlushPlane:
	TEST	RCX,RCX
	JZ	.empty
	PUSH	RBX
	SUB	RSP,VGA_RUN_BYTES
	MOV	RBX,[REL rev_bits_table]
	MOV	R10,RSI
	MOV	R11,RCX
.next:
	XOR	ECX,ECX
.word:
	MOV	RAX,[R10+RCX]
	MOV	[RDX+RCX],RAX
	GR_REVERSE_BYTES
	MOV	[RSP+RCX],R8
	ADD	ECX,8
	DEC	R11
	JZ	.emit
	CMP	ECX,VGA_RUN_BYTES
	JNE	.word
.emit:
	ADD	R10,RCX
	ADD	RDX,RCX
	MOV	RSI,RSP
	SHR	ECX,3
	REP MOVSQ
	TEST	R11,R11
	JNZ	.next
	ADD	RSP,VGA_RUN_BYTES
	POP	RBX
.empty:
	RET
.end:

%undef VGA_RUN_BYTES

; Swap paired groups of bits across the diagonal of an eight-row matrix.
%macro GR_TRANSPOSE_BITS 2
	MOV	RDX,RAX
	SHR	RDX,%1
	XOR	RDX,RAX
	AND	RDX,%2
	XOR	RAX,RDX
	SHL	RDX,%1
	XOR	RAX,RDX
%endmacro

%macro GR_PACK_COLOR4_WORD 1
%if %1 != 0
	MOV	RAX,[RSI+RCX*8+%1*8]
	CMP	RAX,[R8+RCX*8+%1*8]
	JE	%%advance
.changed%1:
%endif
	MOV	[R8+RCX*8+%1*8],RAX

	GR_TRANSPOSE_BITS 7,R11
	GR_TRANSPOSE_BITS 14,R12
	; Only the low four rows are used after the last swap.
	MOV	RDX,RAX
	SHR	RDX,28
	XOR	EDX,EAX
	AND	EDX,0xF0F0F0F0
	XOR	EAX,EDX

	MOV	[RDI+RCX+%1],AL
	MOV	[RBX+RCX+%1],AH
	SHR	EAX,16
	MOV	[R10+RCX+%1],AL
	MOV	[RBP+RCX+%1],AH
%%advance:
%endmacro

DCBlotColor4:
	TEST	RCX,RCX
	JZ	.done
	PUSH	RBX
	PUSH	RBP
	PUSH	R12
	MOV	R11,0x00AA00AA00AA00AA
	MOV	R12,0x0000CCCC0000CCCC
	MOV	R8,RDX
	MOV	R9,RCX
	LEA	RBX,[RDI+RCX]
	LEA	R10,[RBX+RCX]
	LEA	RBP,[R10+RCX]
	XOR	ECX,ECX
	; Keep the word order when the cache and source overlap.
	; Handle the short prefix before processing 32 pixels per loop.
	TEST	R9B,3
	JZ	.next
.prefix:
	MOV	RAX,[RSI+RCX*8]
	CMP	RAX,[R8+RCX*8]
	JE	.skip
	GR_PACK_COLOR4_WORD 0
.skip:
	INC	RCX
	CMP	RCX,R9
	JE	.restore
	MOV	EAX,R9D
	SUB	EAX,ECX
	TEST	AL,3
	JNZ	.prefix
.next:
	; Keep all four cache hits together. On a later miss, enter at
	; that word so an earlier store can still affect a later load.
	MOV	RAX,[RSI+RCX*8]
	CMP	RAX,[R8+RCX*8]
	JNE	.dirty
	MOV	RAX,[RSI+RCX*8+8]
	CMP	RAX,[R8+RCX*8+8]
	JNE	.changed1
	MOV	RAX,[RSI+RCX*8+16]
	CMP	RAX,[R8+RCX*8+16]
	JNE	.changed2
	MOV	RAX,[RSI+RCX*8+24]
	CMP	RAX,[R8+RCX*8+24]
	JE	.advance
	JMP	.changed3
.dirty:
	GR_PACK_COLOR4_WORD 0
	GR_PACK_COLOR4_WORD 1
	GR_PACK_COLOR4_WORD 2
	GR_PACK_COLOR4_WORD 3
.advance:
	ADD	RCX,4
	CMP	RCX,R9
	JB	.next
.restore:
	POP	R12
	POP	RBP
	POP	RBX
.done:
	RET
.end:

; SysV registers carry task, x and y. The HolyC entry uses the kernel adapter.
IsPixCovered0Cpp:
	SAR	RDX,3
	SAR	RSI,3
	IMUL	RDX,80
	ADD	RDX,RSI
	XOR	EAX,EAX
	CMP	RDX,[ABS SYS_FIXED_GR_TEXT_CELLS]
	JAE	.done
	MOV	RCX,[gr+72]
	MOVZX	ESI,WORD [RDI+0x30C]
	CMP	SI,[RCX+RDX*2]
	JAE	.done
	INC	EAX
.done:
	RET
.end:

; GrAsm.HC passes the whole color byte. Only GrScrn.HC masks it to
; the foreground nibble. Leave the eighth font byte in RAX.
%macro GR_ROP_EQU_SCANLINE 0
	MOV	RBX,[RDI]
	MOV	RCX,RDX
	NOT	RCX
	AND	RDX,R8
	AND	RCX,RBX
	OR	RCX,RDX
	MOV	[RDI],RCX
%endmacro

_GR_ROP_EQU_U8_NO_CLIPPING:
	PUSH	RBP
	MOV	RBP,RSP
	MOVZX	RAX,BYTE [RBP+16]
	MOV	RDX,[REL text+40]
	MOV	RAX,[RDX+RAX*8]
	BT	QWORD [RBP+16],31
	JNC	.font
	MOV	RBX,0xFF00000000000000
	OR	RAX,RBX
.font:
	TEST	RAX,RAX
	JZ	.done
	PUSH	RSI
	PUSH	RDI
	MOVZX	RBX,BYTE [RBP+17]
	MOV	RDX,[REL gr+8]
	MOV	R8,[RDX+RBX*8]
	MOV	R9,[RBP+32]
	MOV	RDI,[RBP+24]
	MOV	RSI,[REL gr]
%rep 7
	MOVZX	RBX,AL
	MOV	RDX,[RSI+RBX*8]
	SHR	RAX,8
	GR_ROP_EQU_SCANLINE
	ADD	RDI,R9
%endrep
	MOV	RDX,[RSI+RAX*8]
	GR_ROP_EQU_SCANLINE
	POP	RDI
	POP	RSI
.done:
	POP	RBP
	RET	24
.end:

; GrScrn.HC applies selection first. Inversion and active blink each
; exchange foreground and background before the presenter masks AH.
%macro GR_TEXT_ATTR 1
	TEST	EAX,0x70000000
	JZ	%%color
	BT	EAX,30
	JNC	%%invert
	NOT	AH
%%invert:
	BT	EAX,29
	JNC	%%blink
	ROR	AH,4
%%blink:
	BT	EAX,28
	JNC	%%color
	CMP	%1,0
	JE	%%color
	ROR	AH,4
%%color:
%endmacro

; TempleOS GrUpdateTextBG writes eight scanlines for each text cell.
GrUpdateTextBGRow:
.cell:
	MOV	EAX,[RSI]
	ADD	RSI,4
	GR_TEXT_ATTR R9B
	SHR	EAX,12
	AND	EAX,15
	MOV	R10,[R8+RAX*8]
	MOV	[RDI],R10
	CMP	RCX,640
	JNE	.strided
%assign scanline 1
%rep 7
	MOV	[RDI+scanline*640],R10
%assign scanline scanline+1
%endrep
.advance:
	ADD	RDI,8
	DEC	RDX
	JNZ	.cell
	RET
.strided:
	LEA	RAX,[RDI+RCX]
	MOV	R11B,7
.scanline:
	MOV	[RAX],R10
	ADD	RAX,RCX
	DEC	R11B
	JNZ	.scanline
	JMP	.advance
.end:

; Draw a TextBase row, carrying the pan into the signed glyph offsets.
%macro GR_TEXT_FG_SCANLINE 0
	MOVZX	EAX,R10B
	MOV	RAX,[R13+RAX*8]
	TEST	RAX,RAX
	JZ	%%next
	MOV	R9,[R11]
	MOV	RBX,R9
	XOR	RBX,R15
	AND	RBX,RAX
	XOR	R9,RBX
	MOV	[R11],R9
%%next:
	SHR	R10,8
	LEA	R11,[R11+RCX]
%endmacro

GrUpdateTextFGRow:
	PUSH	RBX
	PUSH	RBP
	PUSH	R12
	PUSH	R13
	PUSH	R14
	PUSH	R15
	PUSH	R9
	MOV	R12,[REL text+40]	; CTextGlbls.font
	MOV	R13,[REL gr]		; CGrGlbls.to_8_bits
	MOV	R14,[REL gr+8]		; CGrGlbls.to_8_colors
.cell:
	MOV	EAX,[RSI]
	ADD	RSI,4
	MOVZX	R10D,AL
	MOV	R10,[R12+R10*8]
	TEST	EAX,EAX
	JNS	.font
	MOV	RBX,0xFF00000000000000
	OR	R10,RBX
.font:
	TEST	R10,R10
	JZ	.advance
	MOV	R11,RDI
	MOV	EBX,EAX
	AND	EBX,0x03FF0000
	ADD	RBX,R8
	JZ	.attr
	SAR	RBX,16
	MOV	R15D,EBX
	SHL	R15D,27
	SAR	R15D,27
	MOVSXD	R15,R15D
	; TempleOS keeps a positive carry into the vertical offset.
	SAR	RBX,5
	TEST	BL,16
	JZ	.offset
	OR	RBX,-32
.offset:
	IMUL	RBX,RCX
	ADD	RBX,R15
	ADD	R11,RBX
	CMP	R11,[RSP+64]
	JB	.advance
	CMP	R11,[RSP+72]
	JAE	.advance
.attr:
	GR_TEXT_ATTR BYTE [RSP]
	CMP	QWORD [R13],0
	JNE	.all
	MOVZX	EBX,AH
	AND	EBX,15
	MOV	R15,[R14+RBX*8]
	; A zero mask for a blank scanline permits stopping as the glyph
	; shifts to zero. No separate bit scan or scanline counter is needed.
.scanline:
	GR_TEXT_FG_SCANLINE
	JNZ	.scanline
	JMP	.advance
.all:
	; A live mask for zero makes even the trailing scanlines visible.
	; Save the row count, pan and stride across the HolyC call.
	AND	EAX,0x80000FFF
	PUSH	RDX
	PUSH	R8
	PUSH	RCX
	PUSH	RCX
	PUSH	R11
	PUSH	RAX
	CALL	_GR_ROP_EQU_U8_NO_CLIPPING
	POP	RCX
	POP	R8
	POP	RDX
.advance:
	ADD	RDI,8
	DEC	RDX
	JNZ	.cell
	POP	R9
	POP	R15
	POP	R14
	POP	R13
	POP	R12
	POP	RBP
	POP	RBX
	RET
.end:

; Keep GrUpdateTextModeText's forward order even when the VGA alias
; points into the source or the cache. A flush never reads the cache.
%macro GR_TEXT_MODE_CELLS 1
%%cell:
	MOV	EAX,[RSI+R10*4]
	GR_TEXT_ATTR R9B
	AND	EAX,0x7FFF
%if !%1
	CMP	[RDX+R10*2],AX
	JE	%%advance
%endif
	MOV	[RDX+R10*2],AX
	MOV	[RDI+R10*2],AX
%%advance:
	INC	R10
	CMP	R10,RCX
	JB	%%cell
	RET
%endmacro

GrUpdateTextModeCells:
	TEST	RCX,RCX
	JLE	.empty
	XOR	R10D,R10D
	TEST	R8B,R8B
	JNZ	.flush
	GR_TEXT_MODE_CELLS 0
.flush:
	GR_TEXT_MODE_CELLS 1
.empty:
	RET
.end:

; Expand a VGA plane using the stock table's 256-byte slices.
GrZoomPlane:
	PUSH	RBX
	PUSH	RBP
	PUSH	R12
	MOV	RBX,RCX
	MOV	EBP,[RSP+32]
	MOV	R12,R8
	IMUL	R12,RBP
	NEG	R12
	ADD	R12,RBX
	SHL	EBP,8
	TEST	R9,R9
	JLE	.tail
.row:
	MOV	R10,RDI
	LEA	R11,[RSI+R8]
	TEST	R8,R8
	JLE	.pad
	CMP	EBP,256
	JE	.unit
	CMP	EBP,512
	JE	.double
.expand:
	MOVZX	ECX,BYTE [RSI]
	INC	RSI
.pair:
	MOV	AL,[RDX+RCX]
	MOV	AH,[RDX+RCX+256]
	MOV	WORD [RDI],AX
	ADD	RDI,2
	ADD	ECX,512
	CMP	ECX,EBP
	JB	.more
.pixel:
	CMP	RSI,R11
	JB	.expand
	JMP	.pad
.more:
	LEA	EAX,[ECX+256]
	CMP	EAX,EBP
	JB	.pair
	MOV	AL,[RDX+RCX]
	STOSB
	JMP	.pixel
.unit:
	LODSB
	MOVZX	ECX,AL
	MOV	AL,[RDX+RCX]
	STOSB
	CMP	RSI,R11
	JB	.unit
	JMP	.pad
.double:
	MOVZX	ECX,BYTE [RSI]
	INC	RSI
	MOVZX	EAX,BYTE [RDX+RCX]
	MOV	AH,[RDX+RCX+256]
	STOSW
	CMP	RSI,R11
	JB	.double
.pad:
	MOV	RCX,R12
	XOR	EAX,EAX
	REP STOSB
	; Copy forward so every scanline supplies the next one.
	MOV	RSI,R10
	MOV	ECX,[RSP+32]
	DEC	ECX
	IMUL	RCX,RBX
	TEST	BL,7
	JNZ	.copy_bytes
	SHR	RCX,3
	REP MOVSQ
	JMP	.next
.copy_bytes:
	REP MOVSB
.next:
	LEA	RSI,[R11+RBX]
	SUB	RSI,R8
	DEC	R9
	JNZ	.row
.tail:
	MOV	RCX,[RSP+40]
	XOR	EAX,EAX
	REP STOSB
	MOV	RAX,RDI
	POP	R12
	POP	RBP
	POP	RBX
	RET
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
