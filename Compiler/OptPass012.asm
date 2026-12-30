BITS 64
%include "Kernel/KernelA.inc"
SECTION .text

GLOBAL OptPass012HC
EXTERN OptPass012Cpp
HOLYC_COMMAND OptPass012HC,OptPass012Cpp,1,0,HC_CALL_USER

; OptPass012.HC folds signed quotients and remainders with IDIV.
; Keep the divide exception on I64_MIN / -1 outside C++ arithmetic.
GLOBAL OptSignedDivide:function (OptSignedDivide.end-OptSignedDivide)
OptSignedDivide:
        MOV     RAX,RDI
        MOV     CL,DL
        CQO
        IDIV    RSI
        TEST    CL,CL
        CMOVNZ  RAX,RDX
        RET
.end:
