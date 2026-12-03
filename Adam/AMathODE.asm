%include "Kernel/KernelA.inc"

GLOBAL LowPass1HC, LowPass1Cpp, ODENewHC, ODEPauseHC, ODEDelHC, ODESizeHC, ODERenumHC
GLOBAL MassFindHC, SpringFindHC, MassOrSpringFindHC, MassFindNumHC, ODERstInactiveHC
GLOBAL ODEMPTaskHC, ODEMPDeriveHC, ODEAdvanceHC, ODEsUpdateHC
GLOBAL ODECallDerivativeHC, ODEOneStepHC, ODERK4OneStepHC, ODERK5OneStepHC
EXTERN ODENewCpp, ODEPauseCpp, ODEDelCpp, ODESizeCpp, ODERenumCpp
EXTERN MassFindCpp, SpringFindCpp, MassOrSpringFindCpp, MassFindNumCpp, ODERstInactiveCpp
EXTERN ODEMPTaskCpp, ODEMPDeriveCpp, ODEAdvanceCpp, ODEsUpdateCpp, _EXP
EXTERN ODECallDerivativeCpp, ODEOneStepCpp, ODERK4OneStepCpp, ODERK5OneStepCpp

SECTION .text
BITS 64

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

HOLYC_CPP ODENewHC,ODENewCpp,3
HOLYC_CPP ODEPauseHC,ODEPauseCpp,2,1
HOLYC_CPP ODEDelHC,ODEDelCpp,1
HOLYC_CPP ODESizeHC,ODESizeCpp,1
HOLYC_CPP ODERenumHC,ODERenumCpp,1
HOLYC_CPP MassFindHC,MassFindCpp,4
HOLYC_CPP SpringFindHC,SpringFindCpp,4
HOLYC_CPP MassOrSpringFindHC,MassOrSpringFindCpp,6
HOLYC_CPP MassFindNumHC,MassFindNumCpp,2
HOLYC_CPP ODERstInactiveHC,ODERstInactiveCpp,1
HOLYC_CPP ODEMPTaskHC,ODEMPTaskCpp,1
HOLYC_CPP ODEMPDeriveHC,ODEMPDeriveCpp,2
HOLYC_CPP ODEAdvanceHC,ODEAdvanceCpp,3
HOLYC_CPP ODECallDerivativeHC,ODECallDerivativeCpp,4
HOLYC_CPP ODEOneStepHC,ODEOneStepCpp,1
HOLYC_CPP ODERK4OneStepHC,ODERK4OneStepCpp,1
HOLYC_CPP ODERK5OneStepHC,ODERK5OneStepCpp,1
HOLYC_CPP ODEsUpdateHC,ODEsUpdateCpp,1

SECTION .note.GNU-stack noalloc noexec nowrite progbits
