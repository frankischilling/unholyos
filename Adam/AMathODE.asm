%include "Kernel/KernelA.inc"

%ifdef ODE_KERNEL
GLOBAL LowPass1HC, LowPass1Cpp
EXTERN _EXP
%else
GLOBAL ODENewHC, ODEPauseHC, ODEDelHC, ODESizeHC, ODERenumHC
GLOBAL MassFindHC, SpringFindHC, MassOrSpringFindHC, MassFindNumHC, ODERstInactiveHC
GLOBAL ODEMPTaskHC, ODEsUpdateHC
GLOBAL ODECallDerivativeHC, ODEOneStepHC, ODERK4OneStepHC, ODERK5OneStepHC
GLOBAL ODERstPtrsHC, ODESetMassesPtrsHC, ODEState2InternalHC, ODEInternal2StateHC
GLOBAL ODECalcSpringsHC, ODECalcDragHC, ODEApplyAccelerationLimitHC
GLOBAL ODEMPWakeHC, ODEMPSleepHC, ODECallMPDerivativeHC, ODECashKarpHC
EXTERN SYS_POW
EXTERN ODENewCpp, ODEPauseCpp, ODEDelCpp, ODESizeCpp, ODERenumCpp
EXTERN MassFindCpp, SpringFindCpp, MassOrSpringFindCpp, MassFindNumCpp, ODERstInactiveCpp
EXTERN ODEMPTaskCpp, ODEsUpdateCpp
EXTERN ODECallDerivativeCpp, ClampCpp, ODERK5Shrink, ODESafety, ODEPgrow, ODEErrCon
EXTERN ODERstPtrs, ODESetMassesPtrs, ODEState2InternalCpp, ODEInternal2State
EXTERN ODECalcSprings, ODECalcDrag, ODEApplyAccelerationLimit
EXTERN ODEMPWakeCpp, ODEMPSleep, ODECallMPDerivative
EXTERN ODECashKarp, ODEKarpB2, ODEKarpB3, ODEKarpB4, ODEKarpB5, ODEKarpB6
%endif

SECTION .text
BITS 64

%ifdef ODE_KERNEL
; The display and sound code call this filter directly.
; The stock compiler rounds y0*dt to F64 before adding the x87 y*(1-dt).
LowPass1HC:
  PUSH RBP
  MOV RBP,RSP
  SUB RSP,8
  FLD QWORD [RBP+16]
  FCHS
  FSTP QWORD [RSP]
  FLD QWORD [RSP]
  FMUL QWORD [RBP+40]
  FSTP QWORD [RSP]
  CALL _EXP
  MOV [RBP+40],RAX
  SUB RSP,8
  FLD QWORD [RBP+24]
  FMUL QWORD [RBP+40]
  FSTP QWORD [RSP]
  FLD1
  FSUB QWORD [RBP+40]
  FMUL QWORD [RBP+32]
  FADD QWORD [RSP]
  FSTP QWORD [RSP]
  POP RAX
  POP RBP
  RET 32

LowPass1Cpp:
  PUSH RCX
  PUSH RDX
  PUSH RSI
  PUSH RDI
  CALL LowPass1HC
  RET

%else
GLOBAL ODEPower:function (ODEPower.end-ODEPower)
ODEPower:
  MOV RDX,RDI
  MOV RAX,RSI
  JMP SYS_POW
.end:

HOLYC_CPP ODERstPtrsHC,ODERstPtrs,1
HOLYC_COMMAND ODENewHC,ODENewCpp,3,0,HC_CALL_USER
HOLYC_CPP ODEPauseHC,ODEPauseCpp,2,1
HOLYC_COMMAND ODEDelHC,ODEDelCpp,1,0,HC_CALL_USER
HOLYC_CPP ODESizeHC,ODESizeCpp,1
HOLYC_CPP ODESetMassesPtrsHC,ODESetMassesPtrs,3
HOLYC_COMMAND ODEState2InternalHC,ODEState2InternalCpp,1,0,HC_CALL_USER
HOLYC_CPP ODEInternal2StateHC,ODEInternal2State,1
HOLYC_CPP ODERenumHC,ODERenumCpp,1

