BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL SndWaveASin:function (SndWaveASin.end-SndWaveASin)
GLOBAL SndWaveDescendingPhase:function (SndWaveDescendingPhase.end-SndWaveDescendingPhase)
GLOBAL SndWavePhaseStep:function (SndWavePhaseStep.end-SndWavePhaseStep)
GLOBAL SndWaveTrianglePhase:function (SndWaveTrianglePhase.end-SndWaveTrianglePhase)
GLOBAL SndWaveNoiseY:function (SndWaveNoiseY.end-SndWaveNoiseY)
GLOBAL SndWaveMixFrames:function (SndWaveMixFrames.end-SndWaveMixFrames)
EXTERN SndWaveNoise,SndWaveTurn
GLOBAL SndWaveNoiseI64:function (SndWaveNoiseI64.end-SndWaveNoiseI64)
GLOBAL SndWaveSineY:function (SndWaveSineY.end-SndWaveSineY)
GLOBAL SinPhaseContHC
EXTERN SinPhaseContCpp

HOLYC_CPP SinPhaseContHC,SinPhaseContCpp,4

GLOBAL SndWaveCtrlNewHC,SndWaveCtrlDelHC,SndWaveAddBufHC
EXTERN SndWaveCtrlNewCpp,SndWaveCtrlDelCpp,SndWaveAddBufCpp

HOLYC_CPP SndWaveCtrlNewHC,SndWaveCtrlNewCpp,4
HOLYC_CPP SndWaveCtrlDelHC,SndWaveCtrlDelCpp,1
HOLYC_CPP SndWaveAddBufHC,SndWaveAddBufCpp,8

%include "Adam/AMath.inc"
AMATH_INVERSE SndWaveASinHC,0
SndWaveASin:
  PUSH RDI
  CALL SndWaveASinHC
  RET
.end:

; SinPhaseCont subtracts ASin's binary64 result from the x87 value of pi.
SndWaveDescendingPhase:
  PUSH RDI
  FLDPI
  FSUB QWORD [RSP]
  FSTP QWORD [RSP]
  POP RAX
  RET
.end:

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
.end:

SndWaveTrianglePhase:
  PUSH RDI
  FLD QWORD [RSP]
  FLDPI
  FSUBP ST1,ST0
  FSTP QWORD [RSP]
  POP RAX
  RET
.end:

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
.end:

; The next buffer starts from amp*Sin(phase), rounded only after FMUL.
SndWaveSineY:
  PUSH RDI
  PUSH RSI
  FLD QWORD [RSP]
  FSIN
  FMUL QWORD [RSP+8]
  FSTP QWORD [RSP]
  POP RAX
  ADD RSP,8
  RET
.end:

; SndWaveAddBuf's inner loop. RDI=swc, RSI=buf, RDX=slots left, RCX=waveform.
; Keep the HolyC stores to phase, j and k between x87 expressions.
%define sample_bits QWORD [RDI+8]
%define channels QWORD [RDI+16]
%define last_y QWORD [RDI+48]
%define next_y QWORD [RDI+64]
%define j_val QWORD [RSP]
%define k_val QWORD [RSP+8]
%define product QWORD [RSP+16]
%define phase QWORD [RSP+24]
%define step QWORD [RSP+32]
%define amp QWORD [RSP+48]
%define a_val QWORD [RSP+56]
%define left QWORD [RSP+64]
%define right QWORD [RSP+72]

%macro WAVE_LIMITS 0
  MOV R9,0x401921FB54442D18  ; folded 2*pi
  MOV R10,0x400921FB54442D19 ; first binary64 above FLDPI
  MOV R11,0x7FF0000000000000 ; exclude negative values and NaNs
%endmacro

; The C++ helpers run with an empty expression stack and aligned RSP.
%macro WAVE_CALL 1
  PUSH RDI
  PUSH RSI
  PUSH RDX
  PUSH RCX
%ifidni %1,SndWaveTurn
  MOV RSI,[RSP+32+48] ; amp
  MOV RDX,R8
%else
  MOV RSI,R8
  MOV RDX,[RSP+32+32] ; step
  MOV RCX,[RSP+32+56] ; a
%endif
  CALL %1
  POP RCX
  POP RDX
  POP RSI
  POP RDI
  WAVE_LIMITS
%endmacro

; Use unaligned slot-width adds for both channels. The second channel
; reads sample_bits again after writing the first, as in SndMath.HC.
%macro WAVE_CHANNEL 1
  FILD j_val
  FMUL %1
  FISTTP k_val
  MOV RAX,k_val
  CMP sample_bits,16
  JE %%short
  CMP sample_bits,24
  JNE %%add
  XOR AL,AL
%%add:
  ADD [RSI],EAX
  ADD RSI,4
  JMP %%done
%%short:
  SHR EAX,16
  ADD [RSI],AX
  ADD RSI,2
%%done:
  DEC RDX
%endmacro

SndWaveMixFrames:
  PUSH R9
  PUSH R8
  SUB RSP,24
  WAVE_LIMITS
.frame:
  CMP RCX,1
  JE .square
  CMP RCX,2
  JE .sine
  CMP RCX,3
  JE .triangle
  CMP RCX,4
  JE .saw
  XOR EAX,EAX
  CMP RCX,5
  JNE .integer
  WAVE_CALL SndWaveNoise
.integer:
  MOV j_val,RAX
  JMP .channels
.square:
  FLD amp
  CMP R8,R10
  JB .sample
  CMP R8,R11
  JA .sample
  FCHS
  JMP .sample
.sine:
  FLD phase
  FSIN
  FMUL amp
  JMP .sample
.triangle:
  CMP R8,R10
  JB .interpolate
  CMP R8,R11
  JA .interpolate
  WAVE_CALL SndWaveTurn
  MOV phase,RAX
.interpolate:
  ; The first product spills to F64 while HolyC computes next_y*phase.
  FLDPI
  FSUB phase
  FMUL last_y
  FSTP product
  FLD next_y
  FMUL phase
  FADD product
  FLDPI
  FDIVP ST1,ST0
  JMP .sample
.saw:
  FLD phase
  FLDPI
  FSUBP ST1,ST0
  FMUL a_val
.sample:
  ; Compiler/BackFA.HC::ICFCvt converts the live x87 expression.
  FISTTP j_val
.channels:
  WAVE_CHANNEL left
  CMP channels,2
  JNE .advance
  WAVE_CHANNEL right
.advance:
  FLD phase
  FADD step
.store:
  FSTP phase
  MOV R8,phase
  CMP R8,R9
  JB .next
  CMP R8,R11
  JA .next
  FLD phase
  FSUB QWORD [REL tau]
  JMP .store
.next:
  TEST RDX,RDX
  JG .frame
  MOV RAX,R8
  ADD RSP,40
  RET
.end:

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
.end:

SECTION .rodata
ALIGN 8
tau: DQ 0x401921FB54442D18
noise_divisor: DD 65535

SECTION .note.GNU-stack noalloc noexec nowrite progbits
