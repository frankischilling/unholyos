%include "Kernel/KernelA.inc"

BITS 64
DEFAULT REL
GLOBAL EFI_DVD,EFI_DVD_END,EFI_ENTER

SECTION .rdata ALIGN=4096
EFI_DVD:
	INCBIN	EFI_ISO
EFI_DVD_END:
	; A relocated pointer gives older firmware a PE relocation directory.
	DQ	EFI_DVD

SECTION .text
; Microsoft x64 ABI. Copy the unmodified kernel and its native extension
; after ExitBootServices, then switch to the kernel's GDT and stack.
EFI_ENTER:
	CLI
	CLD
	MOV	RSI,RCX
	MOV	EDI,BOOT_RAM_BASE
	MOV	RCX,RDX
	REP MOVSB
	; ESI now points at the TOSB patch records in the retained EFI image.
	MOV	[ABS BOOT_RAM_BASE+44],ESI
	MOV	EDI,BOOT_RAM_BASE+SYS_RAM_BOOT_OFFSET+32
	MOV	RSI,R8
	MOV	ECX,4
	REP MOVSQ
	; CKernel.MEM_E820 and MEM_PHYSICAL_SPACE precede the GDT.
	MOV	EDI,BOOT_RAM_BASE+68
	MOV	RSI,R9
	MOV	ECX,121
	REP MOVSQ
	MOV	EDI,[RSI]
	MOV	EBP,[R9+8]
	MOV	ESI,[RSP+40]
	MOV	EBX,[RSP+48]
	MOV	ESP,BOOT_RAM_LIMIT
	LGDT	[ABS BOOT_RAM_BASE+1036]
	PUSH	GDT_CS32
	PUSH	BOOT_RAM_BASE+SYS_RAM_BOOT_OFFSET+64
	RETFQ
