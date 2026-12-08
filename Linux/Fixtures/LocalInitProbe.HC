_extern SYS_VAR_INIT_FLAG U8 local_init_flag;
_extern SYS_VAR_INIT_VAL U8 local_init_val;

asm {
_LOCAL_INIT_REGS::
  PUSH RDI
  MOV EDI,0x13579
  MOV ECX,0x2468
  CALL U64 [RSP+16]
  AND EAX,255
  CMP RDI,0x13579
  JNE @@done
  TEST RCX,RCX
  JNZ @@done
  OR EAX,256
@@done:
  POP RDI
  RET1 8
}
_extern _LOCAL_INIT_REGS I64 LocalInitRegs(U8 *entry);

U0 LocalInitCompile()
{
  U8 noreg old_flag=local_init_flag,noreg old_val=local_init_val;

  local_init_flag=TRUE;
  local_init_val=0xA5;
  ExePutS("I64 LocalInitFill() { U8 noreg buf[9];"
          "asm {MOV RAX,U64 [RSP]; CMP RAX,U64 [RSP+8];"
          "JE @@same; XOR EAX,EAX; @@same:}; return GetRAX; }"
          "I64 LocalInitEmpty() { return GetRAX; }"
          "I64 LocalInitStatic() { static I64 saved; return saved; }"
          "interrupt U0 LocalInitIRQ() { U8 noreg byte=17; SetRAX(byte); }");
  local_init_val=0;
  ExePutS("I64 LocalInitZero() { U8 noreg buf[7];"
          "asm {MOV RAX,U64 [RSP]}; return GetRAX; }");
  local_init_flag=FALSE;
  ExePutS("U0 LocalInitDisabled() {}");
  local_init_flag=old_flag;
  local_init_val=old_val;
}

LocalInitCompile;

U0 LocalInitProbe()
{
  U8 *zero=&LocalInitZero,*irq=&LocalInitIRQ,*disabled=&LocalInitDisabled;
  I64 checks=0;
  if (LocalInitFill==0xA5A5A5A5A5A5A5A5) checks|=1;
  if (LocalInitRegs(&LocalInitEmpty)==0x1A5) checks|=2;
  if ((zero(U32 *)[2]&0xFFFFFF)==0xC48B48 && !LocalInitZero)
    checks|=4;
  if ((irq(U32 *)[2]&0xFFFFFF)!=0xC48B48) checks|=8;
  if (disabled[4]==0x5D) checks|=16;
  if (LocalInitStatic==0xA5A5A5A5A5A5A5A5) checks|=32;
  "Local init %X DONE\n",checks;
}

LocalInitProbe;
