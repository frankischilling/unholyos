GLOBAL QSortI64HC,QSort2aHC,QSort2bHC,QSortHC
EXTERN _MALLOC,_FREE

SECTION .text
BITS 64

; Keep one HolyC frame per partition, including the two recursive calls.
; The comparator can inspect the original argument slots or throw through
; the sort. R10 and R11 are preserved by HolyC callees.
%macro SORT_ENTER 1
	PUSH	RBP
	MOV	RBP,RSP
	SUB	RSP,%1
	PUSH	R9
	PUSH	R10
	PUSH	R11
	PUSH	R14
	PUSH	R15
	MOV	R10,[RBP+16]	; base
	MOV	RAX,[RBP+24]	; num
	MOV	R11,RAX		; use num to form the end pointer
	SHR	RAX,1
%endmacro

%macro SORT_LEAVE 1
	POP	R15
	POP	R14
	POP	R11
	POP	R10
	POP	R9
	MOV	RSP,RBP
	POP	RBP
	RET	%1*8
%endmacro

; As in Kernel/QSort.HC, visit the lower partition first. Both bounds
; must exclude the original count, even with a non-strict comparator.
%macro SORT_RECURSE 3
	CMP	RAX,1
	JLE	%%skip
	CMP	RAX,[RBP+24]
	JGE	%%skip
%if %2=5
	PUSH	R13
	PUSH	R14
	PUSH	R12
%else
	PUSH	R14
%endif
	PUSH	RAX
	PUSH	%3
	CALL	%1
%%skip:
%endmacro

; The callback sees the indirect target above its two arguments.
; R15 holds the pivot or its address.
%macro SORT_COMPARE 2
	; Refresh the HolyC indirect call slot, even when a callback wrote to it.
	MOV	[RSP],R14
	PUSH	R15
%ifidni %1,value
	PUSH	QWORD [%2]
%else
	PUSH	%2
%endif
	CALL	R14
	TEST	RAX,RAX
%endmacro

%macro SORT_WORDS 2
%ifidni %1,value
	CMP	QWORD [RSP+16],1
%else
	CMP	QWORD [RSP+16],0
%endif
	JLE	.empty
%ifidni %1,value
	SORT_ENTER 48
%else
	SORT_ENTER 40
%endif
	LEA	R11,[R10+R11*8]	; one past right
	MOV	R14,[RBP+32]
%ifidni %1,value
	MOV	R15,[R10+RAX*8]
%else
	MOV	RDX,[R10+RAX*8]
	LEA	R15,[RBP-32]
	MOV	[R15],RDX
%endif
	SUB	RSP,8			; callback target
	SUB	R10,8			; advance before comparing
.left:	ADD	R10,8
	SORT_COMPARE %1,R10
	JS	.left
.right:	SUB	R11,8
	SORT_COMPARE %1,R11
	JG	.right
	CMP	R10,R11
	JA	.done
	MOV	RAX,[R10]
	MOV	RDX,[R11]
	MOV	[R10],RDX
	MOV	[R11],RAX
	LEA	RAX,[R10+8]
	CMP	RAX,R11
	JB	.left
	MOV	R10,RAX
	SUB	R11,8
.done:
	ADD	RSP,8
	LEA	RAX,[R11+8]
	SUB	RAX,[RBP+16]
	SAR	RAX,3
	SORT_RECURSE %2,3,QWORD [RBP+16]
	MOV	RAX,[RBP+16]
	SUB	RAX,R10
	SAR	RAX,3
	ADD	RAX,[RBP+24]
	SORT_RECURSE %2,3,R10
	SORT_LEAVE 3
.empty:	RET	24
%endmacro

QSortI64HC:
	SORT_WORDS value,QSortI64HC

QSort2aHC:
	SORT_WORDS reference,QSort2aHC