; The reference stores the running distance after each axis. Subtraction,
; squaring and the spring midpoint calculation use the x87 register value.
; RDI is the queue head, RSI/RDX/RCX hold x/y/z and R8 points to best_dd.
%macro ODE_NEAREST 1
  PUSH RCX
  PUSH RDX
  PUSH RSI
  SUB RSP,8
  XOR EAX,EAX
  MOV R9,[RDI]
  CMP R9,RDI
  JE .done
.next:
%if %1
  MOV R10,[R9+16]
  MOV R11,[R9+24]
%endif
%assign axis 0
%rep 3
%if %1
  FLD QWORD [R10+56+axis]
  FADD QWORD [R11+56+axis]
  FDIV QWORD [REL .two]
%else
  FLD QWORD [R9+56+axis]
%endif
  FSUB QWORD [RSP+8+axis]
  FMUL ST0,ST0
%if axis
  FADD QWORD [RSP]
%endif
  FSTP QWORD [RSP]
%assign axis axis+8
%endrep
%undef axis
  FLD QWORD [RSP]
  FLD QWORD [R8]
  FCOMIP ST0,ST1
  FSTP ST0
  JBE .skip
  MOV RCX,[RSP]
  MOV [R8],RCX
  MOV RAX,R9
.skip:
  MOV R9,[R9]
  CMP R9,RDI
  JNE .next
.done:
  ADD RSP,32
  RET
%if %1
ALIGN 8
.two: DQ 2.0
%endif
%endmacro

GLOBAL ODEMassFind:function (ODEMassFind.end-ODEMassFind)
GLOBAL ODESpringFind:function (ODESpringFind.end-ODESpringFind)
ODEMassFind:
  ODE_NEAREST 0
.end:

ODESpringFind:
  ODE_NEAREST 1
.end:

HOLYC_CPP MassFindHC,MassFindCpp,4
HOLYC_CPP SpringFindHC,SpringFindCpp,4
HOLYC_CPP MassOrSpringFindHC,MassOrSpringFindCpp,6
HOLYC_CPP MassFindNumHC,MassFindNumCpp,2
HOLYC_CPP ODERstInactiveHC,ODERstInactiveCpp,1
HOLYC_CPP ODECalcSpringsHC,ODECalcSprings,1
HOLYC_CPP ODECalcDragHC,ODECalcDrag,1
HOLYC_CPP ODEApplyAccelerationLimitHC,ODEApplyAccelerationLimit,1

; ODECalcSprings rounds displacement, force and scale separately.
; RDI is the spring, RSI holds distance bits and RDX receives the scale.
GLOBAL ODESpringForce:function (ODESpringForce.end-ODESpringForce)
ODESpringForce:
  PUSH RSI
  FLD QWORD [RSP]
  FSUB QWORD [RDI+72]
  FSTP QWORD [RDI+40]
  FLD QWORD [RDI+40]
  FMUL QWORD [RDI+64]
  FSTP QWORD [RDI+32]
  FLDZ
  FLD QWORD [RDI+32]
  FCOMIP ST0,ST1
  FSTP ST0
  JA .tension
  ; OptFixupBinaryOp1 tests the stored sign for f<0, including -0.0.
  BT QWORD [RDI+32],63
  JNC .distance
  TEST BYTE [RDI+48],2
  JZ .distance
  JMP .zero
.tension:
  TEST BYTE [RDI+48],4
  JZ .distance
.zero:
  MOV QWORD [RDI+32],0
.distance:
  XOR EAX,EAX
  FLDZ
  FLD QWORD [RSP]
  FCOMIP ST0,ST1
  FSTP ST0
  JBE .done
  FLD QWORD [RDI+32]
  FDIV QWORD [RSP]
  FSTP QWORD [RDX]
  INC EAX
.done:
  POP RSI
  RET
.end:

; ODECalcDrag stores d after each compound assignment. The square root
; feeds the first multiply directly. The caller skips zero-speed masses.
GLOBAL ODEDragFactor:function (ODEDragFactor.end-ODEDragFactor)
ODEDragFactor:
  PUSH R8
  PUSH RDI
  PUSH RSI
  PUSH RDX
  PUSH RCX
  TEST RSI,RSI
  JZ .cubic
  FLD QWORD [RSP]
  FSQRT
  FMUL QWORD [RSP+16]
  FADD QWORD [RSP+24]
  FSTP QWORD [RSP+24]
