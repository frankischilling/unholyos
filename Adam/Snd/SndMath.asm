BITS 64
%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN
SECTION .text

GLOBAL SndWaveASin,SndWaveDescendingPhase
GLOBAL SndWavePhaseStep,SndWaveTrianglePhase,SndWaveNoiseY
GLOBAL SndWaveScaleI64,SndWaveSineI64,SndWaveSawI64,SndWaveTriangleI64
GLOBAL SndWaveNoiseI64
GLOBAL SinPhaseContHC
EXTERN SinPhaseContCpp

HOLYC_CPP SinPhaseContHC,SinPhaseContCpp,4

%include "Adam/AMath.inc"
AMATH_INVERSE SndWaveASinHC,0
SndWaveASin:
  PUSH RDI
  CALL SndWaveASinHC
  RET

; SinPhaseCont subtracts ASin's binary64 result from the x87 value of pi.
SndWaveDescendingPhase:
  PUSH RDI
  FLDPI
  FSUB QWORD [RSP]
  FSTP QWORD [RSP]
  POP RAX
  RET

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

; BackFA.HC::ICFCvt converts the live x87 expression with FISTTP.
; Keep j and k separate so channel gain applies to an integer sample.
SndWaveScaleI64:
  PUSH RDI
  PUSH RSI
  FILD QWORD [RSP+8]
  FMUL QWORD [RSP]
  FISTTP QWORD [RSP]
  POP RAX
  ADD RSP,8
  RET

SndWaveSineI64:
  PUSH RDI
  PUSH RSI
  FLD QWORD [RSP]
  FSIN
  FMUL QWORD [RSP+8]
  FISTTP QWORD [RSP]
  POP RAX
  ADD RSP,8
  RET

SndWaveSawI64:
  PUSH RDI
  PUSH RSI
  FLD QWORD [RSP]
  FLDPI
  FSUBP ST1,ST0
  FMUL QWORD [RSP+8]
  FISTTP QWORD [RSP]
  POP RAX
  ADD RSP,8
  RET

; The first product spills to F64 while HolyC computes next_y*phase.
; Keep the second product, addition and division together on the x87 stack.
SndWaveTriangleI64:
  PUSH RDI
  PUSH RSI
  PUSH RDX
  FLDPI
  FSUB QWORD [RSP]
  FMUL QWORD [RSP+16]
  FSTP QWORD [RSP+16]
  FLD QWORD [RSP+8]
  FMUL QWORD [RSP]
  FADD QWORD [RSP+16]
  FLDPI
  FDIVP ST1,ST0
  FISTTP QWORD [RSP]
  POP RAX
  ADD RSP,16
  RET

; Use the phase within the current half-cycle for the next noise weight.
SndWaveNoiseI64:
  PUSH RDI
  PUSH RSI
  PUSH RDX
  TEST ECX,ECX
  JZ .second
  FLDPI
  FSUB QWORD [RSP]
  FMUL QWORD [RSP+16]
  FSTP QWORD [RSP+16]
  FLD QWORD [RSP]
  JMP .add
.second:
  FLD QWORD [REL tau]
  FSUB QWORD [RSP]
  FMUL QWORD [RSP+16]
  FSTP QWORD [RSP+16]
  FLD QWORD [RSP]
  FLDPI
  FSUBP ST1,ST0
.add:
  FMUL QWORD [RSP+8]
  FADD QWORD [RSP+16]
  FISTTP QWORD [RSP]
  POP RAX
  ADD RSP,16
  RET

SECTION .rodata
ALIGN 8
tau: DQ 0x401921FB54442D18
noise_divisor: DD 65535

SECTION .note.GNU-stack noalloc noexec nowrite progbits
