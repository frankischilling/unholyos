; x87 expression steps for Terry A. Davis's Adam/ASnd.HC.
; The reference stores the remainder before these steps and keeps the
; following arithmetic on the x87 stack until the result is stored.
BITS 64
SECTION .text

GLOBAL SndPhaseAddOne,SndFullPhase,SndOneMinusPhase,SndScaleRem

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

SndScaleRem:
  PUSH RDI
  PUSH RSI
  PUSH RDX
  FLD QWORD [RSP]
  FMUL QWORD [RSP+16]
  FDIV QWORD [RSP+8]
  FSTP QWORD [RSP+16]
  ADD RSP,16
  POP RAX
  RET

%define CMusicGlbls_tM_correction 80
EXTERN cnts,music,MusicJiffyRate
GLOBAL tMHC,tMCpp

; Both callers pass no arguments and receive the F64 bits in RAX.
tMHC:
tMCpp:
  FILD QWORD [REL cnts]
  FADD QWORD [REL music+CMusicGlbls_tM_correction]
  SUB RSP,8
  FDIV QWORD [REL MusicJiffyRate]
  FSTP QWORD [RSP]
  POP RAX
  RET

; Beat stores the accumulated value after the subtraction and multiply.
GLOBAL MusicAdvanceBeat
MusicAdvanceBeat:
  PUSH RDI
  PUSH RSI
  PUSH RDX
  PUSH RCX
  FLD QWORD [RSP+16]
  FSUB QWORD [RSP+8]
  FMUL QWORD [RSP]
  FADD QWORD [RSP+24]
  FSTP QWORD [RSP+24]
  ADD RSP,24
  POP RAX
  RET

; Play stores the tempo numerator, duration, and both note intervals.
GLOBAL MusicNoteTicks
MusicNoteTicks:
  PUSH RDI
  PUSH RSI
  PUSH RDX
  PUSH RCX
  FILD QWORD [RSP]
  FMUL QWORD [RSP+24]
  FSTP QWORD [RSP]
  FLD QWORD [RSP]
  FDIV QWORD [RSP+16]
  FSTP QWORD [RSP]
  FLD QWORD [RSP]
  FMUL QWORD [RSP+8]
  FSTP QWORD [R8]
  FLD1
  FSUB QWORD [RSP+8]
  FMUL QWORD [RSP]
  FSTP QWORD [R8+8]
  ADD RSP,32
  RET

GLOBAL MusicNoteEnd,MusicAddCorrection

MusicNoteEnd:
  PUSH RDI
  PUSH RSI
  FILD QWORD [RSP+8]
  FADD QWORD [RSP]
  FISTTP QWORD [RSP+8]
  ADD RSP,8
  POP RAX
  RET

MusicAddCorrection:
  PUSH RDI
  PUSH RSI
  SUB RSP,8
  FLD QWORD [RSP+8]
  FISTTP QWORD [RSP]
  FILD QWORD [RSP]
  FSUBR QWORD [RSP+8]
  FADD QWORD [RSP+16]
  FSTP QWORD [RSP+16]
  ADD RSP,16
  POP RAX
  RET

; (1-t)*ona1+t*ona2, truncated to an I64 like the HolyC assignment.
GLOBAL SoundEffectSweepOna
SoundEffectSweepOna:
  SUB RSP,32
  MOV [RSP],RDI
  MOV [RSP+8],RSI
  MOV [RSP+16],RDX
  FLD1
  FSUB QWORD [RSP]
  FILD QWORD [RSP+8]
  FMULP ST1,ST0
  FLD QWORD [RSP]
  FILD QWORD [RSP+16]
  FMULP ST1,ST0
  FADDP ST1,ST0
  FNSTCW WORD [RSP+24]
  MOV AX,[RSP+24]
  OR AX,0x0C00
  MOV [RSP+26],AX
  FLDCW WORD [RSP+26]
  FISTP QWORD [RSP]
  FLDCW WORD [RSP+24]
  MOV RAX,[RSP]
  ADD RSP,32
  RET

SECTION .note.GNU-stack noalloc noexec nowrite progbits