.cubic:
  TEST RDX,RDX
  JZ .done
  FLD QWORD [RSP]
  FMUL QWORD [RSP+8]
  FADD QWORD [RSP+24]
  FSTP QWORD [RSP+24]
.done:
  FLD QWORD [RSP+24]
  FMUL QWORD [RSP+32]
  FSTP QWORD [RSP+32]
  ADD RSP,32
  POP RAX
  RET
.end:

HOLYC_COMMAND ODEMPTaskHC,ODEMPTaskCpp,1,0,HC_CALL_USER
HOLYC_COMMAND ODEMPWakeHC,ODEMPWakeCpp,1,0,HC_CALL_USER
HOLYC_COMMAND ODEMPSleepHC,ODEMPSleep,1,0,HC_CALL_USER
HOLYC_CPP ODECallMPDerivativeHC,ODECallMPDerivative,4
%define CMathODE_flags            16
%define CMathODE_n_internal       32
%define CMathODE_t               112
%define CMathODE_h               128
%define CMathODE_state_internal  192
%define CMathODE_DstateDt        200
%define CMathODE_tmp0            224
%define CMathODE_tmp1            232
%define CMathODE_tmp2            240
%define CMathODE_tmp3            248
%define CMathODE_derive          304
%define CMathODE_mp_derive       312

; With no masses or workers, pass the four arguments straight to the hook.
%macro ODE_DERIVE 0
  MOV RAX,[RSP+8]
  TEST BYTE [RAX+CMathODE_flags],1
  JNZ %%full
  CMP QWORD [RAX+CMathODE_mp_derive],0
  JNE %%full
  MOV RAX,[RAX+CMathODE_derive]
  TEST RAX,RAX
  JZ %%done
  PUSH RBP
  MOV RBP,RSP
  PUSH QWORD [RBP+40]
  PUSH QWORD [RBP+32]
  PUSH QWORD [RBP+24]
  PUSH QWORD [RBP+16]
  CALL RAX
  POP RBP
%%done:
  RET 32
%%full:
%endmacro
HOLYC_COMMAND ODECallDerivativeHC,ODECallDerivativeCpp,4,0,HC_CALL_USER|HC_CALL_CHECK,ODE_DERIVE

; The callback can change the time, step, pointers or length.
; Reload them after the call. Keep h*slope in ST0 through the addition.
ODEOneStepHC:
  PUSH RBP
  MOV RBP,RSP
  MOV RAX,[RBP+16]
  PUSH QWORD [RAX+CMathODE_DstateDt]
  PUSH QWORD [RAX+CMathODE_state_internal]
  PUSH QWORD [RAX+CMathODE_t]
  PUSH RAX
  CALL ODECallDerivativeHC
  MOV RAX,[RBP+16]
  MOV RCX,[RAX+CMathODE_n_internal]
  TEST RCX,RCX
  JLE .time
  MOV RDX,[RAX+CMathODE_state_internal]
  PUSH RBX
  MOV RBX,[RAX+CMathODE_DstateDt]
.next:
  FLD QWORD [RAX+CMathODE_h]
  FMUL QWORD [RBX]
  FADD QWORD [RDX]
  FSTP QWORD [RDX]
  ADD RBX,8
  ADD RDX,8
  DEC RCX
  JNZ .next
  POP RBX
.time:
  FLD QWORD [RAX+CMathODE_h]
  FADD QWORD [RAX+CMathODE_t]
  FSTP QWORD [RAX+CMathODE_t]
  POP RBP
  RET 8

; SysV arguments are n, destination, state, step and slope. The product
; stays on the x87 stack through the addition, even for an in-place step.
GLOBAL ODEAddScaled:function (ODEAddScaled.end-ODEAddScaled)
GLOBAL ODERK4Middle:function (ODERK4Middle.end-ODERK4Middle)
GLOBAL ODERK4Finish:function (ODERK4Finish.end-ODERK4Finish)
%macro ODE_SCALE 2
%1:
  TEST RDI,RDI
  JLE %%done
  PUSH RCX
  XOR EAX,EAX
