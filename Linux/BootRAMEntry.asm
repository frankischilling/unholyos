; The replacement kernel must enter through its own CRAMBoot.entry.
; Trap a jump to the old CORE0_32BIT_INIT before the replacement can boot.
SECTION .boot32 progbits alloc exec nowrite align=16
BITS 32
	TIMES 16 INT3

SECTION .note.GNU-stack noalloc noexec nowrite progbits
