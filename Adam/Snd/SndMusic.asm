BITS 64
SECTION .text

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
GLOBAL MusicAdvanceBeat:function (MusicAdvanceBeat.end-MusicAdvanceBeat)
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
.end:

; Play stores the tempo numerator, duration, and both note intervals.
GLOBAL MusicNoteTicks:function (MusicNoteTicks.end-MusicNoteTicks)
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
.end:

GLOBAL MusicNoteEnd:function (MusicNoteEnd.end-MusicNoteEnd)
GLOBAL MusicAddCorrection:function (MusicAddCorrection.end-MusicAddCorrection)

MusicNoteEnd:
  PUSH RDI
  PUSH RSI
  FILD QWORD [RSP+8]
  FADD QWORD [RSP]
  FISTTP QWORD [RSP+8]
  ADD RSP,8
  POP RAX
  RET
.end:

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
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