%%next:
  FLD QWORD [RSP]
  FMUL QWORD [R8+RAX*8]
  FADD QWORD [RDX+RAX*8]
  FSTP QWORD [RSI+RAX*8]
%if %2
  FLD QWORD [R9+RAX*8]
  FADD QWORD [R8+RAX*8]
  FSTP QWORD [R8+RAX*8]
%endif
  INC RAX
  CMP RAX,RDI
  JL %%next
  POP RCX
%%done:
  RET
.end:
%endmacro
ODE_SCALE ODEAddScaled,0
ODE_SCALE ODERK4Middle,1

; n, state, h6, DstateDt, dyt, dym. Only the first sum spills to F64.
ODERK4Finish:
  TEST RDI,RDI
  JLE .done
  PUSH RDX
  PUSH RAX
  XOR EAX,EAX
.next:
  FLD QWORD [RCX+RAX*8]
  FADD QWORD [R8+RAX*8]
  FSTP QWORD [RSP]
  FLD QWORD [R9+RAX*8]
  FADD ST0,ST0
  FADD QWORD [RSP]
  FMUL QWORD [RSP+8]
  FADD QWORD [RSI+RAX*8]
  FSTP QWORD [RSI+RAX*8]
  INC RAX
  CMP RAX,RDI
  JL .next
  ADD RSP,16
.done:
  RET
.end:

; ODERK4OneStep takes a snapshot of n and tmp0..tmp3. The first call
; writes DstateDt in the record, but the first and last sums use tmp3.
%define RK4_N         RBP-48
%define RK4_DYM       RBP-56
%define RK4_DYT       RBP-64
%define RK4_YT        RBP-72
%define RK4_DSTATE    RBP-80
%define RK4_STEP      RBP-88
%define RK4_H6        RBP-96
%define RK4_XH        RBP-104

%macro RK4_SLOPE 3
  PUSH QWORD %3
  PUSH QWORD %2
  PUSH QWORD %1
  PUSH RAX
  CALL ODECallDerivativeHC
  MOV RAX,[RBP+16]
%endmacro

%macro RK4_SCALE 2
  MOV RDI,[RK4_N]
  MOV RSI,[RK4_YT]
  MOV RDX,[RAX+CMathODE_state_internal]
  MOV RCX,[RK4_STEP]
  MOV R8,[%1]
  CALL %2
  MOV RAX,[RBP+16]
%endmacro

ODERK4OneStepHC:
  HC_FRAME_ENTER
  MOV RAX,[RBP+16]
  PUSH QWORD [RAX+CMathODE_n_internal]
  PUSH QWORD [RAX+CMathODE_tmp0]
  PUSH QWORD [RAX+CMathODE_tmp1]
  PUSH QWORD [RAX+CMathODE_tmp2]
  PUSH QWORD [RAX+CMathODE_tmp3]
  PUSH RAX
  FLD QWORD [RAX+CMathODE_h]
  FMUL QWORD [REL .half]
  FSTP QWORD [RSP]
  PUSH 6
  FLD QWORD [RAX+CMathODE_h]
  FIDIV DWORD [RSP]
  FSTP QWORD [RSP]
  PUSH RAX
  FLD QWORD [RAX+CMathODE_t]
  FADD QWORD [RK4_STEP]
  FSTP QWORD [RSP]

  RK4_SLOPE [RAX+CMathODE_t],[RAX+CMathODE_state_internal],[RAX+CMathODE_DstateDt]
  RK4_SCALE RK4_DSTATE,ODEAddScaled
  RK4_SLOPE [RK4_XH],[RK4_YT],[RK4_DYT]
  RK4_SCALE RK4_DYT,ODEAddScaled
  RK4_SLOPE [RK4_XH],[RK4_YT],[RK4_DYM]
  MOV RCX,[RAX+CMathODE_h]
  MOV [RK4_STEP],RCX
  MOV R9,[RK4_DYT]
  RK4_SCALE RK4_DYM,ODERK4Middle

  FLD QWORD [RAX+CMathODE_h]
  FADD QWORD [RAX+CMathODE_t]
  FSTP QWORD [RAX+CMathODE_t]
  RK4_SLOPE [RAX+CMathODE_t],[RK4_YT],[RK4_DYT]
  MOV RDI,[RK4_N]
  MOV RSI,[RAX+CMathODE_state_internal]
  MOV RDX,[RK4_H6]
  MOV RCX,[RK4_DSTATE]
  MOV R8,[RK4_DYT]
  MOV R9,[RK4_DYM]
  CALL ODERK4Finish
  HC_FRAME_LEAVE
  RET 8
