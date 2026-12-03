GLOBAL GrUpdateLine64,GrUpdateLine64FlushCache,DCBlotColor4,IsPixCovered0Cpp
GLOBAL GrRopEquU8NoClipping,GrUpdateTextBGRow
GLOBAL GrBlot3Outside
EXTERN gr,rev_bits_table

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

GrUpdateLine64:
	XOR	EAX,EAX
	JMP	GrUpdateLineCommon
GrUpdateLine64FlushCache:
	MOV	EAX,1
GrUpdateLineCommon:
	PUSH	RBP
	PUSH	RBX
	MOV	EBP,EAX
	TEST	RDX,RDX
	JZ	.done
	MOV	R11,RDI
	MOV	R10,RSI
	MOV	R9,RCX
	MOV	RSI,[R10]
	MOV	RBX,[REL rev_bits_table]
	MOV	RCX,RDX
	MOV	RDI,[R9]
	MOV	R8,[R11]

.next:
	LODSQ
	TEST	EBP,EBP
	JNZ	.write
	CMP	QWORD [RDI],RAX
	JE	.advance
.write:	MOV	QWORD [RDI],RAX
%rep 8
	XLATB
	ROR	RAX,8
%endrep
	MOV	QWORD [R8],RAX

.advance:
	ADD	RDI,8
	ADD	R8,8
	DEC	RCX
	JNZ	.next
	MOV	QWORD [R11],R8
	MOV	QWORD [R9],RDI
	MOV	QWORD [R10],RSI
.done:
	POP	RBX
	POP	RBP
	RET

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

DCBlotColor4:
	TEST	RCX,RCX
	JZ	.done
	PUSH	RBX
	PUSH	RBP
	MOV	R11,0x00AA00AA00AA00AA
	MOV	RBP,0x0000CCCC0000CCCC
	MOV	R8,RDX
	MOV	R9,RDI
	LEA	R10,[RDI+RCX*2]
	ADD	RDI,RCX
	LEA	RBX,[R10+RCX]
.next:
	LODSQ
	CMP	RAX,[R8]
	JE	.advance
	MOV	QWORD [R8],RAX

	GR_TRANSPOSE_BITS 7,R11
	GR_TRANSPOSE_BITS 14,RBP
	; Only the low four rows are used after the last swap.
	MOV	RDX,RAX
	SHR	RDX,28
	XOR	EDX,EAX
	AND	EDX,0xF0F0F0F0
	XOR	EAX,EDX

	MOV	BYTE [R9],AL
	MOV	BYTE [RDI],AH
	SHR	EAX,16
	MOV	BYTE [R10],AL
	MOV	BYTE [RBX],AH
.advance:
	ADD	R8,8
	INC	RDI
	INC	RBX
	INC	R9
	INC	R10
	DEC	RCX
	JNZ	.next
	POP	RBP
	POP	RBX
.done:
	RET

; SysV registers carry task, x and y. The HolyC entry uses the kernel adapter.
IsPixCovered0Cpp:
	SAR	RDX,3
	SAR	RSI,3
	IMUL	RDX,80
	ADD	RDX,RSI
	XOR	EAX,EAX
	CMP	RDX,4800
	JAE	.done
	MOV	RCX,[gr+72]
	MOVZX	ESI,WORD [RDI+0x30C]
	CMP	SI,[RCX+RDX*2]
	JAE	.done
	INC	EAX
.done:
	RET

; TempleOS GrUpdateTextBG writes eight scanlines for each text cell.
GrUpdateTextBGRow:
.cell:
	LODSD
	MOV	R10D,EAX
	SHR	R10D,8
	TEST	EAX,0x70000000
	JZ	.color
	BT	EAX,30
	JNC	.invert
	NOT	R10B
.invert:
	BT	EAX,29
	JNC	.blink
	ROR	R10B,4
.blink:
	BT	EAX,28
	JNC	.color
	TEST	R9B,R9B
	JZ	.color
	ROR	R10B,4
.color:
	SHR	R10B,4
	MOVZX	R10D,R10B
	MOV	R10,[R8+R10*8]
	MOV	R11,RDI
%rep 7
	MOV	[R11],R10
	ADD	R11,RCX
%endrep
	MOV	[R11],R10
	ADD	RDI,8
	DEC	RDX
	JNZ	.cell
	RET

; Apply the foreground color to the set pixels of each glyph row.
GrRopEquU8NoClipping:
	MOV	R8,[REL gr]		; CGrGlbls.to_8_bits
	MOV	R11D,8
.row:
	MOVZX	EAX,DIL
	MOV	RAX,[R8+RAX*8]
	TEST	RAX,RAX
	JZ	.advance
	MOV	R9,[RSI]
	MOV	R10,R9
	XOR	R10,RCX
	AND	R10,RAX
	XOR	R9,R10
	MOV	[RSI],R9
.advance:
	SHR	RDI,8
	ADD	RSI,RDX
	DEC	R11D
	JNZ	.row
	RET

SECTION .note.GNU-stack noalloc noexec nowrite progbits