; Above this width use the same string move as MemCpy.
%define SORT_BLOCK_LIMIT 192
%macro SORT_COPY 2
	MOV	RDI,%1
	MOV	RSI,%2
	MOV	RCX,R12
	REP MOVSB
%endmacro

; Keep both halves of tmp live across recursive calls. The first holds
; the saved right record, the second holds the pivot.
QSort2bHC:
	CMP	QWORD [RSP+16],0
	JLE	.empty
	CMP	QWORD [RSP+24],0
	JLE	.empty
	SORT_ENTER 24
	PUSH	RSI
	PUSH	RDI
	PUSH	R12
	PUSH	R13
	SUB	RSP,8			; callback target
	MOV	R12,[RBP+32]	; width
	MOV	R14,[RBP+40]
	MOV	R13,[RBP+48]	; tmp
	LEA	R15,[R13+R12]
	IMUL	R11,R12
	ADD	R11,R10
	IMUL	RAX,R12
	ADD	RAX,R10
	SUB	R10,R12			; advance both pointers before comparing
	CLD
	CMP	R12,4
	JA	.wide
	JB	.small
	MOV	EAX,[RAX]
	MOV	[R15],EAX
	JMP	.left
.small:	MOV	DL,[RAX]
	MOV	[R15],DL
	CMP	R12,1
	JE	.left
	MOV	DX,[RAX+R12-2]
	MOV	[R15+R12-2],DX
	JMP	.left
.wide:	CMP	R12,8
	JA	.wider
	MOV	EDX,[RAX]
	MOV	EAX,[RAX+R12-4]
	MOV	[R15],EDX
	MOV	[R15+R12-4],EAX
	JMP	.left
.wider:	CMP	R12,16
	JA	.copy
	MOV	RDX,[RAX]
	MOV	RAX,[RAX+R12-8]
	MOV	[R15],RDX
	MOV	[R15+R12-8],RAX
	JMP	.left
.copy:	CMP	R12,SORT_BLOCK_LIMIT
	JA	.large
	LEA	RDX,[R12-16]
	XOR	ECX,ECX
.copy_next:
	MOV	RSI,[RAX+RCX]
	MOV	RDI,[RAX+RCX+8]
	MOV	[R15+RCX],RSI
	MOV	[R15+RCX+8],RDI
	ADD	RCX,16
	CMP	RCX,RDX
	JB	.copy_next
	MOV	RSI,[RAX+RDX]
	MOV	RDI,[RAX+RDX+8]
	MOV	[R15+RDX],RSI
	MOV	[R15+RDX+8],RDI
	JMP	.left
.large:	SORT_COPY R15,RAX
.left:	ADD	R10,R12
	SORT_COMPARE record,R10
	JS	.left
.right:	SUB	R11,R12
	SORT_COMPARE record,R11
	JG	.right
	CMP	R10,R11
	JA	.done
	JE	.step
	CLD				; first MemCpy of the swap
	CMP	R12,4
	JA	.pair
	JB	.bytes
	MOV	EAX,[R11]
	MOV	[R13],EAX
	MOV	EDX,[R10]
	MOV	[R11],EDX
	MOV	[R10],EAX
	JMP	.step
.bytes:	MOV	AL,[R11]
	MOV	[R13],AL
	MOV	DL,[R10]
	CMP	R12,1
	JE	.first
	MOV	CX,[R11+R12-2]
	MOV	[R13+R12-2],CX
	MOV	R8W,[R10+R12-2]
	MOV	[R11+R12-2],R8W
	MOV	[R10+R12-2],CX
.first:	MOV	[R11],DL
	MOV	[R10],AL
	JMP	.step
.pair:	CMP	R12,8
	JA	.qwords
	MOV	EAX,[R11]
	MOV	EDX,[R11+R12-4]
	MOV	[R13],EAX
	MOV	[R13+R12-4],EDX
	MOV	ECX,[R10]
	MOV	R8D,[R10+R12-4]
	MOV	[R11],ECX
	MOV	[R11+R12-4],R8D
	MOV	[R10],EAX
	MOV	[R10+R12-4],EDX
	JMP	.step