.half: DQ 0.5

GLOBAL ODEKarp3:function (ODEKarp3.end-ODEKarp3)
GLOBAL ODEKarp4:function (ODEKarp4.end-ODEKarp4)
GLOBAL ODEKarp6:function (ODEKarp6.end-ODEKarp6)
GLOBAL ODEKarpErr:function (ODEKarpErr.end-ODEKarpErr)
GLOBAL ODEStageTime:function (ODEStageTime.end-ODEStageTime)
GLOBAL ODEKarp5:function (ODEKarp5.end-ODEKarp5)
GLOBAL ODEKarpOut:function (ODEKarpOut.end-ODEKarpOut)
ODEStageTime:
  PUSH RDI
  PUSH RSI
  PUSH RDX
  FLD QWORD [RSP+8]
  FMUL QWORD [RSP]
  FADD QWORD [RSP+16]
  FSTP QWORD [RSP]
  POP RAX
  ADD RSP,16
  RET
.end:

; n, destination, state, h, slopes, coefficients. Each partial sum in
; ODECashKarp rounds to F64 except the last, which continues through
; multiplication by h and (except for the error estimate) addition of state.
; Arguments after the state flag select the original slopes in sum order.
%macro ODE_KARP 4-7
%1:
  TEST RDI,RDI
  JLE %%done
  PUSH RBX
  PUSH RBP
  PUSH RCX
  PUSH RAX
  MOV R10,[R8+%3*8]
  MOV R11,[R8+%4*8]
%if %0 >= 5
  MOV RCX,[R8+%5*8]
%endif
%if %0 >= 6
  MOV RBX,[R8+%6*8]
%endif
%if %0 >= 7
  MOV RBP,[R8+%7*8]
%endif
  XOR EAX,EAX
%%next:
  FLD QWORD [R9]
  FMUL QWORD [R10+RAX*8]
%assign i 1
%rep %0-3
  FSTP QWORD [RSP]
  FLD QWORD [R9+i*8]
%if i == 1
  FMUL QWORD [R11+RAX*8]
%elif i == 2
  FMUL QWORD [RCX+RAX*8]
%elif i == 3
  FMUL QWORD [RBX+RAX*8]
%else
  FMUL QWORD [RBP+RAX*8]
%endif
  FADD QWORD [RSP]
%assign i i+1
%endrep
%undef i
  FMUL QWORD [RSP+8]
%if %2
  FADD QWORD [RDX+RAX*8]
%endif
  FSTP QWORD [RSI+RAX*8]
  INC RAX
  CMP RAX,RDI
  JL %%next
  ADD RSP,16
  POP RBP
  POP RBX
%%done:
  RET
.end:
%endmacro
ODE_KARP ODEKarp3,1,0,1
ODE_KARP ODEKarp4,1,0,1,2
ODE_KARP ODEKarp5,1,0,1,2,3
ODE_KARP ODEKarp6,1,0,1,2,3,4
ODE_KARP ODEKarpOut,1,0,2,3,5
ODE_KARP ODEKarpErr,0,0,2,3,4,5

GLOBAL ODEMaxError:function (ODEMaxError.end-ODEMaxError)
GLOBAL ODEGrow:function (ODEGrow.end-ODEGrow)
ODEMaxError:
  PUSH RCX
  PUSH RAX
  FLDZ
  XOR EAX,EAX
  TEST RDI,RDI
  JLE .done
