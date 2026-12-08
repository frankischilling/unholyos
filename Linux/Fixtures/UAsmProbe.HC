// Fixed encodings, with padding for the reference Ui's byte display.
U8 ua_code[56]={
  0x48,0x89,0xD8,0x48,0x8B,0x44,0x8D,0xF0,0x49,0x89,0xC1,
  0xB8,0x78,0x56,0x34,0x12,0x48,0x83,0xC0,0xFF,
  0x41,0x51,0x41,0x59,0x48,0x0F,0xBC,0xC0,
  0xD9,0xE1,0xD9,0xF2,0xD9,0xF3,
  0x48,0x8B,0x05,0x20,0,0,0,0xEB,0xFE,0xC3,
  0,0,0,0,0,0,0,0,0,0,0,0};

Bool UACheck(I64 offset,I64 length,U8 *expected)
{
  U8 buf[1024],*p=ua_code+offset;
  I64 dst=0;
  Ui(buf,&p,64,&dst,TRUE);
  return p==ua_code+offset+length && dst==-1 && !StrCmp(buf,expected);
}

I64 UAProbe()
{
  I64 res=0,dst;
  U8 buf[1024],*p,*expected;
  if (UACheck(0,3,"MOV\tU64 RAX,U64 RBX\n")) res|=1;
  if (UACheck(3,5,"MOV\tU64 RAX,U64 F0[RBP+RCX*4]\n")) res|=2;
  if (UACheck(8,3,"MOV\tU64 R9,U64 RAX\n")) res|=4;
  if (UACheck(11,5,"MOV\tU32 EAX,I32 12345678\n")) res|=8;
  if (UACheck(16,4,"ADD\tU64 RAX,I8 FF\n")) res|=16;
  if (UACheck(20,2,"PUSH\tU64 R9\n") &&
      UACheck(22,2,"POP\tU64 R9\n")) res|=32;
  if (UACheck(24,4,"BSF\tU64 RAX,U64 RAX\n")) res|=64;
  if (UACheck(28,2,"FABS\n") && UACheck(30,2,"FPTAN\n") &&
      UACheck(32,2,"FPATAN\n")) res|=128;
  p=ua_code+34;
  Ui(buf,&p,64,&dst,TRUE);
  expected=MStrPrint("MOV\tU64 RAX,U64 [%X]\n",ua_code+73);
  if (p==ua_code+41 && dst==-1 && !StrCmp(buf,expected)) res|=256;
  Free(expected);
  Ui(buf,&p,64,&dst,TRUE);
  if (p==ua_code+43 && dst==ua_code+41 && !StrNCmp(buf,"JMP\tI8 ",7)) res|=512;
  if (UACheck(43,1,"RET\n")) res|=1024;
  p=ua_code;
  Ui(buf,&p);
  if (p==ua_code+3 && StrMatch("4889D8",buf) &&
      StrMatch("MOV",buf) && StrMatch("RAX",buf)) res|=2048;
  return res;
}

asm {
_UA_INT_EXPRS::
  DU64 4+2&3,12-4|2,1<<2*3,(-7)/3,-7%3,8/-2,-8>>2,
       0x8000000000000000>>2,0x8000000000000000/2,
       (4+2)&3,20/2/2,100-10-1;
_UA_INT_IMM::
  MOV RAX,4+2&3
  RET
}

_extern _UA_INT_EXPRS I64 ua_int_exprs;
_extern _UA_INT_IMM I64 UAIntImm();

I64 UAIntExprProbe()
{
  I64 *p=&ua_int_exprs,res=0;
  if (p[0]==6 && p[1]==6 && p[2]==12) res|=1;
  if (p[3]==-2 && p[4]==-1 && p[5]==-4) res|=2;
  if (p[6]==-2 && p[7]==0x2000000000000000 &&
      p[8]==0x4000000000000000) res|=4;
  if (p[9]==2 && p[10]==5 && p[11]==89) res|=8;
  if (UAIntImm==6) res|=16;
  return res;
}

"UAsm integer expressions %X\n",UAIntExprProbe;
"UAsm probe %X\n",UAProbe;
