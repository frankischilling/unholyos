BITS 64
SECTION .text

GLOBAL SndWavePhaseStep,SndWaveTrianglePhase,SndWaveNoiseY
SndWavePhaseStep:
  ; Adam/Snd/SndMath.HC keeps the divide on the x87 stack through the multiply.
  PUSH RDI
  PUSH RSI
  FLD QWORD [REL tau]
  FILD QWORD [RSP+8]
  FDIVP ST1,ST0
  FMUL QWORD [RSP]
  FSTP QWORD [RSP]
  POP RAX
  ADD RSP,8
  RET

SndWaveTrianglePhase:
  PUSH RDI
  FLD QWORD [RSP]
  FLDPI
  FSUBP ST1,ST0
  FSTP QWORD [RSP]
  POP RAX
  RET

; Keep a*RandI16/U16_MAX on the x87 stack until next_y is stored.
SndWaveNoiseY:
  PUSH RDI
  PUSH RSI
  FILD QWORD [RSP]
  FMUL QWORD [RSP+8]
  FIDIV DWORD [REL noise_divisor]
  FSTP QWORD [RSP]
  POP RAX
  ADD RSP,8
  RET

SECTION .rodata
ALIGN 8
tau: DQ 0x401921FB54442D18
noise_divisor: DD 65535

SECTION .note.GNU-stack noalloc noexec nowrite progbits
