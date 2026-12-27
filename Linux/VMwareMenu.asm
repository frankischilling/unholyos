; Private Workstation test floppy. Queue a menu choice with
; the BIOS and hand the original IDE master boot record control at 7C00.
BITS 16
ORG 0x600

	JMP	SHORT Start
	NOP
	DB	'UNHOLYOS'
	DW	512			; Bytes per sector
	DB	1
	DW	1
	DB	2
	DW	224
	DW	2880			; 80 cylinders, two heads, 18 sectors
	DB	0xF0
	DW	9
	DW	18,2
	DD	0,0

Start:
	CLI
	XOR	AX,AX
	MOV	SS,AX
	MOV	SP,0x7C00
	MOV	DS,AX
	MOV	ES,AX
	CLD
	MOV	SI,SP
	MOV	DI,0x600
	MOV	CX,256
	REP MOVSW
	JMP	0:MenuKey

MenuKey:
	STI
	MOV	DX,0x80
	MOV	BX,0x7C00
	MOV	AX,0x0201
	MOV	CX,1
	INT	0x13
	JC	Failed
	CMP	WORD [0x7DFE],0xAA55
	JNE	Failed
	MOV	AH,5
%ifdef VMWARE_MENU_SECOND
	MOV	CX,0x0332
%else
	MOV	CX,0x0231
%endif
	INT	0x16
	TEST	AL,AL
	JNZ	Failed
	MOV	DX,0x80
	JMP	0:0x7C00

Failed:
	MOV	AX,0x0E21
	MOV	BX,7
	INT	0x10
	CLI
	HLT
	JMP	Failed

	TIMES 510-($-$$) DB 0
	DW	0xAA55
	TIMES 1440*1024-($-$$) DB 0
