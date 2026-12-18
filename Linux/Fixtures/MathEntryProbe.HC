// Terry A. Davis's Kernel/KMathA.HC exports _SQR separately from IC_SQR.
_extern _SQR F64 MathSquare(F64 d);

asm {
_MATH_POWER_REGS::
  PUSH RDI
  PUSH RSI
  MOV EDI,123
  MOV ESI,456
  XOR ECX,ECX
  MOV RDX,0xC000000000000000
  MOV RAX,0x4008000000000000
  CALL SYS_POW
  MOV R8,0xC020000000000000
  CMP RAX,R8
  JNE @@fail
  MOV R8,0x4008000000000000
  CMP RCX,R8
  JNE @@fail
  MOV R8,0xC000000000000000
  CMP RDX,R8
  JNE @@fail
  CMP RDI,123
  JNE @@fail
  CMP RSI,456
  JNE @@fail
  MOV EAX,1
  JMP @@done
@@fail:
  XOR EAX,EAX
@@done:
  POP RSI
  POP RDI
  RET
}
_extern _MATH_POWER_REGS Bool MathPowerRegs();

Bool MathEntry(U8 *name,U8 *source,U8 *index,I64 flags,Bool published=TRUE)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  return f && f->src_link && StrMatch(source,f->src_link) &&
        f->idx && !StrCmp(index,f->idx) && f->flags==flags &&
        !f->import_name && !!(f->type&HTF_PUBLIC)==published;
}

U0 MathEntryProbe()
{
  I64 i,checks=0,old_rsp;
  F64 r;
  F64 (*fp)(F64);
  CHashExport *e=HashFind("_SQR",Fs->hash_table,HTT_EXPORT_SYS_SYM);

  fp=&MathSquare;
  r=MathSquare(-3.5);
  if (e && e->val==&MathSquare && r(U64)==0x4028800000000000) {
    r=fp(0.25);
    if (r(U64)==0x3FB0000000000002)
      checks|=1;
  }
  r=MathSquare(0x8000000000000000(F64));
  if (!r(U64))
    checks|=2;
  old_rsp=GetRSP;
  for (i=0;i<1024;i++)
    if (MathSquare(i-512.0)!=Sqr(i-512.0))
      break;
  if (GetRSP==old_rsp && i==1024)
    checks|=4;
  if (MathEntry("Sqr","KernelB.HH,106","Math",0x9000) &&
      MathEntry("SignI64","KernelB.HH,104","Math",0x9000))
    checks|=8;
  if (MathEntry("Arg","KernelB.HH,122","Math",0xA000) &&
      MathEntry("ClampI64","KernelB.HH,125","Math",0xA000) &&
      MathEntry("Fstcw","KernelB.HH,132","Math",0x2000,FALSE))
    checks|=16;
  if (MathEntry("D3Equ","KernelB.HH,155","Math/CD3;Data Types/CD3",0xA000) &&
      MathEntry("D3Unit","KernelB.HH,162","Math/CD3;Data Types/CD3",0xA000))
    checks|=32;
  if (MathEntry("Clamp","KMathB.HC.Z,1","Math",0x8000) &&
      MathEntry("CeilI64","KMathB.HC.Z,62","Math",0x8000))
    checks|=64;
  if (MathPowerRegs)
    checks|=128;
  "Math entries %X DONE\n",checks;
}

MathEntryProbe;
