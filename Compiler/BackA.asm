BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL ICAddEctHC
EXTERN ICAddEctCpp
HOLYC_CPP ICAddEctHC,ICAddEctCpp,12

GLOBAL ICAddSubEctImmHC
EXTERN ICAddSubEctImmCpp
HOLYC_CPP ICAddSubEctImmHC,ICAddSubEctImmCpp,10

GLOBAL ICSubHC
EXTERN ICSubCpp
HOLYC_CPP ICSubHC,ICSubCpp,11

GLOBAL ICMulHC
EXTERN ICMulCpp
HOLYC_CPP ICMulHC,ICMulCpp,2

GLOBAL ICMulEquHC
EXTERN ICMulEquCpp
HOLYC_CPP ICMulEquHC,ICMulEquCpp,2

GLOBAL ICDivHC
EXTERN ICDivCpp
HOLYC_CPP ICDivHC,ICDivCpp,2

GLOBAL ICDivEquHC
EXTERN ICDivEquCpp
HOLYC_CPP ICDivEquHC,ICDivEquCpp,3

GLOBAL ICModHC
EXTERN ICModCpp
HOLYC_CPP ICModHC,ICModCpp,2

GLOBAL ICAddSubEctEquHC
EXTERN ICAddSubEctEquCpp
ICAddSubEctEquHC:
        HC_FRAME_ARGS 13
        ; Compiler.BIN keeps res_reg in RDI. Pass its entry value to C++
        ; in the alignment slot above the seven SysV stack arguments.
        MOV     RAX,[RBP-16]
        MOV     [RSP+7*8],RAX
        CALL    ICAddSubEctEquCpp
        HC_FRAME_LEAVE
        RET     13*8

GLOBAL ICShiftHC
EXTERN ICShiftCpp
HOLYC_CPP ICShiftHC,ICShiftCpp,13

GLOBAL ICShiftEquHC
EXTERN ICShiftEquCpp
HOLYC_CPP ICShiftEquHC,ICShiftEquCpp,14
