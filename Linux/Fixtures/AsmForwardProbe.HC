asm {
USE16
ASM_FORWARD_REAL::
  DU8 0x66,0xEA;
  DU32 ASM_FORWARD_PROT;
  DU16 0x10;
  JMP I16 ASM_FORWARD_PROT
  DU16 ASM_FORWARD_END-ASM_FORWARD_PROT;
}
asm {
USE32
ASM_FORWARD_PROT::
  NOP
  HLT
ASM_FORWARD_END:
}
asm {
ASM_FORWARD_CALL::
  CALL I32 &AsmForwardTarget
  RET
}

I64 AsmForwardTarget()
{
  return 0x1234;
}

public I64 AsmForwardInline()
{
  I64 noreg value;
  asm {
    CALL I32 &AsmForwardExit
    MOV U64 &value[RBP],RAX
  }
  return value;
}

I64 AsmForwardExit()
{
  return 0x5678;
}