.next:
  FLD QWORD [RSI+RAX*8]
  FDIV QWORD [RDX+RAX*8]
  FABS
  ; Round tmp to F64 before comparing. Keep errmax on the x87 stack.
  FSTP QWORD [RSP]
  FLD QWORD [RSP]
  FXCH ST1
  FCOMI ST0,ST1
  FCMOVB ST0,ST1
  FSTP ST1
  INC RAX
  CMP RAX,RDI
  JL .next
.done:
  FDIV QWORD [RSP+8]
  FSTP QWORD [RSP]
  POP RAX
  POP RCX
  RET
.end:

ODEGrow:
  PUSH RDI
  PUSH RSI
  PUSH RDX
  FLD QWORD [RSP+8]
  FMUL QWORD [RSP]
  FMUL QWORD [RSP+16]
  FSTP QWORD [RSP]
  POP RAX
  ADD RSP,16
  RET
.end:

; COdeKarp holds the same buffers and step size through all five calls.
; Reload ode->t for each slope and round t+a*h in its argument slot.
%define CK_ODE       0
%define CK_N         8
%define CK_H         16
%define CK_STATE     24
%define CK_TEMP      32
%define CK_SLOPES    40

%macro CK_STAGE 1
  MOV RDI,[RBX+CK_N]
  MOV RSI,[RBX+CK_TEMP]
  MOV RDX,[RBX+CK_STATE]
%if %1=2
  PUSH RCX
  FLD QWORD [REL ODEKarpB2+8]
  FMUL QWORD [RBX+CK_H]
  FSTP QWORD [RSP]
  POP RCX
  MOV R8,[RBX+CK_SLOPES]
  CALL ODEAddScaled
%else
  MOV RCX,[RBX+CK_H]
  LEA R8,[RBX+CK_SLOPES]
  LEA R9,[REL ODEKarpB%1+8]
  CALL ODEKarp%1
%endif
  MOV RAX,[RBX+CK_ODE]
  PUSH QWORD [RBX+CK_SLOPES+(%1-1)*8]
  PUSH QWORD [RBX+CK_TEMP]
  PUSH RAX
  FLD QWORD [REL ODEKarpB%1]
  FMUL QWORD [RBX+CK_H]
  FADD QWORD [RAX+CMathODE_t]
  FSTP QWORD [RSP]
  PUSH RAX
  CALL ODECallDerivativeHC
%if %1<6
  MOV RBX,[RSP]
%endif
%endmacro

HOLYC_COMMAND ODECashKarpHC,ODECashKarp,1,0,HC_CALL_USER,ODEKarpStages
ODEKarpStages.execute:
  HC_INVOKE_SAVE_REGS HC_CALL_USER
  PUSH RDI
  MOV RBX,RDI
  CK_STAGE 2
  CK_STAGE 3
  CK_STAGE 4
  CK_STAGE 5
  CK_STAGE 6
  POP RDI
  CLD
  POP R15
  POP R14
  POP R13
  POP R12
  POP RBX
  POP RBP
  RET

%define CMathODE_h_min              136
%define CMathODE_h_max              144
%define CMathODE_tolerance_internal  168
%define CMathODE_state_scale         208
%define CMathODE_tmp6                272
%define CMathODE_tmp7                280
%define RK5_OUT     RBP-48
%define RK5_ERR     RBP-56
%define RK5_MAX     RBP-64

; Keep tmpstate and stateerr across retries. The derivative may replace
; the other fields, including the limits for the next step.
ODERK5OneStepHC:
  HC_FRAME_ENTER
  MOV RAX,[RBP+16]
  PUSH QWORD [RAX+CMathODE_tmp6]
  PUSH QWORD [RAX+CMathODE_tmp7]
  PUSH RAX
  AND RSP,-16