.qwords:
	CMP	R12,16
	JA	.swap
	MOV	RAX,[R11]
	MOV	RDX,[R11+R12-8]
	MOV	[R13],RAX
	MOV	[R13+R12-8],RDX
	MOV	RCX,[R10]
	MOV	R8,[R10+R12-8]
	MOV	[R11],RCX
	MOV	[R11+R12-8],R8
	MOV	[R10],RAX
	MOV	[R10+R12-8],RDX
	JMP	.step
; Save the last sixteen bytes before swapping. They can overlap the
; last full group. Both copies still end at the record boundary.
.swap:	CMP	R12,SORT_BLOCK_LIMIT
	JA	.large_swap
	MOV	RAX,[R11+R12-16]
	MOV	RDX,[R11+R12-8]
	MOV	R8,[R10+R12-16]
	MOV	R9,[R10+R12-8]
	XOR	ECX,ECX
.swap_next:
%rep 2
	MOV	RSI,[R11+RCX]
	MOV	RDI,[R10+RCX]
	MOV	[R13+RCX],RSI
	MOV	[R11+RCX],RDI
	MOV	[R10+RCX],RSI
	ADD	RCX,8
%endrep
	LEA	RSI,[RCX+16]
	CMP	RSI,R12
	JB	.swap_next
	MOV	[R13+R12-16],RAX
	MOV	[R13+R12-8],RDX
	MOV	[R11+R12-16],R8
	MOV	[R11+R12-8],R9
	MOV	[R10+R12-16],RAX
	MOV	[R10+R12-8],RDX
.step:	LEA	RAX,[R10+R12]
	CMP	RAX,R11
	JB	.left
	MOV	R10,RAX
	SUB	R11,R12
.done:	ADD	RSP,8
	MOV	RAX,R11
	SUB	RAX,[RBP+16]
	CQO
	IDIV	R12
	INC	RAX
	SORT_RECURSE QSort2bHC,5,QWORD [RBP+16]
	MOV	RAX,[RBP+16]
	SUB	RAX,R10
	CQO
	IDIV	R12
	ADD	RAX,[RBP+24]
	SORT_RECURSE QSort2bHC,5,R10
	POP	R13
	POP	R12
	POP	RDI
	POP	RSI
	SORT_LEAVE 5
.empty:	RET	40
.large_swap:
	SORT_COPY R13,R11
	SORT_COPY R11,R10
	SORT_COPY R10,R13
	JMP	.step

; Keep the 48-byte local area of Kernel/QSort.HC between the public
; frame and both partitions. The scalar word path leaves DF alone.
QSortHC:
	MOV	RAX,[RSP+24]
	TEST	RAX,RAX
	JLE	.empty
	CMP	QWORD [RSP+16],1
	JLE	.empty
	PUSH	RBP
	MOV	RBP,RSP
	SUB	RSP,48
	CMP	RAX,8
	JNE	.records
	PUSH	QWORD [RBP+40]
	PUSH	QWORD [RBP+24]
	PUSH	QWORD [RBP+16]
	CALL	QSort2aHC
	JMP	.done
.records:
	ADD	RAX,RAX
	PUSH	0
	PUSH	RAX
	CALL	_MALLOC
	MOV	[RBP-8],RAX
	PUSH	RAX
	PUSH	QWORD [RBP+40]
	PUSH	QWORD [RBP+32]
	PUSH	QWORD [RBP+24]
	PUSH	QWORD [RBP+16]
	CALL	QSort2bHC
	PUSH	QWORD [RBP-8]
	CALL	_FREE
.done:	MOV	RSP,RBP
	POP	RBP
.empty:	RET	32

SECTION .note.GNU-stack noalloc noexec nowrite progbits
