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
	MOV	R10,[RBP+16]	; left
	MOV	RAX,[RBP+24]	; num
	MOV	R11,RAX
	DEC	R11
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
	LEA	R11,[R10+R11*8]	; right
	MOV	R14,[RBP+32]
%ifidni %1,value
	MOV	R15,[R10+RAX*8]
%else
	MOV	RDX,[R10+RAX*8]
	LEA	R15,[RBP-32]
	MOV	[R15],RDX
%endif
	SUB	RSP,8			; callback target
	JMP	.left
.next:	ADD	R10,8
.left:	SORT_COMPARE %1,R10
	JS	.next
	JMP	.right
.prev:	SUB	R11,8
.right:	SORT_COMPARE %1,R11
	JG	.prev
	CMP	R10,R11
	JA	.done
	MOV	RAX,[R10]
	MOV	RDX,[R11]
	MOV	[R10],RDX
	MOV	[R11],RAX
	ADD	R10,8
	SUB	R11,8
	CMP	R10,R11
	JBE	.left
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

; Reuse both halves of tmp across the recursive calls. For widths 5 to 8
; use the first and last dwords. For 9 to 16 use the first and last qwords.
; Load both ends before storing so overlapping bytes agree.
%macro SORT_COPY 2
	MOV	RDI,%1
	MOV	RSI,%2
	MOV	RCX,R12
	REP MOVSB
%endmacro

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
	CLD
	CMP	R12,4
	JA	.wide
	JB	.copy
	MOV	EAX,[RAX]
	MOV	[R15],EAX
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
.copy:	SORT_COPY R15,RAX
	JMP	.left
.next:	ADD	R10,R12
.left:	SORT_COMPARE record,R10
	JS	.next
	JMP	.right
.prev:	SUB	R11,R12
.right:	SORT_COMPARE record,R11
	JG	.prev
	CMP	R10,R11
	JA	.done
	JE	.step
	CLD				; first MemCpy of the swap
	CMP	R12,4
	JA	.pair
	JB	.swap
	MOV	EAX,[R11]
	MOV	[R13],EAX
	MOV	EDX,[R10]
	MOV	[R11],EDX
	MOV	[R10],EAX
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
.swap:	SORT_COPY R13,R11
	SORT_COPY R11,R10
	SORT_COPY R10,R13
.step:	ADD	R10,R12
	SUB	R11,R12
	CMP	R10,R11
	JBE	.left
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
	CLD
.done:	MOV	RSP,RBP
	POP	RBP
.empty:	RET	32

SECTION .note.GNU-stack noalloc noexec nowrite progbits
