; Position-independent instruction templates, following Terry A. Davis's
; public-domain Compiler/Templates.HC. Offsets are relative to the table.
BITS 64
SECTION .text
GLOBAL CMP_TEMPLATES
CMP_TEMPLATES:
  DD .inc-CMP_TEMPLATES,.dec-CMP_TEMPLATES,.mod-CMP_TEMPLATES
  DD .less-CMP_TEMPLATES,.greater-CMP_TEMPLATES
  DD .less_equ-CMP_TEMPLATES,.greater_equ-CMP_TEMPLATES
  DD .strlen-CMP_TEMPLATES,.rdtsc-CMP_TEMPLATES,.sign-CMP_TEMPLATES
  DD .fstp-CMP_TEMPLATES,.fld-CMP_TEMPLATES,.sqr-CMP_TEMPLATES
  DD .abs-CMP_TEMPLATES,.sqrt-CMP_TEMPLATES,.sin-CMP_TEMPLATES
  DD .cos-CMP_TEMPLATES,.tan-CMP_TEMPLATES,.atan-CMP_TEMPLATES
  DD .end-CMP_TEMPLATES
.inc:
  PUSH RAX
  FLD1
  FADD QWORD [RSP]
  FSTP QWORD [RSP]
  POP RAX
.dec:
  PUSH RAX
  FLD1
  FSUBR QWORD [RSP]
  FSTP QWORD [RSP]
  POP RAX
.mod:
  PUSH RDX
  PUSH RAX
  DB 0x48,0x8B,0xDC ; MOV RBX,RSP
  FLD QWORD [RBX]
  FLD QWORD [RBX+8]
.mod_retry:
  FPREM
  FNSTSW AX
  TEST AX,0x400
  JNZ .mod_retry
  FSTP QWORD [RBX]
  FFREE ST0
  FINCSTP
  POP RAX
  ADD RSP,8
.less:
  PUSH RDX
  PUSH RAX
  FLD QWORD [RSP]
  FLD QWORD [RSP+8]
  FCOMIP ST0,ST1
  MOV RAX,0
  ADC RAX,0
  FFREE ST0
  FINCSTP
  ADD RSP,16
.greater:
  PUSH RDX
  PUSH RAX
  FLD QWORD [RSP+8]
  FLD QWORD [RSP]
  FCOMIP ST0,ST1
  MOV RAX,0
  ADC RAX,0
  FFREE ST0
  FINCSTP
  ADD RSP,16
.less_equ:
  PUSH RDX
  PUSH RAX
  FLD QWORD [RSP+8]
  FLD QWORD [RSP]
  FCOMIP ST0,ST1
  MOV RAX,1
  SBB RAX,0
  FFREE ST0
  FINCSTP
  ADD RSP,16
.greater_equ:
  PUSH RDX
  PUSH RAX
  FLD QWORD [RSP]
  FLD QWORD [RSP+8]
  FCOMIP ST0,ST1
  MOV RAX,1
  SBB RAX,0
  FFREE ST0
  FINCSTP
  ADD RSP,16
.strlen:
  ; Keep the register forms emitted by Templates.HC @@45.
  DB 0x48,0x8B,0xD0 ; MOV RDX,RAX
.strlen_loop:
  MOV BL,[RAX]
  INC RAX
  TEST BL,BL
  JNZ .strlen_loop
  DB 0x48,0x2B,0xC2 ; SUB RAX,RDX
  DEC RAX
.rdtsc:
  RDTSC
  SHL RDX,32
  DB 0x48,0x03,0xC2 ; ADD RAX,RDX
.sign:
  TEST RAX,RAX
  JZ .sign_done
  JS .sign_negative
  MOV RAX,1
  JMP .sign_done
.sign_negative:
  MOV RAX,-1
.sign_done:
.fstp:
.fld:
; A linked consumer keeps ST0. Otherwise the template returns the result
; in RAX. Use the same x87 instructions for all three stack conventions.
%macro TPL_UNARY 2
.sqr:
  %1
  FMUL ST0
  %2
.abs:
  %1
  FABS
  %2
.sqrt:
  %1
  FSQRT
  %2
.sin:
  %1
  FSIN
  %2
.cos:
  %1
  FCOS
  %2
.tan:
  %1
.tan_retry:
  FPTAN
  FNSTSW AX
  TEST AX,0x400
  JNZ .tan_retry
  FFREE ST0
  FINCSTP
  %2
.atan:
  %1
  FLD1
.atan_retry:
  FPATAN
  FNSTSW AX
  TEST AX,0x400
  JNZ .atan_retry
  %2
.end:
%endmacro

%macro TPL_LOAD 0
  PUSH RAX
  FLD QWORD [RSP]
%endmacro
%macro TPL_DROP 0
  ADD RSP,8
%endmacro
%macro TPL_RESERVE 0
  SUB RSP,8
%endmacro
%macro TPL_RESULT 0
  FSTP QWORD [RSP]
  POP RAX
%endmacro
%macro TPL_LINK 0
%endmacro

