GLOBAL GrUpdateLine64,GrUpdateLine64FlushCache,DCBlotColor4,IsPixCovered0Cpp
GLOBAL GrRopEquU8NoClipping,GrUpdateTextBGRow
EXTERN gr,rev_bits_table

SECTION .text
BITS 64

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

; Gather the low bit of each pixel byte into bits 0 through 7 of one plane.
%macro GR_PACK_PLANE 1
	MOV	RDX,RAX
	AND	RDX,R11
	IMUL	RDX,RBP
	SHR	RDX,56
	MOV	BYTE [%1],DL
%endmacro

DCBlotColor4:
	TEST	RCX,RCX
	JZ	.done
	PUSH	RBX
	PUSH	RBP
	MOV	R11,0x0101010101010101
	MOV	RBP,0x0102040810204080
	MOV	RBX,RDX
	LEA	R8,[RDI+RCX]
	LEA	R9,[R8+RCX]
	LEA	R10,[R9+RCX]
.next:
	LODSQ
	MOV	RDX,[RBX]
	CMP	RAX,RDX
	JE	.advance
	MOV	QWORD [RBX],RAX
	GR_PACK_PLANE RDI
	SHR	RAX,1
	GR_PACK_PLANE R8
	SHR	RAX,1
	GR_PACK_PLANE R9
	SHR	RAX,1
	GR_PACK_PLANE R10
.advance:
	ADD	RBX,8
	INC	RDI
	INC	R8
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
%rep 8
	MOVZX	EAX,DIL
	MOV	R9,[RSI]
	MOV	R10,R9
	XOR	R10,RCX
	AND	R10,[R8+RAX*8]
	XOR	R9,R10
	MOV	[RSI],R9
	SHR	RDI,8
	ADD	RSI,RDX
%endrep
	RET

SECTION .note.GNU-stack noalloc noexec nowrite progbits
