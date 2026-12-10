BITS 64
SECTION .text
GLOBAL WeakMain:function
EXTERN WeakRun

WeakMain:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RSI
	PUSH	RDI
	PUSH	R10
	PUSH	R11
	AND	RSP,-16
	CLD
	CALL	WeakRun
	LEA	RSP,[RBP-32]
	POP	R11
	POP	R10
	POP	RDI
	POP	RSI
	POP	RBP
	RET

SECTION .note.GNU-stack noalloc noexec nowrite progbits
