; x87 expression steps for Terry A. Davis's Adam/ASnd.HC.
; The reference stores the remainder before these steps and keeps the
; following arithmetic on the x87 stack until the result is stored.
BITS 64
SECTION .text

GLOBAL SndPhaseAddOne:function (SndPhaseAddOne.end-SndPhaseAddOne)
GLOBAL SndFullPhase:function (SndFullPhase.end-SndFullPhase)
GLOBAL SndOneMinusPhase:function (SndOneMinusPhase.end-SndOneMinusPhase)
GLOBAL SndMulDiv:function (SndMulDiv.end-SndMulDiv)

SndPhaseAddOne:
  PUSH RDI
  PUSH RSI
  FLD QWORD [RSP+8]
  FDIV QWORD [RSP]
  FLD1
  FADDP ST1,ST0
  FSTP QWORD [RSP+8]
  ADD RSP,8
  POP RAX
  RET
.end:

SndFullPhase:
  PUSH RDI
  PUSH RSI
  PUSH RDX
  PUSH RCX
  FLD QWORD [RSP+24]
  FDIV QWORD [RSP+16]
  FMUL QWORD [RSP+8]
  FADD QWORD [RSP]
  FSTP QWORD [RSP+24]
  ADD RSP,24
  POP RAX
  RET
.end:

SndOneMinusPhase:
  PUSH RDI
  PUSH RSI
  FLD QWORD [RSP+8]
  FDIV QWORD [RSP]
  FLD1
  FSUBRP ST1,ST0
  FSTP QWORD [RSP+8]
  ADD RSP,8
  POP RAX
  RET
.end:

; Tri, FullTri and MusicSetNoteLen keep the product on the x87 stack.
SndMulDiv:
  PUSH RDI
  PUSH RSI
  PUSH RDX
  FLD QWORD [RSP+8]
  FMUL QWORD [RSP+16]
  FDIV QWORD [RSP]
  FSTP QWORD [RSP+16]
  ADD RSP,16
  POP RAX
  RET
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
