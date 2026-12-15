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
	MOV	EDI,BOOT_RAM_BASE+SYS_RAM_BOOT_OFFSET+32
	MOV	RSI,R8
	MOV	ECX,4
	REP MOVSQ
	MOV	ESI,[RSP+40]
	MOV	EBX,[RSP+48]
	MOV	EDI,R9D
	SHR	R9,32
	MOV	EBP,R9D
	MOV	ESP,BOOT_RAM_LIMIT
	LGDT	[ABS BOOT_RAM_BASE+1036]
	PUSH	GDT_CS32
	PUSH	BOOT_RAM_BASE+SYS_RAM_BOOT_OFFSET+64
	RETFQ