.retry:
  MOV RDI,[RAX+CMathODE_h]
  MOV RSI,[RAX+CMathODE_h_min]
  MOV RDX,[RAX+CMathODE_h_max]
  CALL ClampCpp
  MOV RCX,[RBP+16]
  MOV [RCX+CMathODE_h],RAX
  PUSH RCX
  CALL ODECashKarpHC

  MOV RAX,[RBP+16]
  MOV RDI,[RAX+CMathODE_n_internal]
  MOV RSI,[RK5_ERR]
  MOV RDX,[RAX+CMathODE_state_scale]
  MOV RCX,[RAX+CMathODE_tolerance_internal]
  CALL ODEMaxError
  MOV [RK5_MAX],RAX
  MOV RAX,[RBP+16]
  FLD QWORD [RK5_MAX]
  FLD1
  FCOMIP ST0,ST1
  FSTP ST0
  JAE .accept
  MOV RDX,[RAX+CMathODE_h]
  CMP RDX,[RAX+CMathODE_h_min]
  JE .accept
  MOV RDI,RAX
  MOV RSI,[RK5_MAX]
  CALL ODERK5Shrink
  MOV RAX,[RBP+16]
  JMP .retry

.accept:
  FLD QWORD [RAX+CMathODE_t]
  FADD QWORD [RAX+CMathODE_h]
  FSTP QWORD [RAX+CMathODE_t]
  FLD QWORD [REL ODEErrCon]
  FLD QWORD [RK5_MAX]
  FCOMIP ST0,ST1
  FSTP ST0
  JA .grow
  FLD QWORD [RAX+CMathODE_h]
  FMUL QWORD [REL .five]
  FSTP QWORD [RK5_MAX]
  MOV RDI,[RK5_MAX]
  JMP .limit
.grow:
  MOV RDI,[RK5_MAX]
  MOV RSI,[REL ODEPgrow]
  CALL ODEPower
  MOV RDX,RAX
  MOV RSI,[REL ODESafety]
  MOV RAX,[RBP+16]
  MOV RDI,[RAX+CMathODE_h]
  CALL ODEGrow
  MOV RDI,RAX
  MOV RAX,[RBP+16]
.limit:
  MOV RSI,[RAX+CMathODE_h_min]
  MOV RDX,[RAX+CMathODE_h_max]
  CALL ClampCpp
  MOV RDX,[RBP+16]
  MOV [RDX+CMathODE_h],RAX
  MOV RDI,[RDX+CMathODE_state_internal]
  MOV RSI,[RK5_OUT]
  MOV RCX,[RDX+CMathODE_n_internal]
  SHL RCX,3
  REP MOVSB
  HC_FRAME_LEAVE
  RET 8
.five: DQ 5.0

; ODEsUpdate rounds Abs(state)+Abs(DstateDt*h) before adding tolerance.
GLOBAL ODEStateScale:function (ODEStateScale.end-ODEStateScale)
GLOBAL ODEInterpolate:function (ODEInterpolate.end-ODEInterpolate)
ODEStateScale:
  TEST RDI,RDI
  JLE .done
  PUSH R9
  PUSH R8
  PUSH RAX
  XOR EAX,EAX
.next:
  FLD QWORD [RDX+RAX*8]
  FABS
  FSTP QWORD [RSP]
  FLD QWORD [RCX+RAX*8]
  FMUL QWORD [RSP+8]
  FABS
  FADD QWORD [RSP]
  FSTP QWORD [RSP]
  FLD QWORD [RSP]
  FADD QWORD [RSP+16]
  FSTP QWORD [RSI+RAX*8]
  INC RAX
  CMP RAX,RDI
  JL .next
  ADD RSP,24
.done:
  RET
.end:

; Keep the difference in ST0 until after multiplication by interpolation.
ODEInterpolate:
  TEST RDI,RDI
  JLE .done
  PUSH RCX
  PUSH RAX
  XOR EAX,EAX
.next:
  FLD QWORD [RSI+RAX*8]
  FSUB QWORD [RDX+RAX*8]
  FMUL QWORD [RSP+8]
  FSTP QWORD [RSP]
  FLD QWORD [RDX+RAX*8]
  FADD QWORD [RSP]
  FSTP QWORD [RSI+RAX*8]
  INC RAX
  CMP RAX,RDI
  JL .next
  ADD RSP,16
.done:
  RET
.end:

HOLYC_COMMAND ODEsUpdateHC,ODEsUpdateCpp,1,0,HC_CALL_USER
%endif

SECTION .note.GNU-stack noalloc noexec nowrite progbits
