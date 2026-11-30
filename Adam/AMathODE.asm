%include "Kernel/KernelA.inc"

GLOBAL LowPass1HC, ODENewHC, ODEPauseHC, ODEDelHC, ODESizeHC, ODERenumHC
GLOBAL MassFindHC, SpringFindHC, MassOrSpringFindHC, MassFindNumHC, ODERstInactiveHC
GLOBAL ODEMPTaskHC, ODEMPDeriveHC, ODEAdvanceHC, ODEsUpdateHC, F64ExpBits
GLOBAL ODECallDerivativeHC, ODEOneStepHC, ODERK4OneStepHC, ODERK5OneStepHC
EXTERN LowPass1Cpp, ODENewCpp, ODEPauseCpp, ODEDelCpp, ODESizeCpp, ODERenumCpp
EXTERN MassFindCpp, SpringFindCpp, MassOrSpringFindCpp, MassFindNumCpp, ODERstInactiveCpp
EXTERN ODEMPTaskCpp, ODEMPDeriveCpp, ODEAdvanceCpp, ODEsUpdateCpp, _EXP
EXTERN ODECallDerivativeCpp, ODEOneStepCpp, ODERK4OneStepCpp, ODERK5OneStepCpp

SECTION .text
BITS 64

HOLYC_CPP LowPass1HC,LowPass1Cpp,4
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

F64ExpBits:
  PUSH RDI
  CALL _EXP
  RET

SECTION .note.GNU-stack noalloc noexec nowrite progbits