%macro TPL_UNARY_OFFSETS 1
  DD .sqr-%1,.abs-%1,.sqrt-%1,.sin-%1
  DD .cos-%1,.tan-%1,.atan-%1,.end-%1
%endmacro

  TPL_UNARY TPL_LOAD,TPL_RESULT

GLOBAL CMP_TEMPLATES_DONT_POP
CMP_TEMPLATES_DONT_POP:
  DD .inc-CMP_TEMPLATES_DONT_POP,.dec-CMP_TEMPLATES_DONT_POP
  TIMES 10 DD .fld-CMP_TEMPLATES_DONT_POP
  TPL_UNARY_OFFSETS CMP_TEMPLATES_DONT_POP
.inc:
  PUSH RAX
  FLD1
  FADD QWORD [RSP]
  FST QWORD [RSP]
  POP RAX
.dec:
  PUSH RAX
  FLD1
  FSUBR QWORD [RSP]
  FST QWORD [RSP]
  POP RAX
.fld:
  TPL_LOAD
  TPL_DROP
  TPL_UNARY TPL_LOAD,TPL_DROP

%macro TPL_COMPARE 2
  TPL_LOAD
  FCOMIP ST0,ST1
  MOV RAX,%1
%if %2
  JZ %%equal
  MOV RAX,1-%1
%endif
%if %1 == %2
  ADC RAX,0
%else
  SBB RAX,0
%endif
%%equal:
  FFREE ST0
  FINCSTP
  TPL_DROP
%endmacro

GLOBAL CMP_TEMPLATES_DONT_PUSH
CMP_TEMPLATES_DONT_PUSH:
  DD .inc-CMP_TEMPLATES_DONT_PUSH,.dec-CMP_TEMPLATES_DONT_PUSH
  TIMES 2 DD .less-CMP_TEMPLATES_DONT_PUSH
  DD .greater-CMP_TEMPLATES_DONT_PUSH,.less_equ-CMP_TEMPLATES_DONT_PUSH
  DD .greater_equ-CMP_TEMPLATES_DONT_PUSH
  TIMES 4 DD .fstp-CMP_TEMPLATES_DONT_PUSH
  DD .sqr-CMP_TEMPLATES_DONT_PUSH
  TPL_UNARY_OFFSETS CMP_TEMPLATES_DONT_PUSH
.inc:
  SUB RSP,8
  FLD1
  FADDP ST1,ST0
  TPL_RESULT
.dec:
  SUB RSP,8
  FLD1
  FSUBP ST1,ST0
  TPL_RESULT
.less:
  TPL_COMPARE 0,1
.greater:
  TPL_COMPARE 0,0
.less_equ:
  TPL_COMPARE 1,0
.greater_equ:
  TPL_COMPARE 1,1
.fstp:
  TPL_RESERVE
  TPL_RESULT
  TPL_UNARY TPL_RESERVE,TPL_RESULT

GLOBAL CMP_TEMPLATES_DONT_PUSH_POP
CMP_TEMPLATES_DONT_PUSH_POP:
  DD .inc-CMP_TEMPLATES_DONT_PUSH_POP,.dec-CMP_TEMPLATES_DONT_PUSH_POP
  TIMES 10 DD .sqr-CMP_TEMPLATES_DONT_PUSH_POP
  TPL_UNARY_OFFSETS CMP_TEMPLATES_DONT_PUSH_POP
.inc:
  SUB RSP,8
  FLD1
  FADDP ST1,ST0
  FST QWORD [RSP]
  POP RAX
.dec:
  SUB RSP,8
  FLD1
  FSUBP ST1,ST0
  FST QWORD [RSP]
  POP RAX
  TPL_UNARY TPL_LINK,TPL_LINK

GLOBAL CMP_TEMPLATES_DONT_PUSH2
CMP_TEMPLATES_DONT_PUSH2:
  TIMES 4 DD .less-CMP_TEMPLATES_DONT_PUSH2
  DD .greater-CMP_TEMPLATES_DONT_PUSH2,.less_equ-CMP_TEMPLATES_DONT_PUSH2
  DD .greater_equ-CMP_TEMPLATES_DONT_PUSH2
  TIMES 13 DD .end-CMP_TEMPLATES_DONT_PUSH2
.less:
  TPL_COMPARE 0,0
.greater:
  TPL_COMPARE 0,1
.less_equ:
  TPL_COMPARE 1,1
.greater_equ:
  TPL_COMPARE 1,0
.end:

; The indexed emitter preserves RBX across expressions. Only its remainder
; operation uses this RSP-relative variant of @@15.
GLOBAL CMP_NATIVE_MOD
CMP_NATIVE_MOD:
  DD .end-.start
.start:
  PUSH RDX
  PUSH RAX
  FLD QWORD [RSP]
  FLD QWORD [RSP+8]
.retry:
  FPREM
  FNSTSW AX
  TEST AX,0x400
  JNZ .retry
  FSTP QWORD [RSP]
  FFREE ST0
  FINCSTP
  POP RAX
  ADD RSP,8
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
