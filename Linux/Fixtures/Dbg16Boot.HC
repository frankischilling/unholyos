// The El Torito BIOS loads this code at 0000:7C00. The addresses in
// Terry A. Davis's Dbg16.HC are offsets from the start of the asm block.
asm {
USE16
ORG 0x7C00;
	CLI
	XOR	AX,AX
	MOV	SS,AX
	MOV	SP,0x7C00
	STI
	MOV	AX,3
	INT	0x10
	MOV	AX,0x7C0
	MOV	DS,AX
	CLD
	CALL	U16 DBG16_INIT
	MOV	SI,DBG16_MSG
	CALL	U16 DBG16_PUTS

// Keep a copy of the VGA cells in conventional RAM for VMware.
	CLI
	MOV	AX,0xB800
	MOV	DS,AX
	XOR	AX,AX
	MOV	ES,AX
	XOR	SI,SI
	MOV	DI,0x500
	MOV	CX,11
	CLD
	REP_MOVSW
@@Done:	HLT
	JMP	@@Done
DBG16_MSG:	DU8 "Dbg16 ready",13,10,0;

#include "B:/Dbg16.HC"
}
